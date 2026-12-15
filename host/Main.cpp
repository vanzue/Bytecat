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
#include "MediaPlayback.h"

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
        return backend==D2D1_RENDER_TARGET_TYPE_SOFTWARE || SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
    }
    void reset() { ink.Reset(); target.Reset(); layer.reset(); }

    bool prepare(HWND window) {
        if(layer.bytes) return true;
        RECT rc{};
        GetClientRect(window,&rc);
        zoom=float(rc.right)/tray.designWidth();
        if(!layer.init(rc)){reset();return false;}
        if(!factory)return true;
        auto props=RenderTargetProperties(backend,
            PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96.f,96.f);
        ComPtr<ID2D1DCRenderTarget> surface;
        if(FAILED(factory->CreateDCRenderTarget(&props,surface.GetAddressOf())) ||
           FAILED(surface->BindDC(layer.dc,&rc))){reset();return false;}
        target=surface;
        if(FAILED(target->CreateSolidColorBrush(ColorF(pixel::paper),ink.GetAddressOf()))){
            reset(); return false;
        }
        return true;
    }
    void print(HWND window,HDC dc){
        render(window);
        if(layer.bytes) BitBlt(dc,0,0,layer.size.cx,layer.size.cy,layer.dc,0,0,SRCCOPY);
    }
    void box(float x,float y,float width,float height,unsigned rgb){
        float left=std::round(x*zoom),top=std::round(y*zoom);
        float right=std::max(left+1,std::round((x+width)*zoom));
        float bottom=std::max(top+1,std::round((y+height)*zoom));
        if(!target){
            layer.fill(int(left),int(top),int(right),int(bottom),rgb);
            return;
        }
        ink->SetColor(ColorF(rgb));
        target->FillRectangle(RectF(left,top,right,bottom),ink.Get());
    }
    const pixel::Palette& palette() const {
        return pixel::themes[tray.theme].palette;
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
        // A one-device-pixel shadow stabilizes the glyphs over bright windows.
        if(tray.opacity<=82)glyphs(s,x+1/zoom,y+1/zoom,size,palette().background);
        glyphs(s,x,y,size,rgb);
    }
    void glyphs(const char* s,float x,float y,float size,unsigned rgb){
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
    Clock clocks[5];
    HPOWERNOTIFY powerEvents[3]{};
    void watchPower(HWND w,bool enable){
        const GUID* ids[]={&GUID_ACDC_POWER_SOURCE,&GUID_BATTERY_PERCENTAGE_REMAINING,&GUID_POWER_SAVING_STATUS};
        for(int i=0;i<3;i++){
            if(!enable && powerEvents[i]){
                UnregisterPowerSettingNotification(powerEvents[i]);powerEvents[i]=nullptr;
            }else if(enable && !powerEvents[i])
                powerEvents[i]=RegisterPowerSettingNotification(w,ids[i],DEVICE_NOTIFY_WINDOW_HANDLE);
        }
        data.details.power(enable);
    }
    int diskLights(unsigned phase)const{
        auto lit=[&](float rate){return rate>0 && (rate<1000000 || phase%4!=3);};
        return int(lit(data.disk.read))+2*int(lit(data.disk.write));
    }
    unsigned iconPeriod(int j,bool demo) const {
        if(j==4 && !demo && tray.sprites.styleFor(j)==Sprites::Drive &&
           std::max(data.disk.read,data.disk.write)>=1000000)return 250;
        return Sprites::cadence(tray.sprites.styleFor(j),data.count?data.history[j].back():-1,demo);
    }
    void advance(ULONGLONG now){
        for(int j=0;j<=Placement::Disk;j++)if(tray.visibleRow(j))clocks[j].advance(now,iconPeriod(j,now<tray.demoEnd));
    }
    static const char* formatRate(float rate,bool connected,char (&buf)[32]){
        constexpr const char* units[]={"KB/S","MB/S","GB/S","TB/S"};
        if(!connected){
            strcpy_s(buf,"--");
            return units[0];
        }
        float value=rate/1000;
        int unit=0;
        while(value>=999.5f && unit<3){value/=1000; ++unit;}
        if(unit && value<99.95f)sprintf_s(buf,"%.1f",value);
        else sprintf_s(buf,"%.0f",value);
        return units[unit];
    }
    // Lay out the entire number on a device-pixel grid. A scaled 5x7 glyph
    // should have identical stroke widths at every column, including 100%.
    static float digitStep(float scale,bool compact){
        return std::max(2.f,std::round(scale*(compact?2.25f:2.45f)))/scale;
    }
    static float faceStep(float scale){
        // Keep room for the widest reaction in the 272 DIP compact header.
        return std::clamp(std::round(scale*2.25f)/scale,2.1f,2.35f);
    }
    static float networkStep(float scale,float lane){
        // Five columns for the arrow and up to 23 each for "99.9" and "MB/S".
        float fit=std::floor((lane-12)*scale/51);
        return std::max(1.f,std::min(fit,std::round(1.85f*scale)))/scale;
    }
    void network(float width,float bottom){
        const auto& colors=palette();
        for(int j=0;j<2;j++){
            char buf[32];
            const auto units=formatRate(j?data.up:data.down,data.connected,buf);
            const float inset=tray.compact?14.f:18.f;
            const float gap=tray.compact?6.f:12.f;
            const float start=j?width/2+gap:inset;
            const float end=j?width-inset:width/2-gap;
            const float size=networkStep(zoom,end-start);
            const float groupWidth=51*size+12;
            const float groupX=j?end-groupWidth:start;
            const float y=std::round((bottom-Placement::footer*.5f-3.5f*size)*zoom)/zoom;
            pixels(j?"^":"v",groupX,y,size,colors.accent[j]);
            pixels(buf,groupX+5*size+7,y,size,colors.text);
            pixels(units,groupX+groupWidth-23*size,y,size,colors.secondary);
        }
    }
    static void capacity(char (&buf)[16],uint64_t bytes){
        double amount=bytes/1073741824.;
        char unit='G';
        if(amount>=1023.5){amount/=1024;unit='T';}
        if(amount>=99.95)sprintf_s(buf,"%.0f%c",amount,unit);
        else sprintf_s(buf,"%.1f%c",amount,unit);
    }
    void label(int j,float center,unsigned accent){
        const char* name=j==0?"CPU":j==1?"RAM":j==2?"GPU":j==3?"VRAM":data.disk.solid?"SSD":"DSK";
        char text[16]{};
        if(j==0 && tray.enabled(Placement::PeakCore) && data.details.peak>=0)sprintf_s(text,"%d%%",data.details.peak);
        if(j==1 && tray.enabled(Placement::RamAmount) && data.totalRam)capacity(text,data.ramBytes(tray.showAvailable));
        if(j==2 && tray.gpuTemperature && data.gpuCelsius>=0)sprintf_s(text,"%d*C",data.gpuCelsius);
        if(j==3 && tray.enabled(Placement::VramAmount) && data.vramValue>=0)
            capacity(text,data.vramBytes(tray.showAvailable));
        if(j==4 && tray.enabled(Placement::DiskTemp) && data.disk.celsius>=0)sprintf_s(text,"%d*C",data.disk.celsius);
        const int length=int(strlen(text));
        if(!length || zoom<.625f){pixels(name,57,center-7,2,accent);return;}
        float cx=j==3?80.f:74.f;
        auto color=palette().secondary;
        if(zoom<1){
            float top=center-(17+7/zoom)*.5f;
            pixels(name,57,top,2,accent);
            pixels(text,cx-(6*length-1)*.5f/zoom,top+17,1/zoom,color);
            return;
        }
        float step=std::max(1.f,std::round(1.8f*zoom))/zoom;
        float top=center-(17+5*step)*.5f;
        pixels(name,57,top,2,accent);
        float left=cx-(4*length-1)*.5f*step;
        for(int i=0;i<length;i++){
            static constexpr char keys[]="0123456789*C.GT%";
            auto index=strchr(keys,text[i]);
            if(!index)continue;
            auto glyph=pixel::detailFont[index-keys];
            for(int y=0;y<5;y++)for(int x=0;x<3;x++)
                if(glyph[y] & (4>>x))box(left+(4*i+x)*step,top+17+y*step,step,step,color);
        }
    }
    void diskRates(float center,unsigned accent){
        const float lane=tray.compact?59.f:118.f;
        const float step=std::max(1.f,std::min(std::round(zoom*1.6f),
            std::floor(lane*zoom/(tray.compact?29.f:53.f))))/zoom;
        for(int i=0;i<2;i++){
            float v=i?data.disk.write:data.disk.read;
            char buf[32];
            auto units=formatRate(v,v>=0,buf);
            float x=tray.compact?111.f:108.f;
            float y=center+(i?2.f:-2.f-7*step);
            pixels(i?"W":"R",x,y,step,accent);
            char rate[48];
            if(tray.compact){
                if(strlen(buf)>3){
                    // Fit three digits plus the unit at 75% and 150% DPI.
                    int value=int(atof(buf)+.5);
                    sprintf_s(buf,"%d",value);
                }
                sprintf_s(rate,"%s%c",buf,*units);
            }
            else sprintf_s(rate,"%s%s",buf,units);
            pixels(rate,x+lane-(6*float(strlen(rate))-1)*step,y,step,palette().secondary);
        }
    }
    void render(HWND window, ULONGLONG now=GetTickCount64()){
        if(!prepare(window)) return;
        const auto& colors=palette();
        if(target){
            target->BeginDraw();
            target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            target->Clear(ColorF(colors.background,tray.opacity/100.f));
        }else layer.clear(colors.background,tray.opacity);
        // Corner marks and a command prompt replace the solid title strip.
        const float width=float(tray.designWidth()),bottom=float(tray.designHeight());
        for(float x:{0.f,width-12}) for(float y:{0.f,bottom-1}){
            box(x,y,12,1,colors.border);
            box(x==0?0.f:width-1,y==0?0.f:bottom-12,1,12,colors.border);
        }
        constexpr float titleY=Placement::header*.5f;
        for(int i=0;i<5;i++)box(20.f+2*i,titleY-9+2*i,2,2,colors.accent[0]);
        for(int i=0;i<4;i++)box(20.f+2*i,titleY+7-2*i,2,2,colors.accent[0]);
        pixels("BYTECAT",40,titleY-7,2,colors.secondary);
        box(127,titleY+5,10,2,colors.highlight(colors.accent[0]));
        const float step=faceStep(zoom);
        bool interactPreview=cat.activity.preview!=0;
        auto face=cat.pose(now);
        if(interactPreview){face.mood=Companion::Alert;face.blink=face.twitch=false;}
        bool showPreview=(cat.demo || interactPreview) &&
            (tray.companion>=2 || (cat.demo && cat.previewKind==Reactions::None));
        Companion::paint(face,showPreview?0:tray.companion,[&](int x,int y,unsigned c){
            box(width-18+(x-46)*step,titleY+(y-8.5f)*step,step,step,c);
        },cat.demo?Interaction::Gesture{}:cat.activity.pose(now),colors,cat.reaction(now));
        box(18,Placement::header,width-36,1,colors.divider);
        if(tray.enabled(Placement::Network))box(18,bottom-Placement::footer,width-36,1,colors.divider);
        advance(now);
        float rowTop=Placement::header;
        for(int j=0;j<=Placement::Disk;j++){
            if(!tray.visibleRow(j))continue;
            const float center=rowTop+.5f*tray.rowHeight(j);
            rowTop+=tray.rowHeight(j);
            unsigned accent=colors.accent[j==4?0:j];
            const auto& h=data.history[j];
            float value=data.count?h.back():-1;
            label(j,center,accent);
            bool demo=now<tray.demoEnd;
            unsigned phase=clocks[j].phase;
            float iconValue=value;
            if(demo){
                int style=tray.sprites.styleFor(j);
                if(style==Sprites::Matrix || style==Sprites::Stack)
                    iconValue=100.f*(36-std::abs(int(phase%72)-36))/36.f;
                if(style==Sprites::Cat)iconValue=100;
                if(style==Sprites::Fan)iconValue=100;
                if(style==Sprites::Tank && value<25)iconValue=50;
            }
            float unit=std::clamp(std::round(zoom*1.5f),1.f,std::floor(zoom*2.f))/zoom;
            if(tray.chart(j) && tray.sprites.styleFor(j)==Sprites::Cat && iconValue<8)
                unit=std::clamp(std::round(zoom*2.f)/zoom,1.85f,2.15f);
            tray.sprites.paint(j,iconValue,phase,accent,[&](int xx,int yy,int w,int hh,unsigned c){
                box(32+(xx-8)*unit,center+(yy-8)*unit,w*unit,hh*unit,c);
            },colors,demo?int(1+phase%3):diskLights(phase));
            char buf[32]="--";
            if(j==3 && value>0 && value<1)strcpy_s(buf,"<1");
            else if(value>=0)sprintf_s(buf,"%.0f",value);
            const float digit=digitStep(zoom,tray.compact);
            const float suffix=std::max(1.f,std::round(zoom*1.65f))/zoom;
            const float percentX=width-18-5*suffix;
            const float baseline=std::round((center+3.5f*digit)*zoom)/zoom;
            const float end=std::round((percentX-5)*zoom)/zoom;
            pixels(buf,end-(6*float(strlen(buf))-1)*digit,baseline-7*digit,digit,colors.text);
            if(value>=0)pixels("%",percentX,baseline-7*suffix,suffix,accent);
            if(j==4 && tray.rates()){diskRates(center,accent);continue;}
            if(!tray.chart(j)){
                if(j==1){
                    // Continuous tank with quarter marks.
                    box(111,center-4,58,8,colors.empty);
                    if(value>0)box(111,center-4,58*std::min(value,100.f)/100,8,accent);
                    for(int n=1;n<4;n++)box(111+14.5f*n,center-4,1,3,colors.background);
                    continue;
                }
                if(j==3){
                    // Tiled blocks echo the VRAM history columns.
                    for(int n=0;n<30;n++){
                        float fill=std::clamp(value*.3f-n,0.f,1.f);
                        float left=111.f+6*(n/3),top=center+3-5*(n%3);
                        box(left,top,4,3,colors.empty);
                        if(fill>0)box(left,top,4*fill,3,accent);
                    }
                    continue;
                }
                for(int n=0;n<10;n++){
                    const float fill=std::clamp(value*.1f-n,0.f,1.f);
                    float left=111.f+6*n;
                    box(left,center-5,4,10,colors.empty);
                    if(fill>0)box(left,center-5,4*fill,10,accent);
                }
                continue;
            }
            const float base=center+16;
            const float chartX=tray.compact?111.f:108.f;
            const float pitch=tray.compact?1.f:2.f;
            auto peak=[&](int index){
                float v=index>=60-data.count?h[index]:-1;
                return index+1>=60-data.count?std::max(v,h[index+1]):v;
            };
            if(j==3){
                // Thirty columns, each representing the peak of two seconds.
                for(int col=0;col<30;col++){
                    float v=peak(col*2);
                    float left=chartX+2*pitch*col;
                    const float barWidth=tray.compact?1.3f:2.f;
                    for(int k=0;k<8;k++){
                        float fraction=std::clamp(v/12.5f-k,0.f,1.f);
                        if(fraction>0){
                            float height=std::max(1.f,std::round(fraction*3));
                            box(left,base-4*k+3-height,barWidth,height,accent);
                        }
                        else if(k%2==0)box(left,base-4*k,barWidth,1,colors.grid);
                    }
                }
                continue;
            }
            for(int col=0;col<12;col+=tray.compact?2:1) for(int row=0;row<4;row++)
                box(chartX+5*pitch*col,base-row*11,2,2,colors.grid);
            float prev=-1;
            const int stride=tray.compact?2:1;
            for(int a=0;a<60;a+=stride){
                const float sample=tray.compact?peak(a):a>=60-data.count?h[a]:-1;
                if(sample<0){prev=-1;continue;}
                // Snap only at the final device resolution, even at low loads.
                const float top=base-sample*.34f,left=chartX+a*pitch;
                if(prev<0)prev=top;
                box(left,top,stride*pitch,base+3-top,colors.fill[j==4?0:j]);
                box(left,std::min(top,prev),stride*pitch,2.4f+std::abs(top-prev),accent);
                prev=top;
            }
        }
        if(tray.enabled(Placement::Network))network(width,bottom);
        if(target && FAILED(target->EndDraw())) {reset();return;}
        GdiFlush();
        if(!layer.present(window)) reset();
    }
};


