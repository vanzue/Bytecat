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
    bool present(HWND w){
        POINT origin{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return UpdateLayeredWindow(w,nullptr,nullptr,&size,dc,&origin,0,&blend,ULW_ALPHA)!=FALSE;
    }
};
