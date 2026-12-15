#pragma once
#include <initguid.h>
#include <dxcore.h>
#include <wrl/client.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <vector>

class VramMeter {
    PDH_HQUERY query{};
    PDH_HCOUNTER counter{};
    LUID id{};
    ULONGLONG retry{};
    Microsoft::WRL::ComPtr<IDXCoreAdapter> sensor;
    ULONGLONG nextTemperature{};
    int celsius=-1;
    using Item=PDH_FMT_COUNTERVALUE_ITEM_W;
    std::vector<Item> buffer;
    bool open(){
        sensor.Reset();
        celsius=-1;
        nextTemperature=0;
        using Microsoft::WRL::ComPtr;
        using Property=DXCoreAdapterProperty;
        ComPtr<IDXCoreAdapterFactory> factory;
        ComPtr<IDXCoreAdapterList> list;
        if(FAILED(DXCoreCreateAdapterFactory(factory.GetAddressOf())) ||
            FAILED(factory->CreateAdapterList(1,&DXCORE_ADAPTER_ATTRIBUTE_D3D11_GRAPHICS,list.GetAddressOf())))return false;
        capacity=0;
        for(UINT i=0;i<list->GetAdapterCount();i++){
            ComPtr<IDXCoreAdapter> adapter;
            bool hardware=false,integrated=false;
            LUID luid{};
            uint64_t bytes=0;
            if(FAILED(list->GetAdapter(i,adapter.GetAddressOf())) ||
               FAILED(adapter->GetProperty(Property::IsHardware,&hardware)) || !hardware ||
               FAILED(adapter->GetProperty(Property::IsIntegrated,&integrated)))continue;
            // Prefer the VRAM adapter. Integrated-only PCs may still expose a sensor.
            if(integrated){
                if(!sensor && adapter->IsQueryStateSupported(DXCoreAdapterState::AdapterTemperatureCelsius))
                    sensor=adapter;
                continue;
            }
            if(FAILED(adapter->GetProperty(Property::InstanceLuid,&luid)) ||
               FAILED(adapter->GetProperty(Property::DedicatedAdapterMemory,&bytes)))continue;
            if(bytes>capacity){capacity=bytes;id=luid;sensor=adapter;}
        }
        if(sensor && !sensor->IsQueryStateSupported(DXCoreAdapterState::AdapterTemperatureCelsius))sensor.Reset();
        return capacity && !PdhOpenQueryW(nullptr,0,&query) &&
            !PdhAddEnglishCounterW(query,L"\\GPU Adapter Memory(*)\\Dedicated Usage",0,&counter);
    }
    float unavailable(){
        if(query)PdhCloseQuery(query);
        query=nullptr;counter=nullptr;
        retry=GetTickCount64()+10000;
        return -1;
    }
public:
    uint64_t capacity{},used{};
    VramMeter()=default;
    ~VramMeter(){if(query)PdhCloseQuery(query);}
    VramMeter(const VramMeter&)=delete;
    static int degrees(float value){
        // Some drivers report zero when the device is asleep or has no sensor.
        return value>=1.f && value<=150.f ? int(value+.5f) : -1;
    }
    int temperature(ULONGLONG now){
        if(!sensor)return -1;
        if(now<nextTemperature)return celsius;
        if(!sensor->IsValid()){
            sensor.Reset();
            unavailable();
            return -1;
        }
        UINT physicalIndex=0;
        float value=0;
        auto hr=sensor->QueryState(DXCoreAdapterState::AdapterTemperatureCelsius,&physicalIndex,&value);
        celsius=SUCCEEDED(hr)?degrees(value):-1;
        nextTemperature=now+(celsius<0?10000:3000);
        return celsius;
    }
    float read(){
        if(GetTickCount64()<retry)return -1;
        if(!query && !open())return unavailable();
        if(PdhCollectQueryData(query))return unavailable();
        DWORD bytes=DWORD(buffer.size()*sizeof(Item)),count=0;
        auto fetch=[&](){return PdhGetFormattedCounterArrayW(counter,PDH_FMT_LARGE,&bytes,&count,buffer.empty()?nullptr:buffer.data());};
        auto status=fetch();
        if(status==PDH_MORE_DATA){
            bytes=count=0;
            if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_LARGE,&bytes,&count,nullptr)!=PDH_MORE_DATA)return unavailable();
            buffer.resize(bytes/sizeof(Item)+8);
            bytes=DWORD(buffer.size()*sizeof(Item));status=fetch();
        }
        if(status!=ERROR_SUCCESS)return unavailable();
        for(DWORD i=0;i<count;i++){
            auto& v=buffer[i];
            unsigned hi{},lo{};
            if(!v.szName || v.FmtValue.CStatus>PDH_CSTATUS_NEW_DATA || v.FmtValue.largeValue<0 ||
               swscanf_s(v.szName,L"luid_%x_%x_phys_",&hi,&lo)!=2 ||
               hi!=unsigned(id.HighPart) || lo!=id.LowPart)continue;
            used=uint64_t(v.FmtValue.largeValue);
            return std::min(100.f,float(100.*used/capacity));
        }
        return unavailable();
    }
};

