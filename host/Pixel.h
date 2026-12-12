#include <algorithm>
#pragma once
#include <shellapi.h>
namespace pixel {
constexpr unsigned ink=0x090e11, paper=0xe1ebe9, mint=0x76efb2, muted=0x94aba8, line=0x344540;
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
constexpr unsigned color(char ch){
    return ch=='#'?ink:ch=='o'?0x9bb9b0:ch=='p'?mint:paper;
}
}
#include "Runner.h"
namespace pixel {
inline HICON icon(int frame=-1){
    if(frame<0){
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
        static_cast<unsigned*>(bits)[y*32+x]=c=='.'?0:(0xff000000u|color(c));
    }
    if(frame>=0){
        auto px=static_cast<unsigned*>(bits);
        std::fill_n(px,1024,0u);
        runner(frame,[&](int x,int y,int w,int h,unsigned c){
            for(int i=x*4/3;i<(x+w)*4/3;i++) for(int j=4+y*3/2;j<4+(y+h)*3/2;j++){
                if(i>=0 && i<32 && j>=0 && j<32) px[j*32+i]=0xff000000u|c;
            }
        });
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
constexpr Glyph alphabet[]={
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
{'v',{4,4,4,4,21,14,4}}
};
}





