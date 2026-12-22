#pragma once
#include "Layer.h"
#include <array>
#include <vector>
#include <string_view>
#include <cmath>

// Rasterize each size once, then composite grayscale coverage into the same
// premultiplied surface for both renderers. ClearType is unsuitable over alpha.
namespace monitor {
inline unsigned over(unsigned dst,unsigned rgb,unsigned coverage){
    const unsigned inv=64-coverage;
    auto blend=[&](unsigned d,unsigned s){return ((d&255)*inv+(s&255)*coverage+32)>>6;};
    return (blend(dst>>24,255)<<24)|(blend(dst>>16,rgb>>16)<<16)|
           (blend(dst>>8,rgb>>8)<<8)|blend(dst,rgb);
}
struct Font {
    struct Glyph {
        int x=0,y=0,width=0,height=0,advance=0;
        size_t offset=0;
    };
    std::array<Glyph,128> glyphs{};
    std::vector<BYTE> coverage;
    int cap=0;
    bool load(HDC dc,int height,int weight){
        auto font=CreateFontW(-height,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_TT_ONLY_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
            weight==FW_SEMIBOLD?L"Segoe UI Semibold":L"Segoe UI");
        if(!font)return false;
        auto old=SelectObject(dc,font);
        MAT2 matrix{};matrix.eM11.value=matrix.eM22.value=1;
        coverage.clear();glyphs={};
        bool ok=true;
        for(unsigned char ch:std::string_view(" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZis./-%<*")){
            GLYPHMETRICS gm{};
            UINT code=ch=='*'?0xb0:ch;
            auto get=[&](DWORD size,void* bits){return GetGlyphOutlineW(dc,code,GGO_GRAY8_BITMAP,&gm,size,bits,&matrix);};
            DWORD n=get(0,nullptr);
            if(n==GDI_ERROR){ok=false;break;}
            auto& g=glyphs[ch];
            // A space advances the pen but has no coverage bitmap on some fonts.
            if(!n || ch==' '){g.advance=gm.gmCellIncX;continue;}
            g={gm.gmptGlyphOrigin.x,gm.gmptGlyphOrigin.y,int(gm.gmBlackBoxX),int(gm.gmBlackBoxY),gm.gmCellIncX,coverage.size()};
            size_t stride=(g.width+3)&~3;
            coverage.resize(g.offset+std::max<size_t>(n,stride*g.height),0);
            if(get(n,coverage.data()+g.offset)==GDI_ERROR){ok=false;break;}
        }
        cap=glyphs['H'].y;
        SelectObject(dc,old);DeleteObject(font);
        return ok && cap>0;
    }
    int width(const char* text,int tracking=0)const{
        int total=0;
        for(auto p=text;*p;p++)total+=glyphs[unsigned(*p)].advance+(p==text?0:tracking);
        return total;
    }
    void draw(Layer& dst,const char* text,int x,int baseline,unsigned color,int tracking=0)const{
        for(auto p=text;*p;p++){
            const auto& g=glyphs[unsigned(*p)];
            int stride=(g.width+3)&~3;
            for(int j=0;j<g.height;j++){
                int y=baseline-g.y+j;if(y<0 || y>=dst.size.cy)continue;
                for(int i=0;i<g.width;i++){
                    int col=x+g.x+i;if(col<0 || col>=dst.size.cx)continue;
                    auto alpha=coverage[g.offset+j*stride+i];
                    if(alpha){auto& pixel=dst.bytes[y*dst.size.cx+col];pixel=over(pixel,color,alpha);}
                }
            }
            x+=g.advance+tracking;
        }
    }
};
struct Type {
    Font label,detail,value;
    float scale=0;
    int px(float dip)const{return int(std::round(scale*dip));}
    bool prepare(HDC dc,float zoom){
        if(scale==zoom)return true;
        scale=zoom;
        if(label.load(dc,std::max(9,px(12)),FW_SEMIBOLD) &&
           detail.load(dc,std::max(8,px(10.5f)),FW_NORMAL) &&
           value.load(dc,std::max(10,px(15)),FW_SEMIBOLD))return true;
        scale=0;return false;
    }
};

}
