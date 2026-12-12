#pragma once
#include <array>
#include <algorithm>
#include <map>
#include <utility>
#include <iphlpapi.h>
#include "Gpu.h"
#include "Vram.h"

struct Sampler {
    GpuMeter gpu;
    VramMeter vram;
    using U = unsigned long long;
    struct Traffic { U rx, tx; };
    std::map<U, Traffic> previous;
    U idle{}, total{}, stamp{};
    float down{}, up{};
    bool connected{};
    std::array<std::array<float,60>,4> history{};
    int count{};

    static U ticks(FILETIME t) {
        return (U(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    }

    void sample() {
        FILETIME i{},k{},u{};
        MEMORYSTATUSEX mem{sizeof(mem)};
        if (!GetSystemTimes(&i,&k,&u) || !GlobalMemoryStatusEx(&mem) || !mem.ullTotalPhys) return;
        gpuValue=gpu.read(); vramValue=vram.read();
        U now=GetTickCount64(), busyAndIdle=ticks(k)+ticks(u);
        U received=0, sent=0;
        MIB_IF_TABLE2* table=nullptr;
        std::map<U,Traffic> current;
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
            history[1].back()=100.f*(1.f-float(mem.ullAvailPhys)/mem.ullTotalPhys);
            history[2].back()=gpuValue;
            history[3].back()=vramValue;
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


