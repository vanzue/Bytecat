#pragma once
#include <pdh.h>
#include <pdhmsg.h>
#include <vector>
#include <string_view>
#include <map>

class GpuMeter {
    PDH_HQUERY query{};
    PDH_HCOUNTER counter{};
    ULONGLONG retry{};
    std::vector<PDH_FMT_COUNTERVALUE_ITEM_W> buffer;
    void close(){
        if(query) PdhCloseQuery(query);
        query=nullptr; counter=nullptr;
    }
public:
    GpuMeter()=default;
    bool primed() const {return query!=nullptr;}
    GpuMeter(const GpuMeter&)=delete;
    ~GpuMeter(){close();}
    static float busiest(const PDH_FMT_COUNTERVALUE_ITEM_W* values,DWORD n){
        // Each entry is per process. Strip PID and engine type, retain adapter, node and engine.
        std::map<std::wstring_view,double> engines;
        double peak=-1;
        for(DWORD a=0;a<n;a++){
            const auto& v=values[a];
            if(!v.szName || v.FmtValue.CStatus>PDH_CSTATUS_NEW_DATA || !(v.FmtValue.doubleValue>=0))continue;
            std::wstring_view name=v.szName;
            auto start=name.find(L"luid_"), end=name.find(L"_engtype_");
            if(start==name.npos || end==name.npos || end<=start)continue;
            auto& total=engines[name.substr(start,end-start)];
            total+=v.FmtValue.doubleValue;
            peak=std::max(peak,total);
        }
        return float(std::min(100.,peak));
    }
    float read(){
        auto now=GetTickCount64();
        if(now<retry)return -1;
        if(!query){
            if(PdhOpenQueryW(nullptr,0,&query)!=ERROR_SUCCESS ||
               PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&counter)!=ERROR_SUCCESS){
                close();retry=now+30000;return -1;
            }
        }
        if(PdhCollectQueryData(query)!=ERROR_SUCCESS){close();retry=now+5000;return -1;}
        using Item=PDH_FMT_COUNTERVALUE_ITEM_W;
        DWORD count=0,bytes=DWORD(buffer.size()*sizeof(Item));
        auto fetch=[&](){return PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,buffer.empty()?nullptr:buffer.data());};
        auto status=fetch();
        if(status==PDH_MORE_DATA){
            bytes=count=0;
            if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,nullptr)!=PDH_MORE_DATA)return -1;
            buffer.resize(bytes/sizeof(Item)+64);
            bytes=DWORD(buffer.size()*sizeof(Item));
            status=fetch();
        }
        return status==ERROR_SUCCESS?busiest(buffer.data(),count):-1;
    }
};
