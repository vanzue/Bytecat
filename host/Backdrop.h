#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>

namespace backdrop {
// IDs are stored in sprites.ini. Append rather than reorder.
enum Kind { Lamplight, Sunroom, Stillwater, CityLights, Count };
inline constexpr const wchar_t* names[]={L"Lamplight",L"Sunroom",L"Stillwater",L"City lights"};
static_assert(std::size(names)==Count);

// One common pixel grid for the desktop, Settings hero and postcard. Keep the
// middle quiet for the face, the overhead gestures and the keepsake at (36,74).
struct Canvas {
    static constexpr int W=156,H=92;
    static constexpr unsigned ink=0x241d36,cream=0xfff1ce,rose=0xff8397,white=0xffffff;
    unsigned pixels[H][W];
    void box(int x,int y,int w,int h,unsigned color){
        const int l=std::max(0,x),r=std::min(W,x+w);
        if(l>=r)return;
        for(int j=std::max(0,y);j<std::min(H,y+h);j++)std::fill(pixels[j]+l,pixels[j]+r,0xff000000|color);
    }
    void mark(int x,int y,const char* rows,unsigned color,int s=1){
        int u=x;
        for(;*rows;++rows){if(*rows=='/'){u=x;y+=s;continue;}if(*rows=='#')box(u,y,s,s,color);u+=s;}
    }
    void star(int x,int y,unsigned c){mark(x,y,".#./###/.#.",c);}
    void heart(int x,int y){mark(x,y,".##.##./#######/#######/.#####./..###../...#...",rose);}
    void cup(int x,int y,int beat){
        box(x,y,9,9,0xffc786);box(x+9,y+2,3,5,0xffcb9e);box(x+9,y+3,2,3,ink);
        box(x+1,y+1,7,1,0x784863);box(x+3+beat%2,y-4,1,3,0xffe1cc);box(x+4,y-6,1,2,cream);
    }
    static unsigned mix(unsigned a,unsigned b,float t){
        int k=int(std::clamp(t,0.f,1.f)*256+.5f);
        auto channel=[&](int shift){return ((((a>>shift)&255)*(256-k)+((b>>shift)&255)*k+128)>>8)<<shift;};
        return channel(16)|channel(8)|channel(0);
    }
    static float glow(float x,float y){
        float light=std::max(0.f,1-x*x-y*y);
        return light*light;
    }
    void oval(int x,int y,int rx,int ry,unsigned color){
        for(int row=-ry;row<=ry;row++){
            float u=row/(ry+.5f);
            int span=int((rx+.5f)*std::sqrt(1-u*u));
            box(x-span,y+row,2*span+1,1,color);
        }
    }
    // A warm sill, a thin front bevel and a soft contact shadow under the paws.
    void sill(unsigned wood,unsigned edge,unsigned front,unsigned shadow){
        box(0,75,W,11,wood);box(0,75,W,1,edge);
        box(0,86,W,6,front);box(0,85,W,1,mix(wood,edge,.45f));
        box(0,86,W,1,mix(shadow,front,.5f));
        oval(79,81,34,2,mix(wood,shadow,.36f));oval(80,81,27,1,shadow);
    }
    void lamplight(int phase){
        // A linen shade casts two soft pools of light on a walnut wall.
        constexpr unsigned wall[]={0x765043,0x885c49,0x664039,0x4c3030};
        for(int y=0;y<75;y++)for(int x=0;x<W;x++){
            float dx=float(x-131);
            unsigned base=mix(wall[phase],0x341f25,.36f*glow((x-4)/114.f,(y-4)/86.f));
            base=mix(base,0xda8650,.67f*glow(dx/108,(y-47)/83.f));
            base=mix(base,0xffc476,.58f*glow(dx/53,(y-47)/48.f));
            float spread=std::max(0.f,(y-43)*.76f+15.f);
            float beam=std::clamp((spread-std::abs(dx)+4)/8,0.f,1.f);
            if(y>=43)base=mix(base,0xffdb88,beam*(.54f-.012f*(y-43)));
            pixels[y][x]=0xff000000|base;
        }
        sill(0xb67750,0xe8ac70,0x794634,0x67372c);
        for(int y=76;y<85;y++)for(int x=91;x<W;x++)
            pixels[y][x]=0xff000000|mix(0xb67750,0xffcf7b,.84f*glow((x-131)/44.f,(y-76)/11.f));
        // Two well-worn cloth bindings and one ribbon, kept low on the left.
        oval(19,80,16,1,0x84503a);
        auto book=[&](int x,int y,int width,unsigned cloth){
            box(x,y,width,7,cloth);box(x+2,y+1,width-3,5,0xc98f5e);
            box(x+3,y+1,width-4,2,0xefbe82);box(x+3,y+4,width-4,1,0xdda972);
            box(x+width-2,y+1,1,5,0xf5ce91);
        };
        book(5,73,28,0x59342d);book(8,66,24,0x874339);
        box(20,68,3,9,0xad5036);box(21,76,1,1,0xd49a69);
        // Warm light catches only the right rim and handle of the teacup.
        oval(21,65,8,1,0x54322c);
        mark(25,56,".####./######/....##/....##/...###/#####./###...",0xe4a666);
        box(14,55,13,7,0xc78050);box(15,62,11,2,0xc78050);box(17,64,7,1,0xb67349);
        box(18,56,9,6,0xe7ad73);box(20,62,6,2,0xe7ad73);
        box(24,56,2,6,0xfad39b);box(14,54,13,2,0xffdda5);box(15,55,11,1,0x77452e);
        mark(19,44,"..#./.#../.#../..#./...#/...#/..#./.#..",0xab7960);
        // Turned brass base, pull chain and softly pleated shade.
        oval(130,79,15,1,0xb57548);box(129,43,4,31,0x73422a);
        box(130,43,1,30,0xefad59);box(128,47,6,3,0x97522c);
        box(128,69,6,5,0x875131);box(129,69,1,4,0xe7a35c);
        oval(131,76,11,2,0x6c3b26);oval(131,75,10,1,0xba713a);
        box(125,74,7,1,0xfabf70);box(140,44,1,12,0xa96934);box(139,55,3,3,0x835032);
        box(130,22,3,3,0x8e5634);box(130,22,2,1,0xf4bb77);
        for(int i=0;i<20;i++){
            int half=10+i*7/19;
            unsigned fabric=mix(0xf7b65e,0xffebaa,i/19.f);
            box(131-half,25+i,2*half+1,1,fabric);
            for(int fold=-3;fold<=3;fold++){
                int u=131+fold*half/4;
                box(u,25+i,1,1,mix(fabric,0xdc8338,.28f));
                box(u+1,25+i,1,1,mix(fabric,0xfff2bd,.42f));
            }
        }
        box(121,25,21,1,0xffdb91);box(114,44,35,1,0xffefb4);box(114,45,35,1,0xd5873f);
        box(127,46,9,1,0xffefb4);
    }

