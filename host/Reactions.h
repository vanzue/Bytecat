#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>

// All timestamps are monotonic milliseconds. Only the local hour uses wall time.
struct Reactions {
    enum Kind { Fast, Stretch, Stars, Yawn, Coffee, Wave, RamSpill, VramSpill, Sing,
                Plug, Unplug, LowBattery, Offline, Online, Moving, FullDisk, Cooling, Letter, Count, None=Count };
    struct Scene { const wchar_t* name; unsigned duration,cooldown; };
    static constexpr Scene scenes[Count]={
        {L"Fast Paws",2400,20000}, {L"Big Stretch",3000,120000},
        {L"Seeing Stars",2400,45000}, {L"Midnight Yawn",3500,3600000},
        {L"Coffee for You",4400,5400000}, {L"Welcome Back",3800,0},
        {L"RAM Overflow",3150,30000}, {L"VRAM Overflow",3150,30000},
        {L"Sing Along",5100,30000},
        {L"Plugged In",2850,12000}, {L"Unplugged",2475,12000},
        {L"Low Battery",3450,300000}, {L"Lost Connection",3150,30000},
        {L"Back Online",2550,30000}, {L"Moving Blocks",3600,90000},
        {L"Out of Space",3450,600000}, {L"Cooling Off",3900,120000},
        {L"Letter Block",3600,180000}
    };
    struct Frame {
        Kind kind=None;
        unsigned ms=0,block=0;
        bool operator==(const Frame&)const=default;
    };
    static Frame frame(Kind k,ULONGLONG elapsed){
        if(k==None || elapsed>=scenes[k].duration)return {};
        return {k,unsigned(elapsed/75)*75};
    }
    template<size_t N> struct Pulses {
        std::array<ULONGLONG,N> times{};
        size_t cursor=0;
        bool push(ULONGLONG now,unsigned window){
            times[cursor]=now;
            cursor=(cursor+1)%N;
            return times[cursor] && now-times[cursor]<=window;
        }
    };
    Pulses<12> taps;
    Pulses<4> phrase;
    bool letterDue=false;
    unsigned block=2; // Advance to C on the first live toy, then A and T.
    Pulses<4> turns;
    int direction=0,extreme=0;
    ULONGLONG lastMove=0,lastTap=0;
    bool stretchDue=false,away=false,enabled=false;
    ULONGLONG lastSample=0,active=0,start=0;
    ULONGLONG ready[Count]{};
    bool ramHigh=false,vramHigh=false,pressureNow=false,playingBefore=false;
    Kind current=None;
    Frame pose(ULONGLONG now)const{
        auto result=frame(current,now-start);
        if(result.kind==Letter)result.block=block;
        return result;
    }
    static bool overflow(Kind k){return k==RamSpill || k==VramSpill;}
    bool play(Kind k,ULONGLONG now){
        auto showing=pose(now).kind;
        if(!enabled || now<ready[k])return false;
        // Decorations yield to real status changes, not the periodic singing check.
        if(showing==Letter && k==Sing)return false;
        if(showing!=None && showing!=Sing && showing!=Letter && (!overflow(k) || overflow(showing)))return false;
        current=k;start=now;ready[k]=now+scenes[k].cooldown;
        return true;
    }
    void pressure(ULONGLONG now,float ram,float vram){
        if(!enabled)return;
        // Ignore missing readings. Re-arm only after a real dip below 85%.
        pressureNow=ram>=90 || vram>=90;
        if(ram>=0 && ram<85)ramHigh=false;
        if(vram>=0 && vram<85)vramHigh=false;
        bool main=ram>=90 && !ramHigh && now>=ready[RamSpill];
        bool video=vram>=90 && !vramHigh && now>=ready[VramSpill];
        if(!main && !video)return;
        Kind k=video && (!main || vram>ram)?VramSpill:RamSpill;
        if(play(k,now)){
            ramHigh|=main;
            vramHigh|=video;
        }
    }
    struct Signals {
        int ac=-1,battery=-1,internet=-1,gpuC=-1;
        float busy=-1,freePercent=-1;
    };
    int lastAC=-1,lastInternet=-1,candidate=-1,internetTicks=0,busyTicks=0,heatTicks=0;
    bool low=false,full=false,hot=false,moving=false;
    Kind powerChange=None,internetChange=None;
    ULONGLONG lastStatus=0;
    void resetInternet(){
        lastInternet=candidate=-1;
        internetTicks=0;internetChange=None;
    }
    void resetSignals(){
        resetInternet();
        lastAC=-1;lastStatus=0;
        busyTicks=heatTicks=0;
        powerChange=None;
    }
    void status(ULONGLONG now,Signals s){
        if(!enabled)return;
        if(lastStatus && now-lastStatus>5000)resetSignals();
        lastStatus=now;
        if(s.ac>=0 && lastAC>=0 && s.ac!=lastAC)powerChange=s.ac?Plug:Unplug;
        lastAC=s.ac;
        if(s.ac<0)powerChange=None;
        if(s.ac==1 || s.battery>=20)low=false;
        // A transient unknown result during a route change is not a new baseline.
        if(s.internet<0){candidate=-1;internetTicks=0;internetChange=None;}
        else if(lastInternet<0 || s.internet==lastInternet){lastInternet=s.internet;internetTicks=0;candidate=-1;}
        else{
            if(candidate!=s.internet){candidate=s.internet;internetTicks=0;}
            if(++internetTicks>=3){
                lastInternet=s.internet;internetChange=s.internet?Online:Offline;
                candidate=-1;internetTicks=0;
            }
        }
        if(s.freePercent>=8)full=false;
        if(s.busy>=0 && s.busy<60)moving=false;
        if(s.gpuC>=0 && s.gpuC<75)hot=false;
        busyTicks=s.busy>=85?std::min(5,busyTicks+1):0;
        heatTicks=s.gpuC>=82?std::min(5,heatTicks+1):0;
        if(s.ac==0 && s.battery>=0 && s.battery<15 && !low && play(LowBattery,now)){
            low=true;powerChange=None;return;
        }
        if(s.freePercent>=0 && s.freePercent<5 && !full && play(FullDisk,now)){full=true;return;}
        if(heatTicks==5 && !hot && play(Cooling,now)){hot=true;return;}
        auto deliver=[&](Kind& k){
            if(k==None)return false;
            if(now<ready[k]){k=None;return false;}
            if(!play(k,now))return false;
            k=None;return true;
        };
        if(deliver(powerChange) || deliver(internetChange))return;
        if(busyTicks==5 && !moving && play(Moving,now))moving=true;
    }
    void media(ULONGLONG now,bool playing){
        if(!playing){
            if(current==Sing)current=None;
        }else if(!pressureNow){
            if(!playingBefore)ready[Sing]=0;
            play(Sing,now);
        }
        playingBefore=playing;
    }
    void configure(bool live,bool mouse,bool keys,bool preview=false){
        enabled=live;
        if(!live || !keys){
            taps={};phrase={};lastTap=0;stretchDue=letterDue=false;
            if(current==Fast || current==Stretch || current==Letter)current=None;
        }
        if(!live || !mouse){
            turns={};direction=extreme=0;lastMove=0;
            if(current==Stars)current=None;
        }
        if(!live){
            current=None;lastSample=0;away=playingBefore=false;resetSignals();
            if(!preview)active=0;
        }
    }
    void tap(ULONGLONG now){
        if(!enabled)return;
        lastTap=now;
        if(phrase.push(now,2000))letterDue=true;
        if(taps.push(now,2000)){
            stretchDue=true;
            play(Fast,now);
        }
    }
    void move(int from,int to,ULONGLONG now){
        if(!enabled || from==to)return;
        if(!lastMove || now-lastMove>1500){extreme=from;direction=0;turns={};}
        lastMove=now;
        if((direction>0 && to>extreme) || (direction<0 && to<extreme))extreme=to;
        int delta=to-extreme;
        if(std::abs(delta)<26)return;
        if(direction && turns.push(now,1500))play(Stars,now);
        direction=delta>0?1:-1;
        extreme=to;
    }
    void sample(ULONGLONG now,unsigned hour,DWORD idle){
        if(!enabled)return;
        if(lastTap && now-lastTap>2000){taps={};phrase={};}
        if(lastMove && now-lastMove>1500){
            turns={};direction=extreme=0;lastMove=0;
        }
        auto dt=now-lastSample;
        if(lastSample && dt<=2000 && idle<60000)active+=dt;
        lastSample=now;
        if(idle>=180000)active=0;
        if(idle>=600000)away=true;
        if(away && idle<3000 && !overflow(pose(now).kind)){
            away=false;
            current=None;
            play(Wave,now);
        }
        // One opportunity per pause. Don't replay a missed toy after a warning or sleep.
        bool toy=letterDue && lastTap && now-lastTap>=3000;
        if(toy){
            letterDue=false;
            toy=!stretchDue && now-lastTap<5000 && !pressureNow;
        }
        if(lastTap && now-lastTap>=8000){
            if(stretchDue && now-lastTap<12000)play(Stretch,now);
            stretchDue=false;lastTap=0;
        }
        if(idle>=60000)return;
        if(active>=3000000 && idle>=3000 && play(Coffee,now))active=0;
        if(active>=1200000 && (hour>=23 || hour<5))play(Yawn,now);
        if(toy && pose(now).kind==None && play(Letter,now))block=(block+1)%3;
    }
};
