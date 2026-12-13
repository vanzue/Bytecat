#pragma once
#include "Reactions.h"
#include <cmath>

// Pixel choreography shared by live reactions and tray previews.
// The title bar always reserves exactly 46 x 17 cells, even during entrances.
struct ReactionArt {
    Reactions::Kind kind;
    unsigned ms;
    bool span(unsigned a,unsigned b)const{return ms>=a && ms<b;}
    double ramp(int a,int b)const{return std::clamp((double(ms)-a)/(b-a),0.,1.);}
    static int round(double n){return int(std::floor(n+.5));}
    bool spin()const{return kind==Reactions::Stars && span(620,1710);}
    bool coffee()const{return kind==Reactions::Coffee && span(280,4100);}
    bool wave()const{return kind==Reactions::Wave && ms<3270;}
    bool spill()const{return Reactions::overflow(kind);}
    bool song()const{return kind==Reactions::Sing && ms<4800;}
    bool coversSky()const{return spin() || coffee() || wave() ||
        (spill() && span(525,2700)) || (song() && ms>=300);}

    void paint(const pixel::Palette& palette,auto& plot)const{
        const auto bg=palette.background,white=palette.text,rim=palette.secondary,
                   mid=palette.border,dim=palette.divider;
        const auto eye=palette.accent[0],honey=palette.accent[1],
                   sky=palette.accent[2],rose=palette.accent[3];
        constexpr unsigned gold=0xffcd77,pink=0xff9693;
        auto dot=[&](int x,int y,unsigned c){
            if(unsigned(x)<46 && unsigned(y)<17)plot(x,y,c);
        };
        auto box=[&](int x,int y,int w,int h,unsigned c){
            for(int j=0;j<h;j++)for(int i=0;i<w;i++)dot(x+i,y+j,c);
        };
        auto stamp=[&](int x,int y,unsigned c,const char* pattern){
            int u=x;
            for(auto p=pattern;*p;p++){
                if(*p=='/'){y++;u=x;continue;}
                if(*p=='#')dot(u,y,c);
                u++;
            }
        };
        auto sparkle=[&](int x,int y,unsigned c,bool big){
            stamp(x,y,c,big?".#./###/.#.":"#");
        };
        auto heart=[&](int x,int y){stamp(x,y,pink,".#.#./#####/#####/.###./..#..");};
        int t=int(ms/100);
        bool fast=kind==Reactions::Fast && ms<2110;
        bool stretch=kind==Reactions::Stretch && ms<2550;
        bool yawn=kind==Reactions::Yawn && ms<3030;
        const auto bits=kind==Reactions::RamSpill?honey:rose;
        const int beat=int(ms/150)%4;
        int x=19,y=1,dx=0,dy=0,paw=0,ear=0;
        enum { Round,Shut,Happy,Sleepy,Spiral,Heart,Focused } eyes=Round;
        enum { Smile,Line,Open,Yawning,Spout,Chirp } mouth=Smile;
        bool blush=false;
        double lift=0;
        if(fast){
            int tap=int(ms)/(ms<360?180:100);
            paw=ms<1800?(tap%2?1:-1):ms>1930?1:0;
            y=tap%2;dy=1;eyes=ms<430?Round:Focused;mouth=Line;
            if(span(520,1770))ear=3;
        }
        if(stretch){
            lift=ramp(460,1160)-ramp(1740,2330);
            y=1+round(2*ramp(0,320)-3*ramp(400,950)+ramp(1850,2360));
            eyes=span(250,2180)?Happy:ms>2300?Shut:Round;
            mouth=lift>.5?Open:Smile;blush=lift>.4;ear=ms<500?3:0;
        }
        if(kind==Reactions::Stars){
            if(ms<620){dx=t%2?2:-2;x+=dx>0?0:-1;}
            if(spin()){
                constexpr int sway[]={0,-1,-2,-1};
                x+=sway[t%4];y=t%4<2?1:2;
                eyes=Spiral;mouth=Open;ear=t%4<2?1:2;
            }else if(span(1710,1940) || span(2040,2200))eyes=Shut;
        }
        if(yawn){
            double opening=ramp(690,1340)-ramp(1930,2540);
            y=1+round(2*ramp(0,560)-3*opening-2*ramp(2470,3050));
            eyes=opening>.15?Shut:Sleepy;ear=3;
            mouth=opening>.55?Yawning:opening>.08?Open:Line;
        }
        if(coffee()){
            y=1+round(2*(ramp(290,670)-ramp(970,1400)));
            x-=round(2*(ramp(920,1500)-ramp(2260,2850)));
            if(ms<2100){dx=-2;dy=1;mouth=Line;}
            if(span(2100,2290))eyes=Shut;
            if(span(2290,3340)){eyes=Happy;blush=true;ear=1;}
            if(ms>=3340)dx=-1;
        }
        if(wave()){
            y=round(12-12*ramp(90,660)+ramp(760,940));
            if(ms<490)eyes=Shut;
            if(span(770,2460)){eyes=Happy;blush=true;ear=1;}
            if(span(2500,3160)){eyes=Heart;blush=true;}
        }

        if(spill()){
            // Puff up, lean into the burst, then glance down at the mess.
            ear=span(300,2175)?3:0;
            if(ms<600){
                y=ms<300?1:0;eyes=ms<300?Round:Shut;mouth=Line;
            }else if(ms<1950){
                x=16+beat%2;y=beat/2;eyes=Focused;mouth=Spout;
            }else if(ms<2700){
                y=2;eyes=ms<2175?Shut:Round;dx=-2;dy=1;mouth=Line;
            }else if(ms<3000)eyes=Shut;
        }
        if(song()){
            y=beat==1?0:beat==3?2:1;
            x=18+(ms/600)%2;
            ear=beat==1?1:beat==3?2:0;
            dx=-1;
            if(span(450,4350)){
                eyes=span(1650,2250) || span(3300,3750)?Shut:Happy;
                mouth=beat==3?Smile:beat==0?Open:Chirp;
            }
        }
        auto pen=[&](int a,int b,unsigned c){dot(x+a,y+b,c);};
        auto mark=[&](int a,int b,unsigned c,const char* s){stamp(x+a,y+b,c,s);};
        constexpr int edge[]={4,4,4,4,4,3,3,3,3,3,3,4,5,7,9};
        for(int b=0;b<15;b++)box(x+edge[b],y+b,27-2*edge[b],1,bg);
        for(int side:{0,1}){
            auto p=[&](int a,int b,unsigned c){pen(side?26-a:a,b,c);};
            bool fold=(ear & (1<<side))!=0;
            for(int b=fold?2:0;b<5;b++){p(4,b,rim);p(5+b,b,rim);}
            if(fold){p(5,2,rim);p(6,2,rim);p(3,3,rim);}
            p(5,3,mid);
            for(int b=5;b<15;b++)p(edge[b],b,rim);
            p(6,13,rim);p(8,14,rim);
            for(int a=0;a<3;a++){p(a,8,mid);p(a,11-(a==2),mid);}
        }
        mark(9,4,rim,"#########");mark(9,14,rim,"#########");
        for(int a:{6,16}){
            if(eyes==Happy)mark(a,7,eye,".###./#...#");
            else if(eyes==Shut)mark(a,9,eye,"#####");
            else if(eyes==Sleepy)mark(a,8,eye,"#####/.###.");
            else if(eyes==Spiral)mark(a,6,honey,t%3?"#####/#...#/#.#.#/#.###/##...":"...##/###.#/#.#.#/#...#/#####");
            else if(eyes==Heart)heart(x+a,y+5);
            else if(eyes==Focused)mark(a,6,eye,a==6?"##.../..##./...##/.###.":"...##/.##../##.../.###.");
            else{
                int ex=a+1+dx,ey=7+dy;
                mark(ex,ey,eye,"###/###/###");pen(ex+(dx>0?2:0),ey,white);
            }
        }
        if(blush){mark(5,10,pink,"##");mark(20,10,pink,"##");}
        if(mouth==Line)mark(12,11,eye,"###");
        if(mouth==Spout)mark(9,10,bits,".####./#....#/#....#/.####.");
        if(mouth==Chirp){
            mark(11,10,pink,".###./#...#/#...#/.###.");
            mark(12,12,white,"###");
        }
        if(mouth==Smile)mark(10,11,eye,"#..#..#/.##.##.");
        if(mouth==Open)mark(12,10,honey,"###/#.#/###");
        if(mouth==Yawning){mark(11,10,pink,".###./#...#/#...#/.###.");mark(12,12,rose,"###");}

        auto pad=[&](int u,int v,unsigned c,bool beans=false){
            box(u+1,v+1,5,4,bg);
            box(u,v+2,7,3,bg);
            stamp(u,v,c,"..###../.#...#./#.....#/#.....#/#.....#/.#####.");
            if(beans)stamp(u+1,v+2,pink,"#.#.#/.###.");
            else stamp(u+2,v+3,c,"#.#");
        };
        if(spill()){
            if(span(225,600)){
                mark(4,10,bits,".##./#..#/.##.");mark(18,10,bits,".##./#..#/.##.");
            }
            if(span(525,2025))mark(24,1,sky,".#./.#./###/###/.#.");
            if(span(600,1950)){
                mark(7,11,bits,"######/#####");
                mark(6,11,white,"##");
            }
            // Staggered parabolas terminate at the bottom of the title bar.
            for(int n=0;n<9;n++){
                int age=int(ms)-600-150*n;
                if(age<0 || age>=900)continue;
                double p=std::min(age/675.,1.);
                int u=22-round((11+((n*7)%11))*p);
                int v=11+round(3*p-(4+n%4)*4*p*(1-p));
                if(age>=675)v-=age==750?2:1;
                if(kind==Reactions::RamSpill){
                    if(age>=675)stamp(u-1,14,bits,age==675?"#...#/..#..":".#.#./#...#");
                    else{
                        stamp(u,v,bits,n%3?"..#/.##/###/.#.":"..#./.###/####/.##.");
                        dot(u+1,v+1,white);
                        if(n%3)dot(u+4,v+2,bits);
                    }
                }else{
                    stamp(u,v,bits,n%2?"###/#.#/###":"####/####/####");
                    dot(u,v,white);
                    if(n%2==0)stamp(u+1,v+2,mid,"###");
                }
            }
            if(span(2025,2550))pad(24,11,rim);
        }
        if(song()){
            int u=17+beat%2,v=5+round(12*(1-ramp(0,450)+ramp(4350,4800)));
            // Diagonal handle, metal grille, tiny switch and a paw around it.
            stamp(u-4,v+4,mid,".....##/....###/...###./..###../.###.../###....");
            stamp(u-4,v+4,rim,".....#./....#../...#.../..#..../.#...../#......");
            stamp(u,v,white,"..###../.#####./#######/#######/#######/.#####./..###..");
            stamp(u,v,dim,"......./..#.#../.#.#.#./#.#.#.#/.#.#.#./..#.#..");
            stamp(u,v+5,eye,".#####./..###..");
            pad(u-5,v+6,rim);
            for(int n=0;n<7;n++){
                int age=int(ms)-375-n*600;
                if(age<0 || age>=1125)continue;
                int a=8-(age/225)+((age/150)%2)-4*(n%2);
                int b=9-age/105;
                auto color=n%2?rose:eye;
                stamp(a,b,color,n%2?"..##/..#./..#./###./###.":"..####/..#..#/..#..#/.##.##/###.##/##....");
            }
            if(span(1050,4200) && beat==1)sparkle(14,2,honey,true);
        }
        if(fast){
            box(20,15,25,1,mid);
            for(int n=21;n<45;n+=3)dot(n,14,dim);
            for(int side:{-1,1}){
                int u=side<0?22:36;
                bool down=paw==side;
                pad(u,down?11:9,down?eye:rim);
                if(down)sparkle(side<0?18:43,12,gold,true);
            }
            if(span(450,1810)){
                stamp(15,4,sky,t%2?"..#/.#./#..":".../..#/.#.");
                dot(17,9,honey);
            }
        }
        if(stretch && span(360,2400)){
            for(int u:{18,39}){
                int v=11-round(lift*8);
                box(u+2,v+4,3,12-v,bg);
                box(u+1,v+4,1,12-v,mid);
                box(u+5,v+4,1,12-v,mid);
                pad(u,v,rim,lift>.6);
            }
            if(lift>.8)sparkle(14,2+t%2,gold,true);
        }
        if(spin()){
            for(int k=0;k<3;k++){
                double a=t*.53+k*2.094;
                sparkle(round(8+6*std::sin(a)),round(7+4*std::cos(a)),k?sky:gold,k==t%3);
            }
        }
        if(yawn && span(1010,2610)){
            pad(34,12-round(3*(ramp(1010,1450)-ramp(2100,2560))),rim);
            if(span(1420,2250))stamp(14,5-t%3,sky,"###/..#/.#./#../###");
        }
        if(coffee()){
            double reach=ramp(870,1770)-ramp(1990,2700);
            int u=12-round(8*ramp(870,1770)),v=8+round(10*(1-ramp(340,820)+ramp(3480,4080)));
            if(v<17){
                box(u-2,v+7,14,1,mid);
                box(u,v,9,6,honey);box(u+1,v+6,7,1,honey);
                box(u+1,v+1,7,1,bg);box(u+1,v+2,1,3,white);
                stamp(u+9,v+1,honey,"##./..#/..#/##.");
                stamp(u+3,v+3,bg,"#.#/.#.");
                if(span(760,3710))for(int k:{0,1}){
                    int f=(int(ms)/170+k*3)%6;
                    stamp(u+2+4*k,v-3-f%3,f<4?rim:mid,f%2?"#./.#/#.":".#/#./.#");
                }
            }
            if(span(655,3110))pad(22-round(8*reach),11,eye);
            if(span(2300,3290))heart(14,3-t%2);
        }
        if(wave() && span(680,2860)){
            double s=std::sin(ramp(710,2510)*4*3.141592653589793);
            double raised=ramp(680,980)-ramp(2370,2820);
            int u=19+round(s*2),v=11-round(raised*6);
            box(u+2,v+3,4,13-v,dim);
            pad(u,v,rim,true);
            if(span(920,2380)){
                heart(6,6-round(3*ramp(920,2200)));
                sparkle(12,8+t%2,honey,true);
            }
        }
    }
};
