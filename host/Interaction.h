#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <string_view>
#include "Reactions.h"

// Raw input contributes timing only. Literal glyphs come exclusively from
// Bytecat's focused typing pad; no global key payloads are inspected.
struct Interaction {
    struct Gesture {
        int dx=0,dy=0,paw=0;
        // One Unicode scalar per 75 ms column, newest on the right.
        std::array<char32_t,7> letters{};
        bool operator==(const Gesture&)const=default;
    };
    static constexpr int typedMode=3;
    static constexpr unsigned step=75,lifetime=7*step;
    static constexpr std::string_view alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-*/=?&@#$%";
    struct Flight { ULONGLONG start=0; char32_t glyph=0; };
    std::array<Flight,7> flights{};
    int letterMode=1;
    ULONGLONG burstStart=0;
    std::minstd_rand generator{unsigned(GetTickCount64())^GetCurrentProcessId()};
    void clearLetters(){flights={};shown.letters={};burstStart=0;}
    void setLetters(int mode){
        if(mode!=letterMode){clearLetters();letterMode=mode;}
    }
    void pushGlyph(char32_t glyph,ULONGLONG now){
        // A fast burst or one IME commit can deliver several glyphs in a tick.
        // Move older glyphs left instead of queueing a replay of the text.
        Flight newest{now,glyph};
        for(auto& f:flights){
            std::swap(f,newest);
            if(!newest.start || f.start<=step)break;
            newest.start=std::min(newest.start,f.start-step);
        }
    }
    void fly(ULONGLONG now){
        if(!letterMode || letterMode==typedMode)return;
        if(letterMode==1){
            if(!burstStart || now-burstStart>=30000)burstStart=now;
            if(now-burstStart>=3000)return;
        }
        char32_t glyph;
        do glyph=alphabet[generator()%alphabet.size()];while(glyph==flights.front().glyph);
        pushGlyph(glyph,now);
    }
    void typed(char32_t glyph,ULONGLONG now){
        if(letterMode!=typedMode || preview || glyph<33 || glyph==127 || glyph>0x10ffff ||
            (glyph>=0xd800 && glyph<=0xdfff))return;
        pushGlyph(glyph,now);
    }
    POINT prev{};
    bool tracking=false, keyboard=false, baseline=false;
    int dx=0,dy=0,side=-1;
    ULONGLONG moveAt=0,tapAt=0,preview=0;
    static constexpr unsigned demoMs=8000;
    Gesture shown{};
    Reactions reactions;
    Reactions::Frame shownReaction{};
    static constexpr UINT_PTR timer=9;
    void clear(){
        baseline=false;dx=dy=0;moveAt=tapAt=0;shown={};clearLetters();
    }
    bool ticking=false;
    void schedule(HWND w){
        bool needed=tracking || keyboard || preview || flights.front().start || shownReaction.kind!=Reactions::None;
        if(needed==ticking)return;
        if(needed)ticking=SetTimer(w,timer,75,nullptr)!=0;
        else {KillTimer(w,timer);ticking=false;}
    }
    void enable(HWND w,bool mouse,bool keys,bool liveReactions,bool demo){
        if(keys!=keyboard){
            // The only registered device is a keyboard. WM_INPUT is a pulse only:
            // no input payload is ever opened, decoded or stored.
            RAWINPUTDEVICE device{1,6,keys?DWORD(RIDEV_INPUTSINK):DWORD(RIDEV_REMOVE),keys?w:nullptr};
            if(RegisterRawInputDevices(&device,1,sizeof(device)))keyboard=keys;
        }
        if(tracking!=mouse){
            tracking=mouse;baseline=false;moveAt=0;prev={};
        }
        if(!keys){tapAt=0;clearLetters();}
        reactions.configure(liveReactions,mouse,keys,demo);
        shownReaction=reactions.pose(GetTickCount64());
        if(!mouse && !keys)clear();
        schedule(w);
    }
    void move(POINT p,ULONGLONG now){
        if(!baseline){prev=p;baseline=true;return;}
        int a=p.x-prev.x,b=p.y-prev.y;
        int ax=std::abs(a),ay=std::abs(b);
        if(std::max(ax,ay)<3)return;
        reactions.move(prev.x,p.x,now);
        prev=p;
        dx=ax*3<ay?0:(a>0?1:-1);
        dy=ay*3<ax?0:(b>0?1:-1);
        moveAt=now;
    }
    bool tap(ULONGLONG now){
        if(tapAt && now-tapAt<110)return false;
        side=-side;tapAt=now;
        fly(now);
        reactions.tap(now);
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
        if(preview && now>=preview && now-preview<demoMs){
            unsigned t=unsigned(now-preview);
            auto g=example(t);
            if(letterMode && letterMode!=typedMode && t>=4000 && t<7600){
                std::minstd_rand demo{unsigned(preview)};
                for(unsigned n=0;n<18;n++){
                    unsigned pulse=n<4?4000+n*300:5200+(n-4)*150;
                    char32_t glyph=alphabet[demo()%alphabet.size()];
                    if(pulse<=t && t-pulse<lifetime)g.letters[(t-pulse)/step]=glyph;
                }
            }
            return g;
        }
        Gesture g;
        if(tapAt && now-tapAt<260){g.paw=side;g.dy=1;}
        for(const auto& f:flights){
            if(!f.start || now<f.start)continue;
            auto phase=(now-f.start)/step;
            if(phase<g.letters.size())g.letters[size_t(phase)]=f.glyph;
        }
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
        refresh(w,now);
    }
    void refresh(HWND w,ULONGLONG now){
        for(auto& f:flights)if(f.start && now>=f.start && now-f.start>=lifetime)f={};
        auto next=pose(now);
        auto reaction=reactions.pose(now);
        if(next!=shown || reaction!=shownReaction){
            shown=next;shownReaction=reaction;
            schedule(w);
            InvalidateRect(w,nullptr,FALSE);
        }
    }
};

