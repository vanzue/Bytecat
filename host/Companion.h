#pragma once
#include "Interaction.h"
#include "ReactionArt.h"
#include "Personality.h"
#include <algorithm>
#include <array>

// One observation per second. Reactions never alter the monitoring data.
struct Companion {
    enum Mood { Alert, Curious, Focus, Hot, Proud, Drowsy, Asleep, Welcome, Count };
    enum Sky { Dawn, Day, Sunset, Night };
    struct Pose { Mood mood; Sky sky; unsigned beat; bool blink; bool twitch; };
    static constexpr unsigned sceneMs=2000, previewMs=Count*sceneMs;
    Interaction activity;
    Reactions::Kind previewKind=Reactions::None;
    static constexpr unsigned movesDemo=2+Reactions::Count;
    bool previewMoves=false;
    unsigned demoDuration()const{
        if(previewMoves)return pet::Moves::previewMs;
        return previewKind==Reactions::None?previewMs:Reactions::scenes[previewKind].duration;
    }
    Reactions::Frame reaction(ULONGLONG now)const{
        return demo?Reactions::frame(previewKind,now-demo):activity.reactions.pose(now);
    }
    Mood mood=Alert;
    Sky sky=Day;
    unsigned busy=0,high=0,easy=0,quiet=0,look=0,memory=0;
    bool sleeping=false,started=false;
    ULONGLONG until=0,blinkAt=0,twitchAt=0,demo=0;
    static Sky light(unsigned h){
        return h<5 || h>=20?Night:h<8?Dawn:h<17?Day:Sunset;
    }
    void observe(ULONGLONG now,unsigned hour,DWORD idle,float cpu,float gpu,float ram,float vram){
        sky=light(hour);
        float work=std::max(cpu,gpu);
        bool pressure=ram>=92 || vram>=96;
        high=work>=85?high+1:0;
        memory=pressure?memory+1:0;
        busy=work>=40?busy+1:0;
        easy=work<25 && !pressure?easy+1:0;
        quiet=work<12 && !pressure?quiet+1:0;
        look=work>=15?look+1:0;
        if(sleeping && idle<3000){mood=Welcome;until=now+4000;}
        sleeping=idle>=180000;
        if(high>=3 || memory>=8){mood=Hot;until=now+3000;}
        else if(now>=until){
            if(busy>=3 || (mood==Hot && easy<3))mood=Focus;
            else if(mood==Focus || mood==Hot){
                if(easy>=3){mood=Proud;until=now+4000;}
            }else if(sleeping && quiet>=5)mood=Asleep;
            else if(quiet>=5 && (idle>=60000 || (sky==Night && idle>=15000)))mood=Drowsy;
            else if(look>=2 || (mood==Curious && quiet<3))mood=Curious;
            else mood=Alert;
        }
        if(now>=blinkAt+180)blinkAt=now+5000+(now%6)*1000;
        if(now>=twitchAt+300)twitchAt=now+13000+(now%8)*1000;
    }
    void sample(HWND w, const auto& data,int mode,bool playing=false){
        SYSTEMTIME local{};GetLocalTime(&local);
        LASTINPUTINFO info{sizeof(info),0};
        bool hasIdle=GetLastInputInfo(&info)!=FALSE;
        DWORD idle=hasIdle?GetTickCount()-info.dwTime:0;
        auto now=GetTickCount64();
        if(!started){started=true; mood=Welcome;until=now+2000;}
        observe(now,local.wHour,idle,data.history[0].back(),data.history[2].back(),
                data.history[1].back(),data.history[3].back());
        // Schedule only the end of brief gestures; the existing one-second tick starts them.
        if(!IsWindowVisible(w) || mode>=2 || demo)return;
        if(data.count)activity.reactions.pressure(now,data.history[1].back(),data.history[3].back());
        activity.reactions.status(now,{data.details.ac,data.details.battery,data.internetState(),data.gpuCelsius,
            data.disk.busy,data.disk.totalBytes?float(100.*data.disk.freeBytes/data.disk.totalBytes):-1.f});
        if(hasIdle)activity.reactions.sample(now,local.wHour,idle);
        activity.reactions.media(now,playing);
        activity.refresh(w,now);
        if(reaction(now).kind!=Reactions::None)return;
        if(now+1000>=blinkAt && now<blinkAt){blinkAt=now;SetTimer(w,7,145,nullptr);}
        if(now+1000>=twitchAt && now<twitchAt){twitchAt=now;SetTimer(w,8,255,nullptr);}
    }
    Pose pose(ULONGLONG now) const {
        if(demo && !previewMoves && previewKind==Reactions::None && now>=demo && now-demo<previewMs){
            unsigned t=unsigned(now-demo),step=t/sceneMs,ms=t%sceneMs;
            constexpr Sky sceneSky[]={Dawn,Day,Day,Sunset,Sunset,Night,Night,Dawn};
            return {Mood(step),sceneSky[step],ms/400,ms>=1300 && ms<1450,ms>=400 && ms<700};
        }
        return {mood,sky,unsigned(now/1000),now>=blinkAt && now<blinkAt+140,
                now>=twitchAt && now<twitchAt+250};
    }
    // Co-ordinates in a 46 x 17 pixel header. The cat occupies the right 27 columns.
    static void paint(Pose pose,int mode,auto dot,Interaction::Gesture action={},
                      const pixel::Palette& colors=pixel::terminal,Reactions::Frame frame={},
                      coat::Kind look=coat::Theme){
        bool flying=false;
        if(mode<2 && frame.kind==Reactions::None){
            for(int i=0;i<7;i++)if(action.letters[i]){
                flying=true;
                if(!action.dx){action.dx=i==0?1:i<3?0:-1;action.dy=-1;}
                break;
            }
        }
        bool reacting=action.dx || action.dy || action.paw;
        if(reacting)pose.mood=Alert;
        auto [m,s,t,blink,flick]=pose;
        if(mode==3)return;
        const unsigned mint=colors.accent[0], ice=colors.accent[2];
        const unsigned gold=colors.highlight(0xffcb83),peach=colors.highlight(0xff9588);
        auto stamp=[&](int x,int y,unsigned color,const char* pattern){
            int col=x;
            for(auto p=pattern;*p;p++){
                if(*p=='/'){++y;col=x;continue;}
                if(*p=='#')dot(col,y,color);
                ++col;
            }
        };
        ReactionArt art{frame.kind,frame.ms,frame.block};
        if(!flying && mode!=1 && (mode==2 || !art.coversSky())){
            int x=mode==2?33:0;
            if(s==Day){
                stamp(x,3,gold,".....#...../.#.......#./...#####.../..#.....#../..#.....#../#.#.....#.#/..#.....#../..#.....#../...#####.../.#.......#./.....#.....");
            }else if(s==Night){
                stamp(x,3,ice,"...###../..###.../.###..../.###..../.###..../.####..#/..######/...####.");
                stamp(x+8,3,(t%4==0)?colors.text:colors.border,".#./###/.#.");
                dot(x+8,12,ice);
            }else{
                stamp(x,6,s==Dawn?gold:peach,".....#...../.#.......#./....###..../...#...#.../..#.....#../###########");
                stamp(x+2,13,colors.border,"#######");
                stamp(x+4,15,colors.divider,"###");
            }
        }
        if(mode==2)return;
        if(frame.kind!=Reactions::None){
            art.paint(colors,dot,look);
            return;
        }
        const bool nap=m==Asleep;
        const bool tilt=(m==Curious || m==Welcome);
        int x=19,y=flying?2:action.paw?0:nap?2:(m==Proud || m==Welcome) && t%3==1?0:1;
        const unsigned rim=coat::outline(look,nap?colors.border:m==Hot && !colors.spot?gold:colors.secondary);
        // Tuck the ears below the letter lane. Keep every pose in 46 × 17.
        auto pen=[&](int a,int b,unsigned color){
            if(!flying || b>=3)dot(x+a,y+b,color);
        };
        auto mark=[&](int a,int b,unsigned color,const char* pattern){stamp(x+a,y+b,color,pattern);};
        // Fill the silhouette behind the eyes for contrast over light wallpapers.
        constexpr int left[]={4,4,4,4,4,3,3,3,3,3,3,4,5,7,9};
        for(int row=0;row<15;row++){
            int l=left[row];
            for(int a=l;a<=26-l;a++)if(row>=4 || a<=4+row || a>=22-row)pen(a,row,colors.background);
        }
        for(int side:{0,1}){
            auto sideDot=[&](int a,int b,unsigned c){pen(side?26-a:a,b,c);};
            bool ear=(side && (flick || tilt)) || (side? action.dx>0 : action.dx<0);
            for(int b=0;b<5;b++){
                if(b==0 && ear)continue;
                sideDot(4,b,rim);sideDot(5+b,b,rim);
            }
            if(ear){sideDot(5,1,rim);sideDot(6,1,rim);}
            sideDot(5,3,colors.divider);
            if(flying){sideDot(5,3,rim);sideDot(6,3,rim);}
            for(int row=5;row<=14;row++)sideDot(left[row],row,rim);
            sideDot(6,13,rim);sideDot(8,14,rim);
            for(int a=0;a<3;a++){
                sideDot(a,8,colors.border);sideDot(a,11-(a==2),colors.border);
            }
        }
        mark(9,4,rim,"#########");
        mark(9,14,rim,"#########");
        coat::paint(look,pen);
        const unsigned eye=coat::eyes(look,m==Hot?gold:m==Drowsy || nap?ice:colors.highlight(mint));
        const unsigned lip=coat::mouth(look,mint);
        for(int a:{6,16}){
            bool right=a==16;
            if(nap || (blink && m!=Welcome))mark(a,9,eye,"#####");
            else if(reacting){
                int leftEye=a+1+action.dx,topEye=std::min(action.paw?6:8,7+action.dy);
                mark(leftEye,topEye,eye,"###/###/###");
                pen(leftEye+(action.dx>0?2:0),topEye,0xffffff);
            }else switch(m){
            case Alert: mark(a+1,7,eye,"###/###/###");pen(a+1,7,colors.text);break;
            case Curious:mark(a+2,6,eye,"###/###/###/###");pen(a+2,6,0xffffff);break;
            case Focus:mark(a,6,eye,right?"...##/.##../##.../.###.":"##.../..##./...##/.###.");break;
            case Hot:mark(a,6,eye,right?"...##/.##../#..../.##../...##":"##.../..##./....#/..##./##...");break;
            case Proud:mark(a,7,eye,".###./#...#");break;
            case Drowsy:mark(a,8,eye,"#####/.###.");break;
            case Welcome:mark(a,5,colors.highlight(0xff9eae),".#.#./#####/#####/.###./..#..");break;
            default:break;
            }
        }
        if(action.paw){
            mark(12,11,lip,"###");
            int keyboardY=flying?13:15;
            mark(1,keyboardY,colors.border,"#########################");
            for(int k=2;k<26;k+=3)pen(k,keyboardY-1,colors.divider);
            for(int side:{-1,1}){
                int px=flying?(side<0?1:19):(side<0?4:16);
                int py=keyboardY-(side==action.paw?3:5);
                for(int col=0;col<7;col++)for(int row=0;row<5;row++)pen(px+col,py+row,colors.background);
                mark(px,py,side==action.paw?mint:colors.secondary,"..###../.#...#./#.....#/#.#.#.#/.#####.");
                if(side==action.paw)mark(side<0?0:24,keyboardY-4,gold,".#./#.#");
            }
        }else if(m==Hot){
            mark(12,10,coat::mouth(look,peach),"###/#.#/###");
            mark(24,2,ice,".#./.#./###/###/.#.");
        }else if(m==Focus)mark(12,11,lip,"###");
        else if(m==Curious)mark(12,10,lip,"###/#.#/###");
        else if(nap || m==Drowsy){
            mark(12,11,coat::mouth(look,ice),".#./#.#");
            if(nap)mark(-5,3-int(t%3),ice,"####/...#/..#./.#../####");
        }else{
            mark(10,11,lip,"#..#..#/.##.##.");
            if(m==Proud || m==Welcome){
                mark(5,10,peach,"##");mark(20,10,peach,"##");
                if(m==Proud)mark(-5,3,mint,t%2?".#./###/.#.":".../.#.");
            }
        }
    }
};



