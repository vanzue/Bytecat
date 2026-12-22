#pragma once
#include "WindowSeat.h"
#include "Layer.h"
#include <commdlg.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib,"comdlg32.lib")
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"ole32.lib")

namespace pet {
inline constexpr UINT highFive=WM_APP+9,viewChanged=WM_APP+10;
inline COLORREF rgb(unsigned c){return RGB(c>>16,(c>>8)&255,c&255);}
inline void label(HDC dc,RECT r,const wchar_t* s,unsigned color,UINT flags=DT_CENTER){
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,rgb(color));
    DrawTextW(dc,s,-1,&r,flags|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
}
inline void fill(HDC dc,RECT r,unsigned color){
    SetDCBrushColor(dc,rgb(color));FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}
inline bool encodePNG(const wchar_t* file,Layer& image){
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;ComPtr<IWICBitmapFrameEncode> frame;
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    UINT w=image.size.cx,h=image.size.cy;
    // GDI text and StretchDIBits do not preserve alpha. Postcards are opaque.
    for(size_t i=0;i<size_t(w)*h;i++)image.bytes[i]|=0xff000000;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(file,GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
        SUCCEEDED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
        SUCCEEDED(frame->SetSize(w,h)) && SUCCEEDED(frame->SetPixelFormat(&format)) && format==GUID_WICPixelFormat32bppBGRA &&
        SUCCEEDED(frame->WritePixels(h,4*w,4*w*h,reinterpret_cast<BYTE*>(image.bytes))) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
inline bool postcard(const std::wstring& file,const Cat& c,backdrop::Kind background){
    Layer image;if(!image.init({0,0,936,696}))return false;
    Seat scene;scene.paint(c,stillLife(background));scene.blit(image.dc,0,0,936,552);
    fill(image.dc,{0,552,936,696},Seat::cream);
    HFONT font=CreateFontW(-46,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
    auto old=SelectObject(image.dc,font);
    label(image.dc,{42,552,685,696},c.name.c_str(),Seat::ink,DT_LEFT);
    HFONT brand=CreateFontW(-32,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Consolas");
    SelectObject(image.dc,brand);label(image.dc,{685,552,894,696},L"BYTECAT",Seat::ink,DT_RIGHT);
    SelectObject(image.dc,old);DeleteObject(font);DeleteObject(brand);GdiFlush();
    auto hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    bool ok=encodePNG(file.c_str(),image);
    if(SUCCEEDED(hr))CoUninitialize();return ok;
}
inline bool saveCard(HWND owner,const Cat& c,backdrop::Kind background){
    wchar_t path[MAX_PATH]=L"Bytecat.png";
    OPENFILENAMEW of{sizeof(of)};of.hwndOwner=owner;of.lpstrFile=path;of.nMaxFile=MAX_PATH;
    of.lpstrTitle=L"Save Postcard";
    of.lpstrFilter=L"PNG Image (*.png)\0*.png\0\0";of.lpstrDefExt=L"png";
    of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_OVERWRITEPROMPT;
    if(!GetSaveFileNameW(&of))return false;
    if(postcard(path,c,background))return true;
    MessageBoxW(owner,L"Could not save the postcard. Try another folder.",L"Bytecat",MB_ICONWARNING);return false;
}
}
