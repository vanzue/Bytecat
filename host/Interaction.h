#pragma once
#include <algorithm>
#include <cmath>

// Only the last position and short-lived animation state are needed.
struct Interaction {
    struct Gesture {
        int dx=0,dy=0,paw=0;
        bool operator==(const Gesture&)const=default;
    };
    POINT prev{};
    bool tracking=false, keyboard=false, baseline=false;
    int dx=0,dy=0,side=-1;
    ULONGLONG moveAt=0,tapAt=0,preview=0;
    static constexpr unsigned demoMs=8000;
    Gesture shown{};
    static constexpr UINT_PTR timer=9;
    void clear(){
        baseline=false;dx=dy=0;moveAt=tapAt=0;shown={};
    }
    void enable(HWND w,bool mouse,bool keys){
        if(keys!=keyboard){
            // The only registered device is a keyboard. WM_INPUT is a pulse only:
            // no input payload is ever opened, decoded or stored.
            RAWINPUTDEVICE device{1,6,keys?DWORD(RIDEV_INPUTSINK):DWORD(RIDEV_REMOVE),keys?w:nullptr};
            if(RegisterRawInputDevices(&device,1,sizeof(device)))keyboard=keys;
        }
        if(tracking!=mouse){
            tracking=mouse;baseline=false;moveAt=0;
        }
        if(!keys)tapAt=0;
        if(mouse || keys || preview)SetTimer(w,timer,75,nullptr);
        else {KillTimer(w,timer);clear();}
    }
    void move(POINT p,ULONGLONG now){
        if(!baseline){prev=p;baseline=true;return;}
        int a=p.x-prev.x,b=p.y-prev.y;
        int ax=std::abs(a),ay=std::abs(b);
        if(std::max(ax,ay)<3)return;
        prev=p;
        dx=ax*3<ay?0:(a>0?1:-1);
        dy=ay*3<ax?0:(b>0?1:-1);
        moveAt=now;
    }
    bool tap(ULONGLONG now){
        if(tapAt && now-tapAt<110)return false;
        side=-side;tapAt=now;
        return true;
    }
    static Gesture example(unsigned t){
        if(t<400)return {};
        if(t<3400){
            constexpr int dir[][2]={{-1,0},{-1,-1},{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1}};
            auto& v=dir[(t-400)/375];return {2*v[0],v[1],0};
        }
        if(t>=4000 && t<7200){
            unsigned beat=t<5200?(t-4000)/300:4+(t-5200)/150;
            return {0,1,beat%2?-1:1};
        }
        return {};
    }
    Gesture pose(ULONGLONG now) const {
        if(preview && now>=preview && now-preview<demoMs)return example(unsigned(now-preview));
        Gesture g;
        if(tapAt && now-tapAt<260){g.paw=side;g.dy=1;}
        if(moveAt && now-moveAt<600){
            g.dx=dx*(now-moveAt<430?2:1);
            g.dy=dy;
        }
        return g;
    }
    void update(HWND w,ULONGLONG now){
        if(tracking && !preview){
            POINT p{};
            if(GetCursorPos(&p))move(p,now);
            else baseline=false;
        }
        auto next=pose(now);
        if(next!=shown){shown=next;InvalidateRect(w,nullptr,FALSE);}
    }
};

