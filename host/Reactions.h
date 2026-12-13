#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>

// All timestamps are monotonic milliseconds. Only the local hour uses wall time.
struct Reactions {
    enum Kind { Fast, Stretch, Stars, Yawn, Coffee, Wave, Count, None=Count };
    struct Scene { const wchar_t* name; unsigned duration,cooldown; };
    static constexpr Scene scenes[Count]={
        {L"Fast Paws",2400,20000}, {L"Big Stretch",3000,120000},
        {L"Seeing Stars",2400,45000}, {L"Midnight Yawn",3500,3600000},
        {L"Coffee for You",4400,5400000}, {L"Welcome Back",3800,0}
    };
    struct Frame {
        Kind kind=None;
        unsigned ms=0;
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
    Pulses<4> turns;
    int direction=0,extreme=0;
    ULONGLONG lastMove=0,lastTap=0;
    bool stretchDue=false,away=false,enabled=false;
    ULONGLONG lastSample=0,active=0,start=0;
    ULONGLONG ready[Count]{};
    Kind current=None;
    Frame pose(ULONGLONG now)const{return frame(current,now-start);}
    bool play(Kind k,ULONGLONG now){
        if(!enabled || now<ready[k] || pose(now).kind!=None)return false;
        current=k;start=now;ready[k]=now+scenes[k].cooldown;
        return true;
    }
    void configure(bool live,bool mouse,bool keys,bool preview=false){
        enabled=live;
        if(!live || !keys){
            taps={};lastTap=0;stretchDue=false;
            if(current==Fast || current==Stretch)current=None;
        }
        if(!live || !mouse){
            turns={};direction=extreme=0;lastMove=0;
            if(current==Stars)current=None;
        }
        if(!live){
            current=None;lastSample=0;away=false;
            if(!preview)active=0;
        }
    }
    void tap(ULONGLONG now){
        if(!enabled)return;
        lastTap=now;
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
        if(lastTap && now-lastTap>2000)taps={};
        if(lastMove && now-lastMove>1500){
            turns={};direction=extreme=0;lastMove=0;
        }
        auto dt=now-lastSample;
        if(lastSample && dt<=2000 && idle<60000)active+=dt;
        lastSample=now;
        if(idle>=180000)active=0;
        if(idle>=600000)away=true;
        if(away && idle<3000){
            away=false;
            current=None;
            play(Wave,now);
        }
        if(lastTap && now-lastTap>=8000){
            if(stretchDue && now-lastTap<12000)play(Stretch,now);
            stretchDue=false;lastTap=0;
        }
        if(idle>=60000)return;
        if(active>=3000000 && idle>=3000 && play(Coffee,now))active=0;
        if(active>=1200000 && (hour>=23 || hour<5))play(Yawn,now);
    }
};
