#pragma once
#include "MonitorText.h"
#include "Interaction.h"

// Keep the trail separate from the pixel art. Render one line of grayscale
// coverage at the device DPI; no colored glyphs, keycaps or cached text.
class FlyingText {
    Layer mask;
    HFONT font=nullptr;
    int em=0;
    bool prepare(int size,int width,int height){
        if(!mask.bytes || mask.size.cx!=width || mask.size.cy!=height){
            if(!mask.init({0,0,width,height}))return false;
        }
        if(!font || em!=size){
            if(font)DeleteObject(font);
            font=CreateFontW(-size,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,
                CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");
            em=size;
        }
        return font!=nullptr;
    }
public:
    void release(){mask.reset();if(font)DeleteObject(font);font=nullptr;em=0;}
    ~FlyingText(){release();}
    void draw(Layer& dst,const Interaction::Gesture& g,int cx,int cy,int pitch,int size){
        if(std::none_of(g.letters.begin(),g.letters.end(),[](auto c){return c!=0;}))return;
        const int width=7*pitch,height=size*2;
        if(!prepare(size,width,height))return;
        mask.clear(0,100);
        auto old=SelectObject(mask.dc,font);
        SetBkMode(mask.dc,TRANSPARENT);SetTextColor(mask.dc,RGB(255,255,255));
        for(int slot=0;slot<7;slot++){
            char32_t ch=g.letters[slot];if(!ch)continue;
            wchar_t text[2]={wchar_t(ch),0};
            if(ch>0xffff){
                ch-=0x10000;text[0]=wchar_t(0xd800+(ch>>10));text[1]=wchar_t(0xdc00+(ch&1023));
            }
            RECT r{(6-slot)*pitch,0,(7-slot)*pitch,height};
            DrawTextW(mask.dc,text,text[1]?2:1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
        }
        SelectObject(mask.dc,old);GdiFlush();
        constexpr unsigned opacity[]={48,64,64,60,51,36,20};
        for(int j=1;j<height-1;j++){
            int y=cy+j-height/2;if(y<0 || y>=dst.size.cy)continue;
            for(int i=1;i<width-1;i++){
                int x=cx+i-width/2;if(x<0 || x>=dst.size.cx)continue;
                auto p=mask.bytes+j*width+i;
                unsigned a=opacity[6-i/pitch];
                unsigned edge=std::max({p[-1]&255,p[1]&255,p[-width]&255,p[width]&255});
                auto& target=dst.bytes[y*dst.size.cx+x];
                if(edge)target=monitor::over(target,0x111922,(edge*a)/360);
                if(*p&255)target=monitor::over(target,0xd4e1e9,((*p&255)*a)/255);
            }
        }
        ZeroMemory(mask.bytes,size_t(width)*height*sizeof(unsigned));
    }
};
