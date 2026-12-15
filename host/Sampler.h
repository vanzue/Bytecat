#pragma once
#include <array>
#include <algorithm>
#include <map>
#include <utility>
#include <iphlpapi.h>
#include "Gpu.h"
#include "Vram.h"
#include "Disk.h"
#include "Details.h"

struct Sampler {
    GpuMeter gpu;
    VramMeter vram;
    DiskMeter disk;
    Details details;
    uint64_t totalRam{},availableRam{};
    uint64_t ramBytes(bool available) const {
        return available?availableRam:totalRam-std::min(totalRam,availableRam);
    }
    uint64_t vramBytes(bool available) const {
        auto used=std::min(vram.capacity,vram.used);
        return available?vram.capacity-used:used;
    }
    // Up virtual adapters and LAN traffic can outlive Internet access.
    // Use the system-wide Windows hint, independent of the throughput counters.
    NL_NETWORK_CONNECTIVITY_LEVEL_HINT connectivity=NetworkConnectivityLevelHintUnknown;
    int internetState()const{
        switch(connectivity){
        case NetworkConnectivityLevelHintInternetAccess:return 1;
        case NetworkConnectivityLevelHintNone:
        case NetworkConnectivityLevelHintLocalAccess:
        case NetworkConnectivityLevelHintConstrainedInternetAccess:return 0;
        default:return -1;
        }
    }
    const wchar_t* internetLabel()const{
        switch(connectivity){
        case NetworkConnectivityLevelHintInternetAccess:return L"Internet   Online";
        case NetworkConnectivityLevelHintNone:return L"Internet   Offline";
        case NetworkConnectivityLevelHintLocalAccess:return L"Internet   Local only";
        case NetworkConnectivityLevelHintConstrainedInternetAccess:return L"Internet   Limited";
        default:return L"Internet   Unknown";
        }
    }
    using U = unsigned long long;
    struct Traffic { U rx, tx; };
    std::map<U, Traffic> previous;
    U idle{}, total{}, stamp{};
    float down{}, up{};
    bool connected{};
    std::array<std::array<float,60>,5> history{};
    int count{};

    static U ticks(FILETIME t) {
        return (U(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    }

    int gpuCelsius=-1;
    void sample(bool showTemperature=true,const Placement* options=nullptr,bool visible=true) {
        FILETIME i{},k{},u{};
        MEMORYSTATUSEX mem{sizeof(mem)};
        if (!GetSystemTimes(&i,&k,&u) || !GlobalMemoryStatusEx(&mem) || !mem.ullTotalPhys) return;
        totalRam=mem.ullTotalPhys;
        availableRam=mem.ullAvailPhys;
        gpuValue=gpu.read(); vramValue=vram.read();
        U now=GetTickCount64(), busyAndIdle=ticks(k)+ticks(u);
        if(options){
            details.sample(*options,now);
            if(!stamp)details.power(options->enabled(Placement::Battery));
            disk.sample(now,options->enabled(Placement::Disk),visible && options->enabled(Placement::DiskTemp),
                        options->enabled(Placement::Space));
        }
        gpuCelsius=showTemperature && gpuValue>=0?vram.temperature(now):-1;
        U received=0, sent=0;
        MIB_IF_TABLE2* table=nullptr;
        std::map<U,Traffic> current;
        NL_NETWORK_CONNECTIVITY_HINT hint{};
        connectivity=(!options || options->enabled(Placement::Network)) && GetNetworkConnectivityHint(&hint)==NO_ERROR
            ?hint.ConnectivityLevel:NetworkConnectivityLevelHintUnknown;
        connected=false;
        if (GetIfTable2(&table)==NO_ERROR) {
            for (ULONG n=0;n<table->NumEntries;n++) {
                auto& row=table->Table[n];
                if (row.OperStatus!=IfOperStatusUp ||
                    (row.Type!=IF_TYPE_ETHERNET_CSMACD && row.Type!=IF_TYPE_IEEE80211)) continue;
                auto key=row.InterfaceLuid.Value;
                current[key]={row.InOctets,row.OutOctets};
                if (auto it=previous.find(key);it!=previous.end()) {
                    auto old=it->second;
                    if (row.InOctets>=old.rx) received+=row.InOctets-old.rx;
                    if (row.OutOctets>=old.tx) sent+=row.OutOctets-old.tx;
                    connected=true;
                }
            }
            FreeMibTable(table);
        }
        previous.swap(current);
        if (stamp && now>stamp && now-stamp<=5000 && busyAndIdle>total && ticks(i)>=idle) {
            down=float(received)*1000.f/(now-stamp);
            up=float(sent)*1000.f/(now-stamp);
            for (auto& h:history) std::move(h.begin()+1,h.end(),h.begin());
            history[0].back()=std::clamp(100.f*(1.f-float(ticks(i)-idle)/(busyAndIdle-total)),0.f,100.f);
            history[1].back()=float(100.*ramBytes(false)/totalRam);
            history[2].back()=gpuValue;
            history[3].back()=vramValue;
            history[4].back()=disk.busy;
            count=std::min(60,count+1);
        } else {
            count=0;
            connected=false;
        }
        total=busyAndIdle;
        idle=ticks(i);
        stamp=now;
    }
    float gpuValue=-1,vramValue=-1;
};


