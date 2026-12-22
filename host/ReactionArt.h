#pragma once
#include "Reactions.h"
#include "CatCoat.h"
#include <cmath>

// Pixel choreography shared by live reactions and tray previews.
// The title bar always reserves exactly 46 x 17 cells, even during entrances.
struct ReactionArt {
    Reactions::Kind kind;
    unsigned ms,block=0;
    bool span(unsigned a,unsigned b)const{return ms>=a && ms<b;}
    double ramp(int a,int b)const{return std::clamp((double(ms)-a)/(b-a),0.,1.);}
    static int round(double n){return int(std::floor(n+.5));}
    bool spin()const{return kind==Reactions::Stars && span(620,1710);}
    bool coffee()const{return kind==Reactions::Coffee && span(280,4100);}
    bool wave()const{return kind==Reactions::Wave && ms<3270;}
    bool spill()const{return Reactions::overflow(kind);}
    bool song()const{return kind==Reactions::Sing && ms<4800;}
    bool hardware()const{return kind>=Reactions::Plug && kind<=Reactions::Cooling;}
    bool coversSky()const{return kind==Reactions::Letter || hardware() || spin() || coffee() || wave() ||
        (spill() && span(525,2700)) || (song() && ms>=300);}

    void paint(const pixel::Palette& palette,auto& plot,coat::Kind look=coat::Theme)const{
        const auto bg=palette.background,white=palette.text,rim=palette.secondary,
                   mid=palette.border,dim=palette.divider;
        const auto eye=palette.accent[0],honey=palette.accent[1],
                   sky=palette.accent[2],rose=palette.accent[3];
        const unsigned gold=palette.highlight(0xffcd77),pink=palette.highlight(0xff9693);
        const unsigned iris=coat::eyes(look,palette.highlight(eye));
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
        // Crouch under a toy that slides over the ears. Eyes lag the first drop.
        int toyX=0,toyY=0;
        if(kind==Reactions::Letter){
            double crouch=ramp(0,300)-ramp(2775,3375);
            x-=round(4*crouch);y+=round(3*crouch);
            toyX=25-round(15*ramp(675,1125))+round(27*ramp(1500,2175));
            toyY=-7+round(7*ramp(0,300)+ramp(300,450)-ramp(450,600)-9*ramp(2550,2925));
            if(span(225,3000)){
                dx=toyX<21?-2:toyX>29?2:0;dy=-2;mouth=Open;
                ear=dx<0?1:dx>0?2:0;
            }
            if(span(3000,3375)){eyes=Happy;blush=true;}
        }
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
        // Hardware scenes share the cat silhouette, with distinct motion and props.
        const bool prop=hardware() && ms>=225 && ms+300<Reactions::scenes[kind].duration;
        const int bounce=beat==1?1:beat==3?-1:0;
        if(prop){
            dx=-2;dy=1;
            switch(kind){
            case Reactions::Plug:
                mouth=Line;
                if(ms>=1050){eyes=Happy;blush=true;ear=beat%2;y=1+bounce;}
                break;
            case Reactions::Unplug:
                eyes=ms<750?Shut:Round;mouth=Open;ear=3;y=2;break;
            case Reactions::LowBattery:
                y=1+round(2*ramp(300,1200));eyes=ms<1600?Sleepy:Shut;ear=3;mouth=Line;break;
            case Reactions::Offline:
                mouth=Open;ear=3;dx=(ms/525)%2?-2:0;eyes=span(1125,1425)?Shut:Round;break;
            case Reactions::Online:{
                double hop=std::fmod((ms-225)/825.,1.);
                y=2-round(3*4*hop*(1-hop));eyes=Happy;mouth=Open;blush=true;break;
            }
            case Reactions::Moving:
                y=1+bounce;x=17-beat;eyes=Focused;mouth=Line;ear=beat%2;break;
            case Reactions::FullDisk:
                x=18;y=1+bounce;eyes=ms<1350?Round:Focused;mouth=Line;ear=3;break;
            case Reactions::Cooling:
                eyes=beat==3?Shut:Sleepy;mouth=Open;ear=3;dy=0;y=1+beat%2;break;
            default:break;
            }
        }
        const unsigned outline=coat::outline(look,rim);
        auto pen=[&](int a,int b,unsigned c){dot(x+a,y+b,c);};
        auto mark=[&](int a,int b,unsigned c,const char* s){stamp(x+a,y+b,c,s);};
        constexpr int edge[]={4,4,4,4,4,3,3,3,3,3,3,4,5,7,9};
        for(int b=0;b<15;b++)box(x+edge[b],y+b,27-2*edge[b],1,bg);
        for(int side:{0,1}){
            auto p=[&](int a,int b,unsigned c){pen(side?26-a:a,b,c);};
            bool fold=(ear & (1<<side))!=0;
            for(int b=fold?2:0;b<5;b++){p(4,b,outline);p(5+b,b,outline);}
            if(fold){p(5,2,outline);p(6,2,outline);p(3,3,outline);}
            p(5,3,mid);
            for(int b=5;b<15;b++)p(edge[b],b,outline);
            p(6,13,outline);p(8,14,outline);
            for(int a=0;a<3;a++){p(a,8,mid);p(a,11-(a==2),mid);}
        }
        mark(9,4,outline,"#########");mark(9,14,outline,"#########");
        coat::paint(look,pen);
        for(int a:{6,16}){
            if(eyes==Happy)mark(a,7,iris,".###./#...#");
            else if(eyes==Shut)mark(a,9,coat::eyes(look,eye),"#####");
            else if(eyes==Sleepy)mark(a,8,coat::eyes(look,eye),"#####/.###.");
            else if(eyes==Spiral)mark(a,6,honey,t%3?"#####/#...#/#.#.#/#.###/##...":"...##/###.#/#.#.#/#...#/#####");
            else if(eyes==Heart)heart(x+a,y+5);
            else if(eyes==Focused)mark(a,6,iris,a==6?"##.../..##./...##/.###.":"...##/.##../##.../.###.");
            else{
                int ex=a+1+dx,ey=7+dy;
                mark(ex,ey,iris,"###/###/###");pen(ex+(dx>0?2:0),ey,white);
            }
        }
        if(blush){mark(5,10,pink,"##");mark(20,10,pink,"##");}
        if(mouth==Line)mark(12,11,coat::mouth(look,eye),"###");
        if(mouth==Spout)mark(9,10,bits,".####./#....#/#....#/.####.");
        if(mouth==Chirp){
            mark(11,10,pink,".###./#...#/#...#/.###.");
            mark(12,12,white,"###");
        }
        if(mouth==Smile)mark(10,11,coat::mouth(look,eye),"#..#..#/.##.##.");
        if(mouth==Open)mark(12,10,coat::mouth(look,honey),"###/#.#/###");
        if(mouth==Yawning){mark(11,10,pink,".###./#...#/#...#/.###.");mark(12,12,rose,"###");}

        auto pad=[&](int u,int v,unsigned c,bool beans=false){
            box(u+1,v+1,5,4,bg);
            box(u,v+2,7,3,bg);
            stamp(u,v,c,"..###../.#...#./#.....#/#.....#/#.....#/.#####.");
            if(beans)stamp(u+1,v+2,pink,"#.#.#/.###.");
            else stamp(u+2,v+3,c,"#.#");
        };
        if(kind==Reactions::Letter){
            // Decorative C/A/T tiles only. No key codes or input text enter the renderer.
            constexpr const char* letters[]={"###/#../#../#../###",".#./#.#/###/#.#/#.#","###/.#./.#./.#./.#."};
            if(toyY>-7){
                box(toyX,toyY,7,7,gold);
                box(toyX,toyY,7,1,white);
                stamp(toyX+2,toyY+1,bg,letters[block%3]);
            }
            if(span(2175,2925))pad(37,16-round(9*(ramp(2175,2475)-ramp(2625,2925))),rim,true);
            if(span(2475,2850))sparkle(35,5,gold,true);
        }
        if(prop){
            switch(kind){
            case Reactions::Plug:
            case Reactions::Unplug:{
                bool on=kind==Reactions::Plug;
                int d=round(6*(on?1-ramp(300,1050):ramp(350,1000)));
                // Cable held in the cat's mouth and a two-pin plug.
                box(16+d,11,15-d,1,mid);box(29,12,4,1,white);
                box(13+d,9,5,5,rim);box(10+d,10,3,1,white);box(10+d,12,3,1,white);
                box(4,8,6,7,mid);box(6,9,3,5,bg);
                if(on && !d){
                    stamp(10,0,gold,"...##/..##./.##../#####/..##./.##../.#...");
                    sparkle(3,3,white,beat%2==0);
                }else if(!on && d==6)stamp(12,3,sky,"###/...#/..#./.#../..../.#..");
                break;
            }
            case Reactions::LowBattery:
                box(3,5,13,1,rim);box(3,12,13,1,rim);box(3,6,1,6,rim);box(15,6,1,6,rim);
                box(16,7,2,4,rim);
                if(beat<2)box(5,7,2,4,pink);
                pad(20,11,rim);pad(36,11,rim);
                break;
            case Reactions::Offline:{
                int d=round(3*ramp(225,825));
                box(0,10,9-d,1,mid);box(12+d,10,10-d,1,mid);
                box(5-d,8,5,5,rim);box(11+d,8,5,5,rim);
                box(8-d,9,2,3,mid);box(11+d,9,2,3,mid);
                if(d==3)stamp(8,1,pink,"#...#/.#.#./..#../.#.#./#...#");
                pad(17,10,rim);break;
            }
            case Reactions::Online:
                stamp(2,4,rim,"..#######../.#.......#./#.........#/...#####.../..#.....#../....###..../...#...#.../.....#.....");
                box(7,12,2,2,iris);
                sparkle(15,3+bounce,gold,true);pad(18,9+y,rim,true);pad(39,9+y,rim,true);
                break;
            case Reactions::Moving:{
                int u=3+int((ms-225)/75)%8;
                for(int n=0;n<3;n++){
                    int a=u+4*n,b=9+bounce-(n==1?4:0);
                    box(a,b,4,4,n==1?gold:sky);box(a+1,b+1,2,2,mid);dot(a,b,white);
                }
                pad(u-2,10+bounce,rim);pad(u+9,10+bounce,rim);
                box(0,7,3+beat,1,dim);box(1,12,2,1,mid);break;
            }
            case Reactions::FullDisk:{
                int v=7+bounce;
                box(4,v-4,5,5,honey);box(10,v-2,5,3,sky);box(16,v-5,4,6,white);
                box(3,v,18,8,mid);box(10,v,3,5,honey);
                stamp(0,v-2,rim,"##...................##/..#.................#../...#################...");
                pad(0,v+2,rim);pad(17,v+2,rim);
                if(beat<2)stamp(18,0,gold,"##/##/##/../##");
                break;
            }
            case Reactions::Cooling:{
                int u=8+2*bounce;
                box(u,8,2,7,mid);
                for(int a=-5;a<=5;a++)for(int b=-5;b<=5;b++){
                    int r=a*a+b*b;
                    if(r>=21 && r<=29)dot(u+a,6+b,rim);
                    else if(r<=16 && (beat%2?std::abs(a)==std::abs(b):a==0 || b==0))
                        dot(u+a,6+b,sky);
                }
                box(u,6,2,2,iris);pad(u-2,11,rim);
                for(int n=0;n<3;n++)box(14+(beat+n)%4,5+n*3,3,1,n==1?white:mid);
                stamp(41,2+beat,sky,".#./.#./###/###/.#.");
                break;
            }
            default:break;
            }
        }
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