static Card card;
static MediaPlayback media;
static void syncInteraction(HWND w,bool visible){
    auto& a=card.cat.activity;
    bool demo=card.cat.demo || a.preview;
    bool live=visible && tray.companion<2 && !demo;
    a.enable(w,live && tray.follow,live && tray.typing,live && tray.reactions,visible && demo);
    if(!tray.enabled(Placement::Network))a.reactions.resetInternet();
    if(!live || !tray.reactions || !tray.sing){
        a.reactions.media(GetTickCount64(),false);
        media.stop();
    }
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
    if(IsWindowVisible(w))for(int j=0;j<=Placement::Disk;j++){
            if(!tray.visibleRow(j))continue;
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
        if(!a){card.cat.activity.preview=0;card.cat.demo=0;KillTimer(w,6);}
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
    case WM_POWERBROADCAST:
        if(a==PBT_APMPOWERSTATUSCHANGE || a==PBT_POWERSETTINGCHANGE || a==PBT_APMRESUMEAUTOMATIC){
            card.data.details.power(tray.enabled(Placement::Battery));
            if(a==PBT_APMRESUMEAUTOMATIC)card.cat.activity.reactions.resetSignals();
        }
        return TRUE;
    case Placement::recheck:
        card.watchPower(w,tray.enabled(Placement::Battery));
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
        case WM_CONTEXTMENU: tray.menu(w,card.data); break;
        case WM_RBUTTONUP: if(!tray.modern) tray.menu(w,card.data); break;
        }
        return 0;
    case WM_HOTKEY:
        if(a==Tray::key) tray.toggle(w);
        if(a==2 && tray.passKey){tray.pass=!tray.pass;tray.commit(w);}
        return 0;
    case WM_CREATE:{
        DWORD corner=1;
        DwmSetWindowAttribute(w,33,&corner,sizeof(corner));
        if(!card.data.stamp)card.data.sample(tray.gpuTemperature,&tray);
        card.cat.sample(w,card.data,tray.companion);
        if(!SetTimer(w,1,1000,nullptr)) return -1;
        card.watchPower(w,tray.enabled(Placement::Battery));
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
        card.cat.previewKind=a>=2 && a<2+Reactions::Count?Reactions::Kind(a-2):Reactions::None;
        card.cat.demo=a && SetTimer(w,6,75,nullptr)?GetTickCount64():0;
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
            else if(!IsWindowVisible(w) || GetTickCount64()-card.cat.demo>=card.cat.demoDuration()){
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
        card.data.sample(tray.gpuTemperature && IsWindowVisible(w),&tray,IsWindowVisible(w)!=FALSE);
        {
            bool changed=tray.updateRows(card.data.gpuValue>=0,card.data.vramValue>=0);
            if(tray.updateDisk(card.data.disk.busy>=0) || changed)positionCard(w);
        }
        card.cat.sample(w,card.data,tray.companion,
            tray.sing && card.cat.activity.reactions.enabled && media.poll(GetTickCount64()));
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
    case WM_CONTEXTMENU: tray.menu(w,card.data); return 0;
    case WM_KEYDOWN:
        if(a==VK_ESCAPE) tray.hide(w);
        return 0;
    case WM_DESTROY:
        card.watchPower(w,false);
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
    card.data.sample(tray.gpuTemperature,&tray);
    tray.updateRows(card.data.gpu.primed(),card.data.vramValue>=0,true);
    tray.updateDisk(card.data.disk.query!=nullptr,true);
    RECT r=tray.current();
    DWORD style=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
    if(tray.pinned)style|=WS_EX_TOPMOST;
    HWND window=CreateWindowExW(style,wc.lpszClassName,
        L"Bytecat",WS_POPUP,r.left,r.top,r.right-r.left,r.bottom-r.top,
        nullptr,nullptr,instance,nullptr);
    if(!window) return 3;
    card.render(window);
    if(!card.layer.bytes){DestroyWindow(window);return 4;}
    ShowWindow(window,SW_SHOWNOACTIVATE);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return 0;
}
