    void sunroom(int phase){
        // Broad, oblique panes of light instead of an outlined window grid.
        constexpr unsigned plaster[]={0xcfae97,0xcbb89a,0xc79b7e,0x97837c};
        constexpr unsigned light[]={0xffe6c1,0xffefcb,0xffdaaa,0xe8d1b6};
        unsigned shade=plaster[phase],lit=light[phase];
        for(int y=0;y<75;y++)for(int x=0;x<W;x++){
            float u=x+y*.72f;
            float v=y-x*.09f;
            auto soft=[](float d){return std::clamp(d*.35f+.5f,0.f,1.f);};
            float k=soft(u-22)*soft(171-u)*soft(std::abs(u-72)-3)*soft(std::abs(v-11)-2);
            pixels[y][x]=0xff000000|mix(shade,lit,.08f+(.78f-.003f*y)*k+.12f*y/75);
        }
        // Curtain folds follow a single gentle curve into the left corner.
        for(int y=0;y<75;y++){
            int bend=(74-y)*(74-y)/300;
            box(0,y,bend+12,1,mix(shade,lit,.56f));
            box(0,y,4+bend/4,1,mix(shade,lit,.87f));
            box(6+bend/2,y,2+bend/5,1,mix(shade,lit,.28f));
            box(10+bend,y,3,1,lit);
        }
        sill(mix(shade,0xdeae79,.6f),lit,mix(shade,0x9b6846,.64f),0x986a4c);
        for(int y=76;y<=84;y++){
            box(0,y,16+(y-76)*2,1,mix(shade,lit,.88f));
            box(23+(y-76)*2,y,43-(y-76)*2,1,mix(shade,lit,.68f));
        }
        // Stoneware and olive branches. Each leaf is a silhouette with a lit edge.
        oval(137,79,17,1,mix(shade,0x966747,.6f));
        const unsigned stem=0x806e4a,leaf=0x707449,edge=0xa3a36a;
        for(int i=0;i<35;i++)box(129-i*i/80,55-i,1,2,stem);
        for(int i=0;i<24;i++)box(129+i*2/3,54-i,1,2,stem);
        auto sprig=[&](int x,int y,int side,int rise,unsigned color){
            constexpr int depths[]={1,2,3,4,5,5,4,3,2,1};
            for(int i=0;i<10;i++){
                int top=y-(i*rise+4)/9-depths[i]/2;
                box(x+i*side,top,1,depths[i],color);
                if(i>=2 && i<8)box(x+i*side,top,1,1,edge);
            }
        };
        sprig(116,22,-1,6,leaf);sprig(119,28,1,9,0x888951);sprig(123,35,-1,4,leaf);
        sprig(126,41,1,8,leaf);sprig(128,48,-1,3,0x92935c);
        sprig(142,34,1,7,leaf);sprig(137,42,1,3,0x888951);sprig(141,36,-1,9,leaf);
        constexpr int shape[]={5,5,4,4,4,4,5,6,8,9,10,10,11,11,11,11,10,10,9,8,7,6,6};
        for(int i=0;i<int(std::size(shape));i++){
            int r=shape[i];
            box(130-r,56+i,2*r+1,1,0xb77b53);
            box(130-r,56+i,r+r/2,1,0xdc9e6c);
            box(131-r,56+i,std::max(1,r/3),1,0xefbb84);
        }
        box(120,67,20,1,0xf7cd9d);box(120,69,21,1,0xf7cd9d);
        box(125,56,11,1,0x995d43);box(125,57,10,1,0xf2c292);box(124,78,13,1,0x985e45);
    }

