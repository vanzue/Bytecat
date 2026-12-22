#include <algorithm>
#pragma once
#include <shellapi.h>
namespace pixel {
constexpr unsigned ink=0x090e11, paper=0xe1ebe9, mint=0x76efb2, muted=0x94aba8, line=0x344540;
struct Palette {
    unsigned background, text, secondary, border, divider, grid, empty, partial;
    unsigned accent[4], fill[3];
    // Optional spot color for small details, independent of the metric colors.
    unsigned spot=0;
    constexpr unsigned highlight(unsigned fallback)const{return spot?spot:fallback;}
};
constexpr Palette terminal{
    ink,0xf3fbf9,0xc1d6d1,0x89b3a4,0x506e66,0x39514a,0x30434c,0x70919f,
    {mint,0xade2d3,0x93dcf6,0xc5acff},{0x15372c,0x1d3838,0x153342}
};
constexpr Palette midnight{
    0x0c1024,0xf7f7ff,0xd0d7fa,0x929cd4,0x505889,0x384269,0x30365d,0x8289bd,
    {0x95caff,0x90e6ef,0xbfaaff,0xe5baff},{0x1d375d,0x193b52,0x352956}
};
constexpr Palette ember{
    0x20140f,0xfff3df,0xefd5b9,0xd5a880,0x855b42,0x604334,0x54392e,0xb68168,
    {0xffb36e,0xffdc93,0xff9c83,0xeeb3aa},{0x59331c,0x4b3820,0x552a22}
};
constexpr Palette graphite{
    0x101010,0xf8f8f8,0xdadada,0x929292,0x525252,0x383838,0x393939,0x888888,
    {0xe9e9e9,0xbdbdbd,0xdadada,0xb4b4b4},{0x353535,0x292929,0x303030},0xff6426
};
// The order is persisted in sprites.ini. Append new themes to retain existing choices.
struct Theme { const wchar_t* name; const Palette& palette; };
constexpr Theme themes[]={{L"Terminal",terminal},{L"Midnight",midnight},{L"Ember",ember},{L"Graphite",graphite}};
constexpr const char* cat[]={
"................",
".oo..........oo.",
".o#o........o#o.",
".o##oooooooo##o.",
".o############o.",
".o############o.",
".o############o.",
".o##pp####pp##o.",
".o##pp####pp##o.",
".o############o.",
"..o##########o..",
"...oo######oo...",
".....oooooo.....",
"................",
"................",
"................"};
constexpr unsigned color(char ch,const Palette& colors=terminal){
    return ch=='#'?colors.background:ch=='o'?colors.secondary:ch=='p'?colors.highlight(colors.accent[0]):colors.text;
}
}
#include "Runner.h"
namespace pixel {
inline HICON icon(int frame=-1,const Palette& colors=terminal){
    if(frame<0 && !colors.spot){
        auto h=static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR));
        if(h)return h;
    }
    BITMAPINFO info{};
    auto& b=info.bmiHeader;
    b.biSize=sizeof(b); b.biWidth=32; b.biHeight=-32; b.biPlanes=1; b.biBitCount=32;
    void* bits=nullptr;
    HBITMAP image=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!image) return nullptr;
    for(int y=0;y<32;y++) for(int x=0;x<32;x++){
        char c=cat[y/2][x/2];
        static_cast<unsigned*>(bits)[y*32+x]=c=='.'?0:(0xff000000u|color(c,colors));
    }
    if(frame>=0){
        auto px=static_cast<unsigned*>(bits);
        std::fill_n(px,1024,0u);
        runner(frame,[&](int x,int y,int w,int h,unsigned c){
            for(int i=x*4/3;i<(x+w)*4/3;i++) for(int j=4+y*3/2;j<4+(y+h)*3/2;j++){
                if(i>=0 && i<32 && j>=0 && j<32) px[j*32+i]=0xff000000u|c;
            }
        },colors);
    }
    WORD maskBits[64]{};
    HBITMAP mask=CreateBitmap(32,32,1,1,maskBits);
    ICONINFO ii{TRUE,0,0,mask,image};
    HICON result=mask?CreateIconIndirect(&ii):nullptr;
    DeleteObject(image); if(mask) DeleteObject(mask);
    return result;
}
// Five-bit rows, from top to bottom. Each letter occupies a 6x7 cell.
struct Glyph { char key; unsigned char rows[7]; };
// Narrow secondary numerals keep the temperature smaller than the GPU label.
constexpr unsigned char detailFont[][5]={
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
    {7,5,7,0,0},{7,4,4,4,7},{0,0,0,0,2},{7,4,5,5,7}, // degree, C, point, G
    {7,2,2,2,2},{5,1,2,4,5} // T, percent
};
constexpr Glyph alphabet[]={
{'F',{31,16,16,30,16,16,16}}, {'H',{17,17,17,31,17,17,17}},
{'I',{31,4,4,4,4,4,31}}, {'J',{7,2,2,2,2,18,12}},
{'L',{16,16,16,16,16,16,31}}, {'N',{17,25,25,21,19,19,17}},
{'O',{14,17,17,17,17,17,14}}, {'Q',{14,17,17,17,21,18,13}},
{'X',{17,17,10,4,10,17,17}}, {'Z',{31,1,2,4,8,16,31}},
{'W',{17,17,17,21,21,21,10}}, {'D',{30,17,17,17,17,17,30}},
{'V',{17,17,17,17,17,10,4}}, {'<',{2,4,8,16,8,4,2}},
{'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
{'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
{'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
{'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
{'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}},
{'A',{14,17,17,31,17,17,17}}, {'B',{30,17,17,30,17,17,30}},
{'C',{15,16,16,16,16,16,15}}, {'E',{31,16,16,30,16,16,31}},
{'G',{15,16,16,23,17,17,15}}, {'K',{17,18,20,24,20,18,17}},
{'M',{17,27,21,21,17,17,17}}, {'P',{30,17,17,30,16,16,16}},
{'R',{30,17,17,30,20,18,17}}, {'S',{15,16,16,14,1,1,30}},
{'T',{31,4,4,4,4,4,4}}, {'U',{17,17,17,17,17,17,14}},
{'Y',{17,17,10,4,4,4,4}}, {'%',{25,25,2,4,8,19,19}},
{'/',{1,1,2,4,8,16,16}}, {'-',{0,0,0,31,0,0,0}},
{'.',{0,0,0,0,0,6,6}}, {'^',{4,14,21,4,4,4,4}},
{'v',{4,4,4,4,21,14,4}}, {'*',{14,10,14,0,0,0,0}} // degree mark
};
}





