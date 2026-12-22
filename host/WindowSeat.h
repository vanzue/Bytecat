#pragma once
#include "Personality.h"
#include "Companion.h"
#include "Backdrop.h"
#include "Layer.h"
#include <cstring>

namespace pet {
// The desktop, Settings and PNG exports share the same cat and artwork.
struct Scene {
    Companion::Pose face{Companion::Alert,Companion::Sunset,0,false,false};
    backdrop::Kind background=backdrop::Lamplight;
    Interaction::Gesture gesture{};
    Reactions::Frame reaction{};
    Moves::Frame move{};
    int touch=-1,ending=6; // elapsed milliseconds, or -1 when at rest
    bool hat=false,anniversary=false,mini=false,ambient=false,softEdges=false;
};
inline Scene stillLife(backdrop::Kind background){
    SYSTEMTIME t{};GetLocalTime(&t);
    Scene s;s.background=background;s.face.sky=Companion::light(t.wHour);return s;
}
struct Seat : backdrop::Canvas {
    void scenery(const Scene& s){
        // All painting runs on the UI thread. Cache one 56 KiB base layer,
        // not four scenes times four light phases, and never cache the cat.
        static backdrop::Canvas base;
        static auto last=backdrop::Count;
        static auto light=Companion::Day;
        static bool soft=false;
        if(last!=s.background || light!=s.face.sky || soft!=s.softEdges){
            base.paint(s.background,s.face.sky);last=s.background;light=s.face.sky;soft=s.softEdges;
            // A soft superellipse keeps the center clear, without the straight
            // sides of a box blur. Bake only the scenery, never the cat or props.
            if(soft){
                auto fall=[](int i,int extent){
                    float d=std::abs(2.f*i/(extent-1)-1);
                    return d*d*d*d*d;
                };
                for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                    float t=std::clamp((1-fall(x,W)-fall(y,H))*1.08f,0.f,1.f);
                    Layer::fade(base.pixels[y][x],unsigned(256*t*t*(3-2*t)+.5f));
                }
            }
        }
        std::memcpy(pixels,base.pixels,sizeof(pixels));
    }
    void gift(int x,int y,unsigned id){
        constexpr const char* shapes[]={"......#...#/..######.##/.##########/..######.##/......#...#","..##..##../.########./..######../...####.../.########./.###..###./....##..../.....#....","..#####../.#######./#########/#########/#########/#########/.#######./..#####..","....#..../...###.../#########/.#######./..#####../.#######./.##...##."};
        constexpr unsigned colors[]={0xffc087,0x84dd9a,rose,0xffe080};
        mark(x,y,shapes[id],colors[id]);
        if(id==0)box(x+3,y+2,1,1,ink);
        if(id==2)mark(x,y,"........./..###..../.....###./..##...../.#...###.",0xb54c75);
    }
    void glyph(char ch,int x,int y,int scale,unsigned color){
        for(auto& g:pixel::alphabet)if(g.key==ch){
            for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(g.rows[j]&(16>>i))box(x+i*scale,y+j*scale,scale,scale,color);
            return;
        }
    }
    static unsigned darker(unsigned c){return ((c&0xfefefe)>>1)+((c&0xf8f8f8)>>3);}
    void paint(const Cat& c,const Scene& scene){
        using R=Reactions;using C=Companion;
        if(scene.mini)ZeroMemory(pixels,sizeof(pixels));else scenery(scene);
        const bool pale=!scene.mini && scene.background==backdrop::Sunroom;
        unsigned glint=pale?0x875138:cream;
        const auto frame=scene.reaction;auto k=frame.kind;
        int ms=int(frame.ms),beat=ms/150;
        const auto& g=scene.gesture;
        const bool moving=scene.move.cue!=Moves::None;
        const Signature motion(c,scene.move);
        bool play=scene.touch>=0 && scene.touch<int(Moves::touchMs);
        bool hello=k==R::Wave;
        int local=play?scene.touch:hello?ms:-1;
        bool greet=local>=0 && local<(hello?2600:int(Moves::greeting));
        bool finishing=play && local>=int(Moves::greeting);
        bool playful=greet && c.nature==Nature::Playful && (local<340 || (local>=660 && local<1010));
        // A shy cat still hesitates, but starts recognizing its person after shared moments.
        bool familiar=c.reunited && (c.coffee || c.duet);
        bool shy=greet && c.nature==Nature::Shy && local<(familiar?225:450);
        bool cuddle=greet && c.nature==Nature::Affectionate;
        bool curious=greet && c.nature==Nature::Curious;
        bool toy=k==R::Letter;
        bool swat=toy && ms>=2175 && ms<2775;
        int side=c.paw?1:-1;
        int tx=78,ty=0;
        if(toy){
            auto ramp=[&](int a,int b){return std::clamp((ms-a)*1.0/(b-a),0.,1.);};
            tx+=side*int(std::round(-32*ramp(675,1125)+64*ramp(1500,2175)+15*ramp(2475,3000)));
            ty=int(-17+25*ramp(0,300)+5*(ramp(300,450)-ramp(450,675))+18*ramp(1950,2325)-51*ramp(2475,3000));
        }
        int dx=std::clamp(g.dx,-1,1),dy=g.dy;
        int paw=g.paw;
        if(k==R::Fast)paw=beat%2?1:-1;
        bool writing=paw!=0 && !moving && !greet && !toy && (k==R::None || k==R::Fast);
        bool flying=false;
        if((k==R::None || k==R::Fast) && !play && !moving){
            // The eyes follow the leading glyph; text is drawn at device resolution.
            for(int i=0;i<7;i++)if(g.letters[i]){dx=i<2?1:i>4?-1:0;dy=-1;flying=true;break;}
        }
        if(toy && ms>=(c.nature==Nature::Shy?525:225) && ms<3075){dx=tx<62?-1:tx>94?1:0;dy=-1;}
        if(curious)dx=local<420?-1:1;
        int x=48+(curious?dx*5:0),y=28+(shy?4:0)-(playful || (swat && c.nature==Nature::Playful)?6:0);
        if(k==R::Sing)y+=beat%4<2?1:-1;
        if(moving){x+=2*motion.x;y+=2*motion.y;dx=motion.look;dy=motion.up;}
        bool rest=!play && !moving && !flying && !writing && k==R::None && !dx && !dy;
        bool asleep=rest && scene.face.mood==C::Asleep;
        if(asleep)y+=3;
        // Quiet, seed-offset gestures use the existing one-second clock. Never
        // interrupt typing, an alert, sleep or a real interaction.
        bool calm=scene.ambient && rest && (scene.face.mood==C::Alert || scene.face.mood==C::Curious);
        unsigned tick=scene.face.beat+c.seed;
        unsigned interval=17+(c.seed>>8)%15,phase=tick%interval;
        bool habit=calm && phase<2;
        if(calm && phase==5){
            if(c.nature==Nature::Curious)dx=side;
            if(c.nature==Nature::Affectionate && familiar)cuddle=true;
            if(c.nature==Nature::Playful)y-=3;
        }
        if(asleep && (tick%4)<2)y--;
        if(calm && c.nature==Nature::Playful && phase==6)y--;
        const unsigned fur=c.fur,shade=fur==coat::looks[c.look].fur?coat::looks[c.look].shade:darker(fur);
        auto b=[&](int u,int v,int w,int h,unsigned color){box(x+u*2,y+v*2,w*2,h*2,color);};
        auto stamp=[&](int u,int v,const char* s,unsigned color){mark(x+u*2,y+v*2,s,color,2);};
        b(5,15,20,11,ink);b(6,15,18,10,fur);b(7,23,16,2,shade);
        if(c.bib() || c.look==coat::Calico)b(11,16,8,9,white);
        else if(c.striped())b(11,16,8,7,c.look==coat::SilverTabby?0xecebe5:0xead3ae);
        if(c.striped())for(int i:{6,20}){b(i,18,4,2,shade);b(i,22,4,1,shade);}
        if(c.look==coat::Calico){b(6,17,4,7,0x403839);b(19,18,5,5,0xdc8d42);}
        int lift=finishing && scene.ending%3==0 && scene.ending<6?(scene.ending==0?10:5):0;
        if(habit && c.habit==0)lift=phase?4:8;
        bool blanket=c.nature==Nature::Shy && scene.move.cue==Moves::Quiet;
        if(moving)lift=motion.tail;
        if(!blanket){
            b(24,22,6,4,ink);b(28,19,4,6,ink);b(29,17-lift,3,5+lift,ink);
            b(24,23,6,2,shade);b(29,19,2,5,shade);b(30,18-lift,1,3+lift,fur);
            if(c.striped() || c.tail==3){b(25,23,2,2,fur);b(29,21,2,2,fur);for(int j=19;j>18-lift;j-=3)b(30,j,1,1,shade);}
            b(30,18-lift,1,2,c.tail==1?white:c.tail==2?0x302931:c.striped() || c.tail==3?shade:fur);
        }
        int bodyX=x,bodyY=y;
        if(moving){x+=2*motion.headX;y+=2*motion.headY;}
        else{x+=dx*(c.nature==Nature::Curious?3:1);y+=dy;}
        if(finishing && (scene.ending==2 || scene.ending==5)){x+=side*(scene.ending==2?6:3);y+=3;}
        if(habit && c.habit==2){x+=side*(phase?2:4);y+=2;}
        if(k==R::Stretch)y-=4;
        if(k==R::Yawn)y+=3;
        for(int i=0;i<6;i++){
            if(moving?i<motion.fold:(!i && (scene.face.twitch || curious)))continue;
            b(4,i,2+i,1,ink);b(24-i,i,2+i,1,ink);
            unsigned ear=c.look==coat::Point?0x58403a:c.striped()?shade:fur;
            if(i){b(5,i,i,1,c.look==coat::Calico?0xdc8d42:ear);b(25-i,i,i,1,c.look==coat::Calico?0x403839:ear);}
            if(i>1){b(6,i,i-1,1,rose);b(25-i,i,i-1,1,rose);}
        }
        constexpr int edges[]={9,4,3,3,2,2,2,2,2,3,3,4,6,9};
        for(int j=4;j<18;j++){
            int l=edges[j-4];b(l,j,30-l*2,1,ink);
            if(j<17)b(l+1,j,28-l*2,1,j==16?shade:fur);
        }
        b(9,4,12,1,ink);
        if(c.striped()){
            stamp(9,5,"##........##/.##..##..##./..###..###../..##....##..",shade);
            for(int u:{3,23}){b(u,9,4,1,shade);b(u,11,4,1,shade);}
            b(9,12,12,3,c.look==coat::SilverTabby?0xecebe5:0xead3ae);
        }
        if(c.look==coat::Calico){
            b(5,5,8,4,0xdc8d42);b(4,7,7,5,0xdc8d42);b(16,5,9,5,0x403839);b(20,8,6,4,0x403839);
        }
        if(c.look==coat::Point){
            constexpr int inset[]={3,1,0,0,0,2,4,6};
            for(int j=0;j<8;j++)b(5+inset[j],8+j,20-2*inset[j],1,0x58403a);
        }
        if(c.bib() || c.look==coat::Calico){b(14,9,2,3,white);b(13,11,4,2,white);for(int i=0;i<5;i++)b(12-i,12+i,6+2*i,1,white);}
        bool happy=k==R::Stretch || k==R::Sing || (rest && scene.face.mood==C::Proud);
        bool eyesClosed=asleep || shy || (habit && c.habit==1 && phase==0) ||
            (calm && c.nature==Nature::Shy && phase==5) || k==R::Yawn || scene.face.blink || (rest && scene.face.mood==C::Drowsy);
        if(moving){eyesClosed=motion.eyes==Signature::Closed;happy=motion.eyes==Signature::Smile;}
        for(int u:{7,18}){
            int v=curious?(u==7?10:8):9;
            if(cuddle || (rest && scene.face.mood==C::Welcome))stamp(u,v-1,".#.#./#####/#####/.###./..#..",0xf54870);
            else if(eyesClosed || (motion.eyes==Signature::Wink && (u==7)==bool(c.paw)) || (finishing && (scene.ending==1 || (scene.ending==4 && u==7))))b(u,v+2,5,1,ink);
            else if(happy)stamp(u,v,".###./#...#",ink);
            else if(k==R::Stars)stamp(u,v-1,beat%2?"#####/#...#/#.#.#/#.###/#....":"#####/#...#/#.#.#/###.#/....#",ink);
            else{
                unsigned iris=u==7?c.left:c.right;v+=dy;
                b(u,v,5,4,ink);b(u+1+dx,v+1,3,3,iris);b(u+2+dx,v+1,1,2,ink);b(u+1+dx,v,1,1,white);
                if(rest && scene.face.mood==C::Focus)b(u,v,5,1,ink);
            }
        }
        b(14,12,2,1,c.nose);b(12,13,2,1,ink);b(16,13,2,1,ink);
        if(motion.surprise || k==R::Yawn || (k==R::Sing && beat%2) || (rest && scene.face.mood==C::Curious))b(14,13,2,2,ink);
        b(5,13,3,1,rose);b(22,13,3,1,rose);
        if(motion.blush)for(int u:{5,8,20,23}){b(u+1,12,1,2,0xff6880);b(u,14,1,1,0xff6880);}
        if(c.spot)b(c.spot==1?8:c.spot==2?20:15,c.spot==3?10:13,2,2,c.look==coat::Black?cream:ink);
        for(int u:{0,26}){b(u,11,4,1,ink);b(u,14,4,1,ink);}
        x=bodyX;y=bodyY;
        if(moving){
            if(c.nature==Nature::Playful && motion.y<0){
                // Show tucked hind feet while the front paws are in the air.
                for(int u:{6,18}){b(u,24,6,4,ink);b(u+1,25,4,2,shade);}
            }
            motion.props(*this,c,scene.move);
        }
        if(writing){b(-2,23,34,5,ink);b(-1,24,32,3,0x7b799e);for(int i=0;i<31;i+=3)b(i,24,2,1,cream);b(11,26,8,1,cream);}
        for(int hand:{-1,1}){
            bool up=(greet && !shy && (c.nature!=Nature::Playful || playful) && (side==hand || (hello && cuddle))) || k==R::Stretch || (swat && side==hand);
            int u=hand<0?6:17,v=writing?(paw==hand?21:19):22;
            if(up){u=hand<0?2:21;v=k==R::Stretch?10:15;}
            if(swat && up){u=hand<0?-4:27;v=7;b(u+1,v+4,5,11,ink);b(u+2,v+4,3,10,fur);}
            if(moving){
                auto p=hand<0?motion.left:motion.right;
                u=hand<0?8-p.out:15+p.out;v=p.top;up=p.pad;
            }
            unsigned pad=c.socks&(hand<0?1:2)?white:c.look==coat::Point?0x58403a:fur;
            stamp(u,v,".#####./#######/#######/#######/.#####.",ink);b(u+1,v+1,5,3,pad);
            if(up){b(u+2,v+2,3,2,rose);b(u+2,v+1,1,1,rose);b(u+4,v+1,1,1,rose);}
            else{b(u+2,v+3,1,1,ink);b(u+4,v+3,1,1,ink);}
        }
        if(blanket)motion.blanket(*this,c,shade,scene.move.tick);
        if(scene.hat && !toy && k!=R::Sing && !moving)gift(x+26,y-1,c.gift);
        else if(c.given)gift(36,74,c.gift);
        if(play && local<750 && c.given)star(38,68-local/90,cream);
        if(cuddle || (hello && local>2200) || (familiar && c.nature==Nature::Shy && greet && local>=675))heart(102,19);
        if(c.duet && k==R::None && !scene.mini){
            // Keep this memento clear of the lamp, vase and shoreline.
            if(scene.background==backdrop::CityLights){box(124,64,6,3,ink);mark(124,62,".####./#....#/#....#",0xffaf88);}
            else mark(35,58,"..####/..#..#/..#..#/.##.##/###.##/##....",glint);
        }
        if(asleep)mark(108,22,"####/...#/..#./.#../####",glint);
        if(scene.anniversary){star(46,22,cream);heart(112,12);box(109,73,12,7,cream);box(109,73,12,2,rose);box(114,69,2,4,white);star(114,66,0xffdc83);}
        if(toy){
            box(tx-8,ty,16,17,ink);box(tx-7,ty+1,14,15,0xca6844);box(tx-7,ty+1,14,13,0xffd275);
            glyph("CAT"[frame.block%3],tx-2,ty+4,1,ink);if(swat)star(side>0?117:36,40,cream);
        }
        if(k==R::Coffee){cup(64,70,beat);if(c.coffee==2)cup(83,70,beat);heart(48,42);}
        if(k==R::Sing){for(int j=0;j<3;j++)mark(36+39*j,25-(beat+5*j)%16,"..####/..#..#/..#..#/.##.##/###.##/##....",j==1?rose:cream,2);}
        if(k==R::Stars){star(42+beat%5,19,cream);star(109-beat%5,23,cream);}
        if(k==R::Fast || (rest && scene.face.mood==C::Hot))mark(109,24+beat%3,".#./.#./###/###/.#.",0x8adaff,2);
        if(k==R::Yawn)mark(107,22-beat%5,"####/...#/..#./.#../####",glint,2);
        if(R::overflow(k))for(int j=0;j<9;j++)box(37+((beat*3+11*j)%81),66-((beat*4+j*5)%36),3,3,k==R::RamSpill?0x88dfff:0xec91ff);
        if(k>=R::Plug && k<=R::Cooling){
            // A compact status badge above the ears leaves the cat's face intact.
            box(58,3,40,21,ink);box(60,5,36,17,0x343061);
            int bounce=beat%3;
            if(k==R::Offline || k==R::Online){
                mark(65,7,"...#######.../.##.......##./#...........#/....#####..../...#.....#.../......#......",cream,2);
                if(k==R::Offline)for(int i=0;i<16;i++)box(69+i,6+i,3,2,rose);
                else star(90,8+bounce,0x73f8bc);
            }else if(k==R::Moving){
                for(int i=0;i<3;i++)box(62+(beat*3+11*i)%27,10+(beat+i)%3,6,6,i==1?rose:cream);
            }else if(k==R::FullDisk){
                box(64,8,27,11,cream);box(65,9,21,9,rose);box(87,9,3,9,ink);
            }else if(k==R::Cooling){
                mark(70,6,beat%2?"...##.../...##.../......../###..###/###..###/......../...##.../...##...":"##....##/###..###/.##..##./......../......../.##..##./###..###/##....##",0x88dfff,2);
            }else{
                box(65,8,23,11,cream);box(88,11,3,5,cream);box(67,10,19,7,ink);
                box(68,11,k==R::LowBattery?2:k==R::Unplug?9:4+beat%14,5,k==R::LowBattery?rose:0x73f8bc);
                if(k==R::Plug)star(90,6+bounce,cream);
            }
        }
    }
    BITMAPINFO info()const{
        BITMAPINFO i{};auto& b=i.bmiHeader;b.biSize=sizeof(b);b.biWidth=W;b.biHeight=-H;b.biPlanes=1;b.biBitCount=32;return i;
    }
    void blit(HDC dc,int x,int y,int width,int height)const{
        auto i=info();SetStretchBltMode(dc,COLORONCOLOR);
        StretchDIBits(dc,x,y,width,height,0,0,W,H,pixels,&i,DIB_RGB_COLORS,SRCCOPY);
    }
    void scale(unsigned* out,int width,int height,bool mini)const{
        const int sx=mini?34:0,w=mini?88:W,h=mini?86:H;
        for(int y=0;y<height;y++){
            const auto* row=pixels[y*h/height];
            for(int x=0;x<width;x++)*out++=row[sx+x*w/width];
        }
    }
};
}
