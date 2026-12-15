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
    bool present(HWND w){
        POINT origin{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return UpdateLayeredWindow(w,nullptr,nullptr,&size,dc,&origin,0,&blend,ULW_ALPHA)!=FALSE;
    }
};