    void stillwater(int phase){
        // A single disc, layered shoreline and a narrow path of reflected light.
        struct Palette { unsigned top,horizon,distant,shore,water; };
        constexpr Palette times[]={
            {0x8b8094,0xf3c5a9,0xaf939a,0x766c83,0x9e94a7},
            {0x7596a1,0xf1ddbb,0x90a3a1,0x527481,0x79969d},
            {0x42445e,0xe5a689,0x8d7380,0x53546e,0x6c6b82},
            {0x172238,0x76859d,0x475877,0x283951,0x354962}};
        auto p=times[phase];
        constexpr int cx=123,cy=24;
        for(int y=0;y<74;y++){
            unsigned tone=y<57?mix(p.top,p.horizon,y/58.f):mix(p.water,p.shore,(y-57)/24.f);
            for(int x=0;x<W;x++){
                float k=y<57 ? .36f*glow((x-cx)/34.f,(y-cy)/34.f):0;
                pixels[y][x]=0xff000000|mix(tone,0xffdfa8,k);
            }
        }
        if(phase==2 || phase==3){
            for(int i=0;i<13;i++)box(7+(i*37)%145,5+(i*i*5+i)%28,1,1,mix(p.top,cream,.54f));
            star(35,12,cream);star(97,17,cream);
        }
        oval(cx,cy,9,9,0xffe6b4);oval(cx,cy-1,8,8,0xffefcd);
        auto ridge=[&](const auto& heights,int base,unsigned color){
            for(int x=0;x<W;x++){
                int i=x/13,offset=x%13;
                int y=(heights[i]*(13-offset)+heights[i+1]*offset)/13;
                if(y<base)box(x,y,1,base-y,color);
            }
        };
        constexpr int farBank[]={39,43,46,40,45,50,51,48,42,46,49,43,38};
        constexpr int nearBank[]={44,48,50,54,55,58,59,59,55,57,55,50,46};
        ridge(farBank,57,p.distant);ridge(nearBank,58,p.shore);
        for(int i=0;i<18;i++){
            int x=(i*31+8)%W,y=58+(i*5)%16;
            box(x,y,3+(i*3)%10,1,mix(p.water,p.horizon,.12f));
        }
        for(int i=0;i<9;i++){
            int length=4+(i*7)%13;
            box(cx-length/2+(i*5)%7-3,57+2*i,length,1,mix(p.water,0xffe2a8,.84f-.055f*i));
            if(i%2)box(cx-length/2-5,58+2*i,3,1,mix(p.water,cream,.45f));
        }
        unsigned pine=mix(p.shore,0x182732,.58f);
        for(int x=0;x<51;x++){
            int y=61+x/6+(x/7)%2;
            box(x,y,1,74-y,pine);
        }
        auto tree=[&](int x,int bottom,int height){
            box(x,bottom-height,1,height,pine);
            for(int i=2;i<height-3;i++){
                int r=(2*i+(i%6)*5)/10;
                box(x-r,bottom-height+i,2*r+1,1,pine);
            }
        };
        tree(5,64,35);tree(18,67,25);tree(30,69,15);
        box(0,74,W,2,mix(pine,0x242038,.5f));
        sill(0x93695a,0xd9a77b,0x563f42,0x4c3640);
    }
    template<class Sky> void city(Sky phase){
        constexpr unsigned tones[][8]={
            {0x584c85,0x765893,0x946b99,0xc97f95,0xea9593,0xf9af88,0xffcb9c,0xffdcac},
            {0x405d9c,0x5078b9,0x648ece,0x78a8d2,0x8dc0dc,0xa7d3dc,0xc9dfd5,0xffdfa9},
            {0x262143,0x343061,0x514380,0x765597,0xa6699e,0xdc829f,0xffac95,0xffca95},
            {0x171632,0x242044,0x2b2959,0x383368,0x44447a,0x524c86,0x66578b,0x836391}};
        for(int i=0;i<8;i++)box(0,i*8,W,8,tones[phase][i]);
        box(0,64,W,14,0x393053);
        bool night=phase==Sky::Night || phase==Sky::Sunset;
        if(night){
            for(int i=0;i<48;i++)box((i*47+3)%153,(i*i*3+i*8)%39,1,1,i%3?0xbd9fcd:cream);
            star(25,18,cream);star(50,11,cream);star(91,14,cream);star(130,31,cream);
            mark(114,9,"....###..../..####...../.####....../.###......./####......./####......./####......#/#####....##/.#########./.#########./..#######../....###....",0xffe1a4);
        }else mark(114,10,"...#####.../..#######../.#########./###########/###########/###########/###########/###########/.#########./..#######../...#####...",0xffe09b);
        for(int i=0;i<12;i++){
            int x=(17+i*37)%151,y=32+(i*13)%23;unsigned cloud=night?0x956a99:0xffe6cf;
            box(x,y,14,1,cloud);box(x+4,y-1,8,1,cloud);
        }
        for(int k=0;k<2;k++)for(int i=0;i<15;i++){
            int x=i*12-k*5,y=42+(i*17+k*3)%15+k*10;unsigned col=k?0x393053:night?0x654978:0x817497;
            box(x,y,11+i%2,78-y,col);
            if(i%3==1){box(x+2,y-3,6,4,col);box(x+4,y-9,1,9,col);}
            for(int j=0;j<3;j++)for(int a=0;a<5;a++)if((a*7+i*11+j*3)%5<2)box(x+2+j*3,y+2+a*4,1,2,i%3?0xffbc83:0xcf90ac);
        }
        for(int x:{0,37,136,152}){box(x,0,4,80,0x30233f);box(x+3,0,1,77,0x74405f);}
        box(0,0,W,3,ink);box(0,3,W,1,0x724363);box(0,72,W,6,0x31243f);box(0,73,W,1,0x89536b);
        box(0,78,W,14,0x995671);box(0,78,W,1,0xffb385);box(0,85,W,7,0x4c304b);box(0,85,W,1,0xda816f);
        for(int i=0;i<18;i++)box(i*29%156,79+i%6,6+i%5,1,0xbd6d73);
        box(8,79,23,2,0x643d58);box(12,70,15,9,0xbc695d);box(11,69,17,3,0xffb575);box(13,73,3,5,0xee9066);
        constexpr int leaves[][2]={{18,49},{9,55},{24,56},{6,62},{26,62},{15,59}};
        for(auto& leaf:leaves){
            int x=leaf[0],y=leaf[1];box(19,y+5,1,64-y,0x44776e);box(std::min(19,x+3),y+6,std::abs(x-16)+1,1,0x44776e);
            mark(x,y,"..###../.######/#######/######./.####../..##...",0x397079);
            mark(x,y,"......./...###./..####./.####../.###.../..#....",x>19?0x70b6a0:0x66a292);
        }
        constexpr unsigned books[]={0xe78b68,0x739fb1,0x956191};
        for(int i=0;i<3;i++){int x=123+i%2*4,y=76-i*4;box(x,y,22,4,books[i]);box(x+3,y+1,18,2,0xffce9f);}
        cup(132,59,0);box(50,80,57,3,0x69405a);
    }
    template<class Sky> void paint(Kind kind,Sky phase){
        switch(kind){
        case Sunroom:sunroom(phase);break;
        case Stillwater:stillwater(phase);break;
        case CityLights:city(phase);break;
        default:lamplight(phase);break;
        }
    }
};
}
