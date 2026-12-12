#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <dwmapi.h>
#include <d2d1.h>
#include <cstdio>
#include "Pixel.h"
#include "Tray.h"
#include "Layer.h"

#include <wrl/client.h>
#include <cwchar>
#include "Sampler.h"
#include "Companion.h"

using Microsoft::WRL::ComPtr;
using namespace D2D1;

static Tray tray;
struct Card {
    Layer layer;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1RenderTarget> target;
    ComPtr<ID2D1SolidColorBrush> ink;
    Sampler data;
    Companion cat;
    float zoom=1;
    unsigned interval=0, frame=0, refresh=0;
    D2D1_RENDER_TARGET_TYPE backend=D2D1_RENDER_TARGET_TYPE_SOFTWARE;
    bool init() {
        return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
    }
    void reset() { ink.Reset(); target.Reset(); layer.reset(); }

    bool prepare(HWND window) {
        if(target) return true;
        RECT rc{};
        GetClientRect(window,&rc);
        zoom=rc.right/320.f;
        if(!layer.init(rc)) return false;
        auto props=RenderTargetProperties(backend,
            PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96.f,96.f);
        ComPtr<ID2D1DCRenderTarget> surface;
        if(FAILED(factory->CreateDCRenderTarget(&props,surface.GetAddressOf())) ||
           FAILED(surface->BindDC(layer.dc,&rc))) return false;
        target=surface;
        if(FAILED(target->CreateSolidColorBrush(ColorF(pixel::paper),ink.GetAddressOf()))){
            reset(); return false;
        }
        return true;
    }
    void print(HWND window,HDC dc){
        render(window);
        if(target) BitBlt(dc,0,0,layer.size.cx,layer.size.cy,layer.dc,0,0,SRCCOPY);
    }
    void box(float x,float y,float width,float height,unsigned rgb){
        ink->SetColor(ColorF(rgb));
        float left=std::round(x*zoom),top=std::round(y*zoom);
        float right=std::max(left+1,std::round((x+width)*zoom));
        float bottom=std::max(top+1,std::round((y+height)*zoom));
        target->FillRectangle(RectF(left,top,right,bottom),ink.Get());
    }
    void pixels(const char* s,float x,float y,float size,unsigned rgb){
        // Keep strokes uniform when the nearest whole pixel fits inside the label.
        float unit=size*zoom, snapped=std::round(unit);
        if(snapped>=1 && snapped<=unit && unit-snapped<=.4f){
            float delta=size-snapped/zoom;
            x+=delta*(6.f*float(strlen(s))-1)*.5f;
            y+=delta*3.5f;
            size=snapped/zoom;
            x=std::round(x*zoom)/zoom;
            y=std::round(y*zoom)/zoom;
        }
        for(;*s;s++,x+=6*size){
            for(const auto& glyph:pixel::alphabet) if(glyph.key==*s){
                for(int row=0;row<7;row++) for(int col=0;col<5;col++){
                    if(glyph.rows[row] & (16>>col)) box(x+col*size,y+row*size,size,size,rgb);
                }
                break;
            }
        }
    }
    struct Clock {
        unsigned phase=0,period=0;
        ULONGLONG last=0;
        double fraction=0;
        void advance(ULONGLONG now,unsigned ms){
            // Accumulate the old rate until the instant of a change. A stopped fan
            // holds its orientation rather than snapping back to its first frame.
            if(period && now>=last && now-last<=5000){
                fraction+=double(now-last)/period;
                auto whole=std::floor(fraction+1.e-9);
                phase+=unsigned(whole);
                fraction-=whole;
            }
            last=now;
            period=ms;
        }
    };
    Clock clocks[4];
    unsigned iconPeriod(int j,bool demo) const {
        return Sprites::cadence(tray.sprites.styleFor(j),data.count?data.history[j].back():-1,demo);
    }
    void advance(ULONGLONG now){
        for(int j=0;j<tray.rows;j++)clocks[j].advance(now,iconPeriod(j,now<tray.demoEnd));
    }
    void render(HWND window, ULONGLONG now=GetTickCount64()){
        if(!prepare(window)) return;
        target->BeginDraw();
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        target->Clear(ColorF(pixel::ink,tray.opacity/100.f));
        // Corner marks and a command prompt replace the solid title strip.
        const float bottom=float(tray.designHeight());
        for(float x:{0.f,308.f}) for(float y:{0.f,bottom-1}){
            box(x,y,12,1,0x729689);
            box(x==0?0.f:319.f,y==0?0.f:bottom-12,1,12,0x729689);
        }
        for(int i=0;i<5;i++)box(20.f+2*i,14.f+2*i,2,2,pixel::mint);
        for(int i=0;i<4;i++)box(20.f+2*i,30.f-2*i,2,2,pixel::mint);
        pixels("BYTECAT",40,15,2,pixel::muted);
        box(127,27,10,2,pixel::mint);
        const float step=std::max(1.f,std::round(zoom*1.65f))/zoom;
        bool interactPreview=cat.activity.preview!=0;
        auto face=cat.pose(now);
        if(interactPreview){face.mood=Companion::Alert;face.blink=face.twitch=false;}
        Companion::paint(face,cat.demo || interactPreview?0:tray.companion,[&](int x,int y,unsigned c){
            box(302+(x-46)*step,22+(y-8.5f)*step,step,step,c);
        },cat.demo?Interaction::Gesture{}:cat.activity.pose(now));
        box(20,40,280,1,pixel::line);
        box(20,bottom-40,280,1,pixel::line);
        advance(now);
        for(int j=0;j<tray.rows;j++){
            float center=68.f+56*j;
            unsigned accent=j==0?pixel::mint:j==1?0x99cebf:j==2?0x8bcde4:0x91a8c0;
            const auto& h=data.history[j];
            float value=data.count?h.back():-1;
            pixels(j==0?"CPU":j==1?"RAM":j==2?"GPU":"VRAM",57,center-7,2,accent);
            bool demo=now<tray.demoEnd;
            unsigned phase=clocks[j].phase;
            float iconValue=value;
            if(demo){
                int style=tray.sprites.styleFor(j);
                if(style==Sprites::Matrix)iconValue=100.f*(36-std::abs(int(phase%72)-36))/36.f;
                if(style==Sprites::Cat)iconValue=100;
                if(style==Sprites::Fan)iconValue=100;
                if(style==Sprites::Tank && value<25)iconValue=50;
            }
            const float unit=std::clamp(std::round(zoom*1.5f),1.f,std::floor(zoom*2.f))/zoom;
            tray.sprites.paint(j,iconValue,phase,accent,[&](int xx,int yy,int w,int hh,unsigned c){
                box(32+(xx-8)*unit,center+(yy-8)*unit,w*unit,hh*unit,c);
            });
            char buf[32]="--";
            if(j==3 && value>0 && value<1)strcpy_s(buf,"<1");
            else if(value>=0)sprintf_s(buf,"%.0f",value);
            pixels(buf,285.f-18.f*float(strlen(buf)),center-11,3,pixel::paper);
            if(value>=0)pixels("%",290,center-4,2,accent);
            float base=center+15;
            if(j==3){
                // Thirty columns, each representing the peak of two seconds.
                for(int col=0;col<30;col++){
                    int a=col*2;
                    float v=-1;
                    if(a>=60-data.count)v=h[a];
                    if(a+1>=60-data.count)v=std::max(v,h[a+1]);
                    float left=106.f+4*col;
                    for(int k=0;k<8;k++){
                        float fraction=std::clamp(v/12.5f-k,0.f,1.f);
                        if(fraction>0){
                            float height=std::max(1.f,std::round(fraction*3));
                            box(left,base-4*k+3-height,2,height,accent);
                        }
                        else if(k%2==0)box(left,base-4*k,2,1,0x283844);
                    }
                }
                continue;
            }
            for(int col=0;col<12;col++) for(int row=0;row<4;row++)
                box(104.f+10*col,base-row*10,2,2,0x344641);
            int prev=-1;
            for(int a=60-data.count;a<60;a++){
                if(h[a]<0){prev=-1;continue;}
                int level=int(h[a]*.16f+.5f);
                float top=base-2*level, left=104.f+a*2;
                box(left,top,2,base+2-top,j==0?0x15372c:j==1?0x1d3333:0x153342);
                if(prev<0) prev=level;
                box(left,base-2*std::max(level,prev),2,2.f*(1+abs(level-prev)),accent);
                prev=level;
            }
        }
        for(int j=0;j<2;j++){
            float x=24.f+152*j;
            unsigned accent=j?0x99cebf:pixel::mint;
            char buf[32];
            float rate=j?data.up:data.down;
            const char* units="KB/S";
            if(!data.connected) strcpy_s(buf,"--");
            else if(rate>=1.e9f){sprintf_s(buf,"%.1f",rate/1.e9f); units="GB/S";}
            else if(rate>=1.e6f){sprintf_s(buf,"%.1f",rate/1.e6f); units="MB/S";}
            else sprintf_s(buf,"%.0f",rate/1000);
            pixels(j?"^":"v",x,bottom-28,2,accent);
            pixels(buf,x+20,bottom-28,2,pixel::paper);
            pixels(units,x+82,bottom-26,1.66667f,pixel::muted);
        }
        if(FAILED(target->EndDraw())) {reset();return;}
        GdiFlush();
        if(!layer.present(window)) reset();
    }
};


