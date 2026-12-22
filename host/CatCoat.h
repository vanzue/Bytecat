#pragma once
#include <iterator>

// IDs are saved in sprites.ini. Keep Theme at zero and append new looks.
namespace coat {
enum Kind { Theme, White, Cream, Black, Blue, BrownTabby, SilverTabby,
            Ginger, GingerWhite, TabbyWhite, Tuxedo, Calico, Point, Count };
struct Look {
    const wchar_t* name;
    unsigned fur,shade;
};
constexpr Look looks[]={
    {L"Match Theme",0,0}, {L"Pure White",0xffffff,0xd9e1eb},
    {L"Cream",0xfff0d5,0xe3cbae}, {L"Black",0x37353c,0x19191e},
    {L"Blue Gray",0x848d9a,0x4c515e}, {L"Brown Tabby",0xa5886b,0x49352b},
    {L"Silver Tabby",0xc5c5c2,0x525256}, {L"Ginger Tabby",0xeda45d,0xb76b32},
    {L"Ginger and White",0xeda45d,0xb76b32}, {L"Tabby and White",0xa5886b,0x49352b},
    {L"Black and White",0x37353c,0x19191e}, {L"Calico",0xffffff,0x403839},
    {L"Seal Point",0xfff0d5,0x58403a}
};
static_assert(std::size(looks)==Count);
constexpr unsigned ink=0x231e29;
constexpr unsigned eyes(Kind id,unsigned original){
    return id==Theme?original:id==Black || id==Tuxedo?0xffdc87:id==Point?0x9bddff:ink;
}
constexpr unsigned mouth(Kind id,unsigned original){
    return id==Theme?original:id==Black || id==Point?0xffe1d1:ink;
}
constexpr unsigned outline(Kind id,unsigned original){
    return id==Theme?original:id==Black || id==Tuxedo?0x9996a4:0x5c505a;
}
// Local coordinates inside the common 27 × 15 face, before the expression
// and any props. The caller clips to the title bar during animated entrances.
inline void paint(Kind id,auto pen){
    if(id==Theme)return;
    const unsigned fur=looks[id].fur,shade=looks[id].shade;
    const bool striped=id>=BrownTabby && id<=TabbyWhite;
    const bool bib=id==GingerWhite || id==TabbyWhite || id==Tuxedo;
    for(int row=5;row<=13;row++){
        int edge=row<=10?4:row==11?5:row==12?6:8;
        for(int x=edge;x<=26-edge;x++){
            int d=x<13?13-x:x-13;
            unsigned color=fur;
            if(striped){
                // Broken M between the ears, two cheek bars and a pale muzzle.
                if((row==5 && (d==4 || d==5 || d==0)) ||
                   (row==6 && (d==3 || d==1)) || (row==7 && d==2) ||
                   ((row==8 || row==10) && d>=8))color=shade;
                if(row>=11 && d<=4)color=id==SilverTabby?0xecebe5:0xead3ae;
            }
            if(bib && row>=8 && d<=row-8)color=0xffffff;
            if(id==Calico && row<=10){
                if(x<12-(row-5)/2)color=0xdc8d42;
                if(x>14+(row-5)/2)color=shade;
            }
            if(id==Point && row>=6 && d<=(row==6?5:row<11?8:15-row))color=shade;
            pen(x,row,color);
        }
    }
    for(int side:{0,1}){
        const unsigned ear=id==Calico && !side?0xdc8d42:striped || id==Point || id==Calico?shade:fur;
        for(int row=3;row<=4;row++)for(int u=5;u<5+row;u++)
            pen(side?26-u:u,row,row==3 && u==6?0xe99595:ear);
    }
}
}
