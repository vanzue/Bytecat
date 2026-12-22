#pragma once
// One reusable top-down BGRA surface per widget, shared by Direct2D and USER32.
struct Layer {
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ original{};
    unsigned* bytes{};
    SIZE size{};
    Layer()=default;
    Layer(const Layer&)=delete;
    ~Layer(){reset();}
    void reset(){
        if(original) SelectObject(dc,original);
        if(bitmap) DeleteObject(bitmap);
        if(dc) DeleteDC(dc);
        dc=nullptr; bitmap=nullptr; original=nullptr; bytes=nullptr;
    }
    bool init(RECT rc){
        reset();
        size={rc.right,rc.bottom};
        BITMAPINFO info{};
        auto& b=info.bmiHeader;
        b.biSize=sizeof(b); b.biWidth=size.cx; b.biHeight=-size.cy;
        b.biPlanes=1; b.biBitCount=32;
        dc=CreateCompatibleDC(nullptr);
        if(!dc) return false;
        void* data=nullptr;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
        if(!bitmap) return false;
        bytes=static_cast<unsigned*>(data);
        original=SelectObject(dc,bitmap);
        return original!=nullptr;
    }
    // The DIB already has the format UpdateLayeredWindow expects. Clear it
    // with premultiplied alpha and draw opaque, pixel-aligned spans in place.
    void clear(unsigned rgb,int opacity){
        GdiFlush();
        auto channel=[&](unsigned v){return ((v&255)*opacity+50)/100;};
        unsigned color=(channel(255)<<24)|(channel(rgb>>16)<<16)|(channel(rgb>>8)<<8)|channel(rgb);
        std::fill_n(bytes,size_t(size.cx)*size.cy,color);
    }
    void fill(int left,int top,int right,int bottom,unsigned rgb){
        left=std::max(0,left);right=std::min(int(size.cx),right);
        top=std::max(0,top);bottom=std::min(int(size.cy),bottom);
        if(left>=right || top>=bottom)return;
        for(int y=top;y<bottom;y++)
            std::fill_n(bytes+size_t(y)*size.cx+left,right-left,0xff000000u|rgb);
    }
    // Smoothstep in each axis. Scale every channel, including alpha: our
    // layered window expects premultiplied BGRA, not a blend toward black.
    static unsigned falloff(int distance,int span){
        if(distance>=span)return 256;
        float u=float(distance)/span;
        return unsigned(256*u*u*(3-2*u)+.5f);
    }
    static void fade(unsigned& p,unsigned a){
        unsigned rb=(((p&0x00ff00ff)*a+0x00800080)>>8)&0x00ff00ff;
        unsigned ag=((((p>>8)&0x00ff00ff)*a+0x00800080)>>8)&0x00ff00ff;
        p=rb|(ag<<8);
    }
    void feather(int horizontal,int vertical){
        const int w=size.cx,h=size.cy;
        int rx=std::clamp(horizontal,0,w/2),ry=std::clamp(vertical,0,h/2);
        for(int x=0;x<rx;x++){
            unsigned a=falloff(x,rx);
            for(int j=0;j<h;j++){auto row=bytes+j*w;fade(row[x],a);fade(row[w-1-x],a);}
        }
        for(int y=0;y<ry;y++){
            unsigned a=falloff(y,ry);
            auto top=bytes+y*w,bottom=bytes+(h-1-y)*w;
            for(int i=0;i<w;i++){fade(top[i],a);fade(bottom[i],a);}
        }
    }
    bool present(HWND w,int opacity=100){
        POINT origin{};
        // SourceConstantAlpha scales existing premultiplied pixels without
        // touching the transparent area of the cat or the postcard renderer.
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(MulDiv(opacity,255,100)),AC_SRC_ALPHA};
        return UpdateLayeredWindow(w,nullptr,nullptr,&size,dc,&origin,0,&blend,ULW_ALPHA)!=FALSE;
    }
};