static Card card;
static void syncInteraction(HWND w,bool visible){
    auto& a=card.cat.activity;
    bool live=visible && tray.companion<2 && !card.cat.demo && !a.preview;
    a.enable(w,live && tray.follow,live && tray.typing);
}
static void positionCard(HWND w){
    syncInteraction(w,IsWindowVisible(w)!=FALSE);
    auto r=tray.current();
    auto width=r.right-r.left,height=r.bottom-r.top;
    if(width!=card.layer.size.cx || height!=card.layer.size.cy)card.reset();
    SetWindowPos(w,tray.pinned?HWND_TOPMOST:HWND_NOTOPMOST,r.left,r.top,width,height,SWP_NOACTIVATE);
    InvalidateRect(w,nullptr,FALSE);
}
static void pace(HWND w){
    unsigned ms=GetTickCount64()<tray.demoEnd?75:pixel::period(card.data.history[0].back());
    unsigned fast=0;
    if(IsWindowVisible(w))for(int j=0;j<tray.rows;j++){
        auto p=card.iconPeriod(j,GetTickCount64()<tray.demoEnd);
        if(ms && p>=ms)continue;
        if(p && (!fast || p<fast))fast=p;
    }
    if(card.refresh!=fast){
        KillTimer(w,4);
        card.refresh=fast && SetTimer(w,4,fast,nullptr)?fast:0;
    }
    if(ms==card.interval) return;
    KillTimer(w,3);
    card.frame=0;
    card.interval=ms && SetTimer(w,3,ms,nullptr)?ms:0;
    tray.animate(card.interval?0:-1);
    InvalidateRect(w,nullptr,FALSE);
}
static LRESULT CALLBACK events(HWND w,UINT msg,WPARAM a,LPARAM b){
    if(tray.restart && msg==tray.restart){
        if(!tray.attach(w) && !tray.shortcut) tray.show(w);
        return 0;
    }
    switch(msg){
    case WM_SHOWWINDOW:
        if(!a)card.cat.activity.preview=0;
        syncInteraction(w,a!=0);
        break;
    case WM_INPUT:{
        auto& activity=card.cat.activity;
        if(tray.typing && activity.keyboard && !activity.preview && !card.cat.demo && IsWindowVisible(w)
            && activity.tap(GetTickCount64()))activity.update(w,GetTickCount64());
        break;
    }
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
        if(msg==WM_DISPLAYCHANGE || a==SPI_SETWORKAREA) PostMessageW(w,Placement::recheck,0,0);
        break;
    case Placement::recheck:
        positionCard(w);
        return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_NCHITTEST:
        if(tray.transparent())return HTTRANSPARENT;
        break;
    case Tray::reveal: tray.show(w); return 0;
    case Tray::callback:
        switch(LOWORD(b)){
        case NIN_SELECT: case NIN_KEYSELECT: tray.toggle(w); break;
        case WM_LBUTTONUP: if(!tray.modern) tray.toggle(w); break;
        case WM_CONTEXTMENU: tray.menu(w); break;
        case WM_RBUTTONUP: if(!tray.modern) tray.menu(w); break;
        }
        return 0;
    case WM_HOTKEY:
        if(a==Tray::key) tray.toggle(w);
        if(a==2 && tray.passKey){tray.pass=!tray.pass;tray.commit(w);}
        return 0;
    case WM_CREATE:{
        DWORD corner=1;
        DwmSetWindowAttribute(w,33,&corner,sizeof(corner));
        if(!card.data.stamp)card.data.sample();
        card.cat.sample(w,card.data,tray.companion);
        if(!SetTimer(w,1,1000,nullptr)) return -1;
        tray.start(w);
        return 0;
    }
    case WM_APP+5:
        KillTimer(w,6);
        card.cat.demo=0;
        card.cat.activity.clear();
        card.cat.activity.preview=GetTickCount64();
        syncInteraction(w,true);
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_APP+4:
        card.cat.activity.preview=0;
        KillTimer(w,6);
        card.cat.demo=a && SetTimer(w,6,80,nullptr)?GetTickCount64():0;
        syncInteraction(w,IsWindowVisible(w)!=FALSE);
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_APP+3: pace(w); InvalidateRect(w,nullptr,FALSE); return 0;

    case WM_TIMER:
        if(a==Interaction::timer){
            auto now=GetTickCount64();
            auto& input=card.cat.activity;
            if(input.preview && now-input.preview>=Interaction::demoMs){
                input.preview=0;
                syncInteraction(w,IsWindowVisible(w)!=FALSE);
                InvalidateRect(w,nullptr,FALSE);
            }
            input.update(w,now);
            return 0;
        }
        if(a==6 || a==7 || a==8){
            if(a!=6){
                KillTimer(w,a);
                if(a==7)card.cat.blinkAt=0;
                if(a==8)card.cat.twitchAt=0;
            }
            else if(!IsWindowVisible(w) || GetTickCount64()-card.cat.demo>=Companion::previewMs){
                card.cat.demo=0;
                syncInteraction(w,IsWindowVisible(w)!=FALSE);
                KillTimer(w,6);
            }
            if(IsWindowVisible(w))InvalidateRect(w,nullptr,FALSE);
            return 0;
        }

        if(a==4){if(IsWindowVisible(w))InvalidateRect(w,nullptr,FALSE);return 0;}
        if(a==3){
            if(!card.interval) return 0;
            if(tray.demoEnd && GetTickCount64()>=tray.demoEnd){tray.demoEnd=0; pace(w); return 0;}
            card.frame=(card.frame+1)%8;
            if(card.frame%2==0) tray.animate(card.frame);
            if(!card.refresh && IsWindowVisible(w)) InvalidateRect(w,nullptr,FALSE);
            return 0;
        }
        if(a==2){if(!tray.added) tray.attach(w);return 0;}
        card.data.sample();
        if(tray.updateRows(card.data.gpuValue>=0,card.data.vramValue>=0))positionCard(w);
        card.cat.sample(w,card.data,tray.companion);
        pace(w);
        if(IsWindowVisible(w)) InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_DPICHANGED:
        PostMessageW(w,Placement::recheck,0,0);
        return 0;
    case WM_PRINTCLIENT:
        card.print(w,reinterpret_cast<HDC>(a)); return 0;
    case WM_PAINT:{
        PAINTSTRUCT ps{};
        BeginPaint(w,&ps);
        card.render(w);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_CONTEXTMENU: tray.menu(w); return 0;
    case WM_KEYDOWN:
        if(a==VK_ESCAPE) tray.hide(w);
        return 0;
    case WM_DESTROY:
        card.cat.activity.preview=0;
        syncInteraction(w,false);

        KillTimer(w,4); card.refresh=0; KillTimer(w,3); tray.stop(w); KillTimer(w,1); card.reset(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,msg,a,b);
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
    if(wcscmp(args,L"--auto")==0) card.backend=D2D1_RENDER_TARGET_TYPE_DEFAULT;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(HWND existing=FindWindowW(L"DesktopWidgets.Performance",L"Bytecat")){
        PostMessageW(existing,Tray::reveal,0,0);
        return 0;
    }
    tray.sprites.load();
    tray.load(tray.sprites.config);
    tray.sprites.refresh();
    if(!card.init()) return 1;
    WNDCLASSW wc{};
    wc.lpfnWndProc=events;
    wc.hInstance=instance;
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=L"DesktopWidgets.Performance";
    if(!RegisterClassW(&wc)) return 2;
    card.data.sample();
    tray.updateRows(card.data.gpu.primed(),card.data.vramValue>=0,true);
    RECT r=tray.current();
    DWORD style=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
    if(tray.pinned)style|=WS_EX_TOPMOST;
    HWND window=CreateWindowExW(style,wc.lpszClassName,
        L"Bytecat",WS_POPUP,r.left,r.top,r.right-r.left,r.bottom-r.top,
        nullptr,nullptr,instance,nullptr);
    if(!window) return 3;
    card.render(window);
    if(!card.target){DestroyWindow(window);return 4;}
    ShowWindow(window,SW_SHOWNOACTIVATE);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return 0;
}
























