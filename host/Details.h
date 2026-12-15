#pragma once
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <cmath>
#include <vector>
#include "Placement.h"

// Optional counters are independent of the default sampling path.
struct Details {
    using Item=PDH_FMT_COUNTERVALUE_ITEM_W;
    PDH_HQUERY query{};
    PDH_HCOUNTER counter{};
    std::vector<Item> items;
    ULONGLONG retry{};
    int peak=-1,commit=-1,ac=-1,battery=-1;
    bool saver=false;
    Details()=default;
    Details(const Details&)=delete;
    ~Details(){close();}
    void close(){
        if(query)PdhCloseQuery(query);
        query=nullptr;counter=nullptr;
        std::vector<Item>().swap(items);
    }
    void power(bool enabled){
        SYSTEM_POWER_STATUS s{};
        ac=battery=-1;saver=false;
        if(!enabled || !GetSystemPowerStatus(&s) || s.BatteryFlag==255 || (s.BatteryFlag&128))return;
        if(s.ACLineStatus<=1)ac=s.ACLineStatus;
        if(s.BatteryLifePercent<=100)battery=s.BatteryLifePercent;
        saver=s.SystemStatusFlag!=0;
    }
    int busiest(ULONGLONG now){
        if(now<retry)return -1;
        if(!query){
            if(PdhOpenQueryW(nullptr,0,&query) ||
               PdhAddEnglishCounterW(query,L"\\Processor(*)\\% Processor Time",0,&counter)){
                close();retry=now+30000;return -1;
            }
            items.resize(128);
        }
        if(PdhCollectQueryData(query)){close();retry=now+10000;return -1;}
        DWORD bytes=DWORD(items.size()*sizeof(Item)),count=0;
        auto result=PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,items.data());
        if(result==PDH_MORE_DATA && items.size()<4096){items.resize(items.size()*2);return -1;}
        if(result)return -1;
        double top=-1;
        for(DWORD i=0;i<count;i++){
            auto& c=items[i];
            if(!c.szName || c.szName[0]<L'0' || c.szName[0]>L'9' || c.FmtValue.CStatus>PDH_CSTATUS_NEW_DATA)continue;
            if(c.FmtValue.doubleValue>=0 && c.FmtValue.doubleValue<=100)top=std::max(top,c.FmtValue.doubleValue);
        }
        return top<0?-1:int(top+.5);
    }
    void sample(const Placement& p,ULONGLONG now){
        if(p.enabled(Placement::PeakCore))peak=busiest(now);
        else{if(query)close();peak=-1;}
        commit=-1;
        PERFORMANCE_INFORMATION info{sizeof(info)};
        if(p.enabled(Placement::Commit) && GetPerformanceInfo(&info,sizeof(info)) && info.CommitLimit)
            commit=int(100.*info.CommitTotal/info.CommitLimit+.5);
    }
};
