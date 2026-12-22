#pragma once
#include "Pet.h"
#include "Backdrop.h"

namespace pet {
// One cue per situation, not a random selection from all twelve moves. Only
// the timing lives here; the cat's existing nature and paw select the art.
struct Moves {
    enum Cue { Five, Pause, Quiet, None, PlainFive };
    static constexpr unsigned step=75, duration=24*step, greeting=1020, touchMs=1650;
    static constexpr unsigned slot=duration+300, previewMs=3*slot;
    struct Frame {
        Cue cue=None;
        int tick=0;
        static Frame preview(ULONGLONG elapsed){
            if(elapsed>=previewMs || elapsed%slot>=duration)return {};
            return {Cue(elapsed/slot),int(elapsed%slot/step)};
        }
    };
    Cue cue=None;
    ULONGLONG start=0,quietAt=0,pauseAt=0;
    bool touch()const{return cue==Five || cue==PlainFive;}
    bool running(ULONGLONG now)const{
        unsigned length=touch()?touchMs+(cue==Five?duration:0):duration;
        return cue!=None && now>=start && now-start<length;
    }
    void begin(Cue next,ULONGLONG now,unsigned seed){
        cue=next;start=now;
        quietAt=now+45000+1000*(seed%31);
        pauseAt=now+30000;
    }
    // Checked on the existing one-second sample, after shared reactions have
    // first refusal. A missed pause is never queued for later playback.
    Cue opportunity(ULONGLONG now,ULONGLONG lastTap,unsigned seed){
        if(!quietAt)quietAt=now+30000+1000*(seed%17);
        if(lastTap)return now>=pauseAt && now-lastTap>=3000 && now-lastTap<5000?Pause:None;
        return now>=quietAt?Quiet:None;
    }
    // Insert the signature between paw contact and the original shuffled ending.
    Frame pose(ULONGLONG now,int& touchTime)const{
        if(!running(now))return {};
        unsigned t=unsigned(now-start);
        if(touch()){
            if(cue==PlainFive || t<greeting){touchTime=int(t);return {};}
            if(t>=greeting+duration){touchTime=int(t-duration);return {};}
            t-=greeting;
        }
        return {cue,int(t/step)};
    }
};

// Offsets use the same two-cell pixel grid as the body. Paws are specified
// from the body's center out, so the preferred paw mirrors the choreography.
struct Signature {
    enum Eyes { Open, Closed, Smile, Wink } eyes=Open;
    struct Paw { int out=2,top=22;bool pad=false; } left,right;
    int x=0,y=0,headX=0,headY=0,look=0,up=0,tail=0,fold=0;
    bool blush=false,surprise=false;
    Paw& paw(int hand){return hand<0?left:right;}
    void both(int out,int top,bool pad=false){left=right={out,top,pad};}
    // Smooth short ramps, in whole pixel steps. Hold on the readable poses.
    static int ramp(int t,int a,int b,int amount){
        return (std::clamp(t-a,0,b-a)*amount+(b-a)/2)/(b-a);
    }
    Signature(const Cat& c,Moves::Frame frame){
        using M=Moves;
        if(frame.cue==M::None)return;
        const int t=frame.tick,s=c.paw?1:-1;
        auto rise=[&](int n,int a=0,int b=5,int d=17,int e=23){return ramp(t,a,b,n)-ramp(t,d,e,n);};
        auto& main=paw(s);
        switch(c.nature){
        case Nature::Curious: // Curious: investigate a paw, test one last key, follow a firefly.
            if(frame.cue==M::Five){
                headX=s*rise(2);headY=-rise(1);tail=rise(7);
                main={2+rise(2),22-rise(8)};surprise=t>=7 && t<18;
                if(t<6 || t>17)look=s;
            }else if(frame.cue==M::Pause){
                int press=rise(4,7,10,11,13),startle=rise(4,11,13,15,20);
                headY=rise(3)-startle;tail=startle*2;up=t<12?1:0;
                main={2-rise(2),22-rise(6)+press};surprise=startle>0;
                if(t==10 || t==11)eyes=Closed;
            }else{
                look=s*(t<6?-1:t<12?0:t<19?1:0);headX=look*3;
                headY=-rise(2);up=-1;tail=rise(9);surprise=t>5 && t<19;
                main={2+rise(5,10,14,17,21),22-rise(5,10,14,17,21)};
            }
            break;
        case Nature::Shy: // Shy: peek through paws, stifle a giggle, disappear into a tail.
            if(frame.cue==M::Five){
                headY=rise(2);fold=rise(3);blush=t>=4 && t<21;
                both(2,22-rise(11,0,4,16,22));
                paw(-s).top+=rise(5,8,10,14,17);
                if(t>=4 && t<9)eyes=Closed;
                if(t>=9 && t<16)look=-s;
                if(t>=16 && t<20)eyes=Smile;
            }else if(frame.cue==M::Pause){
                int shake=t>=7 && t<16?(t/2%2?1:-1):0;
                headX=shake*s;headY=rise(1);fold=rise(2);
                main={2-rise(5),22-rise(9)+shake};blush=t>3 && t<21;
                if(t>=5 && t<18)eyes=Smile;
            }else{
                headY=rise(5);fold=rise(2);look=s;both(2,22-rise(2));
                if(t>=6 && t<14)eyes=Closed;
            }
            break;
        case Nature::Affectionate: // Affectionate: blow a kiss, knead a cushion, rub one cheek.
            if(frame.cue==M::Five){
                both(2-rise(2)+rise(7,8,12,17,22),22-rise(8)+rise(3,8,12,17,22),t>=10 && t<19);
                headY=rise(2,0,6,8,11)-rise(2,8,12,17,22);tail=rise(8);
                if(t>=4 && t<18)eyes=t<10?Closed:Smile;
            }else if(frame.cue==M::Pause){
                int weight=t>=3 && t<21?((t-3)/3%2?1:-1)*s:0;
                headX=weight;headY=rise(2);tail=rise(5);
                both(2,22-rise(3));if(weight)paw(weight).top+=2;
                if(weight)eyes=Closed;
            }else{
                int rub=rise(3,3,6,8,11)+rise(3,11,14,16,19);
                main={2+rise(6),22-rise(10)};headX=s*(rise(1)+rub);headY=rub/2;
                tail=rise(8);blush=rub>0;if(t>=4 && t<19)eyes=Smile;
            }
            break;
        case Nature::Playful: // Playful: spring up, launch a paper plane, pounce on yarn.
            if(frame.cue==M::Five){
                int jump=rise(9,4,9,11,16);
                y=-jump;headY=rise(4,0,3,4,6)+rise(3,14,17,18,22);
                both(2+rise(7,4,8,12,17),22-rise(15,4,8,12,17),jump>2);
                if(jump>=6)eyes=Smile;else if(headY>=3)eyes=Closed;
            }else if(frame.cue==M::Pause){
                int toss=rise(6,6,10,13,19);
                main={2+toss,22-rise(5)-toss};tail=rise(9);
                headX=s*(toss/2);headY=rise(2,0,5,6,9);look=t>=8?s:0;up=t>=9 && t<21?-1:0;
                if(t>=15 && t<20)eyes=Wink;
            }else{
                int leap=rise(5,7,10,11,14);
                x=s*rise(4,7,13,18,23);y=-leap;headY=rise(4,0,5,7,10)+rise(3,12,15,18,23);
                look=t<13?s:0;tail=rise(10,0,5,8,14);up=1;
                main={2+rise(5,7,12,17,23),22-leap};
                if(t>=13 && t<19)eyes=Smile;
            }
            break;
        }
    }
    // Props are small enough for the 88 x 86 transparent crop. Draw behind
    // the paws so the contact (press, catch, knead) stays legible at 1x.
    void props(backdrop::Canvas& a,const Cat& c,Moves::Frame frame)const{
        using M=Moves;using B=backdrop::Canvas;
        int t=frame.tick,s=c.paw?1:-1;
        if(t==0 || t>=23)return;
        const unsigned ink=B::ink,light=B::white,gold=0xffcd65;
        if(c.nature==Nature::Curious){
            if(frame.cue==M::Five){
                // A brass magnifier enlarges the eye under the moving lens.
                int cx=78+15*s,cy=48+2*((s>0?right:left).top-14);
                a.box(cx-2,cy,5,15,ink);a.box(cx,cy,2,15,gold);
                a.oval(cx,cy,11,11,ink);a.oval(cx,cy,9,9,gold);a.oval(cx,cy,7,7,0xc9ebff);
                if(cy<=51){
                    a.oval(cx,cy,6,6,ink);a.oval(cx,cy,4,5,s>0?c.right:c.left);
                    a.box(cx-1+(t<10?-s:s),cy-4,3,8,ink);
                }
                a.box(cx-4,cy-5,3,3,light);
            }else if(frame.cue==M::Pause){
                int k=69+(t==10 || t==11?5:0);
                a.box(68,k,20,80-k,ink);a.box(70,k+2,16,78-k,0xa5b6d8);
                a.box(71,k+1,14,3,light);
                if(k==69)a.mark(74,74,"#......#/#......#/########",0x515f81);
                if(t>=12 && t<17){a.star(56,73-(t-12)*2,gold);a.star(96,73-(t-12)*2,gold);}
            }else{
                int cx=78+s*(-32+ramp(t,1,16,64)-ramp(t,17,23,27));
                int cy=28-ramp(t,1,8,16)+ramp(t,10,16,9)-ramp(t,16,23,15);
                a.oval(cx,cy,4,4,0xb46f29);a.oval(cx,cy,3,3,0xffe178);a.box(cx-1,cy-1,3,3,light);
                for(int i:{-1,1})a.box(cx+i*4-1,cy-(t%2?3:5),3,3,0xc6e3db);
                if(t>4 && t<17)a.star(cx-10*s,cy+3,gold);
            }
        }else if(c.nature==Nature::Affectionate){
            if(frame.cue==M::Five && t>=9){
                int cy=51-ramp(t,9,22,45);
                a.mark(71,cy,".##.##./#######/#######/.#####./..###../...#...",0xf45376,2);
                a.box(74,cy+2,2,2,0xffdbdb);
                if(t>13){a.star(64,cy+6,gold);a.star(89,cy+6,gold);}
            }else if(frame.cue==M::Pause){
                a.box(52,74,52,9,ink);a.box(55,71,46,13,ink);
                a.box(54,75,48,6,0xb55972);a.box(56,73,44,6,0xf19a9c);
                for(int i:{-1,1})a.box(73+i*12,73+(headX==i?3:0),10,2,0xffcfb5);
            }else if(frame.cue==M::Quiet && blush){
                for(int i:{0,1})a.box(77+s*(33+5*i),45-3*i,2,5,0xffa08a);
            }
        }else if(c.nature==Nature::Playful){
            if(frame.cue==M::Five && y<0){
                a.oval(78,80,15+y,2,0x655274);
                for(int i:{-1,1}){
                    a.box(77+25*i,74+y,2,-y,0xffc45e);a.star(77+33*i,35+y*2,gold);
                }
            }else if(frame.cue==M::Pause && t<21){
                // A folded plane banks outward and then sails over both ears.
                int cx=78+s*(ramp(t,4,11,30)-ramp(t,12,21,65));
                int cy=63-ramp(t,6,12,42)-ramp(t,12,18,11);
                int dir=t<12?s:-s;
                auto wing=[&](int row,int from,int to,unsigned color){
                    a.box(dir>0?cx+from:cx-to,cy+row,to-from+1,2,color);
                };
                for(int i=0;i<4;i++){
                    int edge=9-i*4;
                    wing(i*2-4,-12,edge,ink);
                    wing(i*2-4,-12+i,edge-1,light);
                    wing(i*2-3,edge-6,edge-2,0x84afdb);
                }
                wing(4,-8,-5,0x84afdb);wing(6,-8,-7,0x84afdb);
                if(t>13)for(int i:{1,2})a.box(cx-dir*(12+5*i),cy+i,3,2,0xb3cfe8);
            }else if(frame.cue==M::Quiet){
                int cx=78+s*(33-ramp(t,2,12,12)+ramp(t,17,23,12));
                a.oval(cx,76,8,8,ink);a.oval(cx,76,6,6,0xe9607e);
                for(int i=0;i<4;i++)a.box(cx-5+2*i,76-i+(t/2)%3,5,2,0xffb7aa);
            }
        }
    }
    void blanket(backdrop::Canvas& a,const Cat& c,unsigned shade,int tick)const{
        int n=ramp(tick,0,6,43)-ramp(tick,17,23,43);
        int tip=102-n,top=73-n/3;
        // The tip curls up against the cheek; the root stays by the back foot.
        for(int pass:{0,2}){
            unsigned color=pass?shade:backdrop::Canvas::ink;
            a.oval(102,72,9-pass,9-pass,color);
            a.box(tip,69+pass,n,13-2*pass,color);
            a.oval(tip,top,7-pass,7-pass,color);
            a.box(tip-7+pass,top,14-2*pass,76-top,color);
            a.oval(tip,75,7-pass,6-pass,color);
        }
        a.box(tip-2,71,n+6,3,c.fur);
        a.oval(tip,top,5,5,c.tail==1?backdrop::Canvas::white:c.fur);
        if(c.striped() || c.tail==3)for(int i=95;i>tip+5;i-=9)a.box(i,70,4,10,c.fur);
    }
};
}
