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
#include "MonitorText.h"
#include "FlyingText.h"
#include "Settings.h"

#include <wrl/client.h>
#include <cwchar>
#include "Sampler.h"
#include "Companion.h"
#include "MediaPlayback.h"

using Microsoft::WRL::ComPtr;
using namespace D2D1;

static Tray tray;
static Settings settings;
static pet::Profile household;
struct Card {
    Layer layer;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1RenderTarget> target;
    ComPtr<ID2D1SolidColorBrush> ink;
    Sampler data;
    Companion cat;
    FlyingText trail;
    pet::Endings endings;
    pet::Moves moves;
    ULONGLONG remembered=0;
    int ending=6;
    unsigned day=pet::today();
    bool calm(const pet::Scene& s)const{
        return s.ambient && s.reaction.kind==Reactions::None &&
            (s.face.mood==Companion::Alert || s.face.mood==Companion::Curious) &&
            s.gesture==Interaction::Gesture{} && !cat.activity.reactions.pressureNow;
    }
    pet::Scene scene(ULONGLONG now)const{
        pet::Scene s;s.background=tray.sceneBackground;
        s.face=cat.pose(now);s.gesture=cat.demo?Interaction::Gesture{}:cat.activity.pose(now);
        s.reaction=cat.reaction(now);s.mini=tray.view==Placement::Mini;
        auto& c=household.cat;
        s.anniversary=c.anniversary(day);
        s.ambient=tray.reactions && !cat.demo && !cat.activity.preview;
        s.hat=c.reunionDue(day) && !cat.demo && !cat.activity.preview;
        if(cat.demo && cat.previewMoves){
            s.face={Companion::Alert,s.face.sky,0,false,false};
            s.move=pet::Moves::Frame::preview(now-cat.demo);
        }else if(moves.running(now) && !cat.demo && !cat.activity.preview){
            if(moves.touch() && (s.reaction.kind==Reactions::None || s.reaction.kind==Reactions::Sing)){
                s.move=moves.pose(now,s.touch);s.ending=ending;s.reaction={};
            }else if(!moves.touch() && calm(s))s.move=moves.pose(now,s.touch);
        }
        return s;
    }
    void stopMove(HWND w){
        moves.cue=pet::Moves::None;KillTimer(w,10);
    }
    void beginMove(HWND w,pet::Moves::Cue cue,ULONGLONG now){
        if(SetTimer(w,10,pet::Moves::step,nullptr))moves.begin(cue,now,household.cat.seed);
        InvalidateRect(w,nullptr,FALSE);
    }
    void sampleMoves(HWND w,ULONGLONG now){
        const auto& r=cat.activity.reactions;
        if(!r.enabled || moves.running(now) || r.stretchDue || !calm(scene(now)))return;
        auto cue=moves.opportunity(now,r.lastTap,household.cat.seed);
        if(cue!=pet::Moves::None)beginMove(w,cue,now);
    }
    // Memories are milestones, not a log of the user's sessions. Previews are inert.
    void memories(HWND w,ULONGLONG now){
        day=pet::today();
        if(!IsWindowVisible(w) || tray.companionMode()>=2 || cat.demo || cat.activity.preview)return;
        auto& r=cat.activity.reactions;
        if(!r.enabled || r.start==remembered)return;
        auto k=r.pose(now).kind;
        if(k!=Reactions::Coffee && k!=Reactions::Sing && k!=Reactions::Wave)return;
        auto c=household.cat;
        if(k==Reactions::Coffee && c.coffee<2)++c.coffee;
        if(k==Reactions::Sing)c.duet=1;
        if(k==Reactions::Wave && now-r.start>=2200){
            // A click-through cat can still bring its gift on a genuine return.
            if(!c.given)c.given=day;
            else if(c.reunionDue(day))c.reunited=1;
        }
        if(k!=Reactions::Wave || now-r.start>=2200)remembered=r.start;
        if(c!=household.cat)household.commit(c);
    }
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
        constexpr const char* units[]={"KB/s","MB/s","GB/s","TB/s"};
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
    // All monitor coordinates are DIPs except the final text and portrait pass.
    static constexpr float inset=16,iconX=27,labelX=47,graphX=103,valueLane=74;
    monitor::Type type;
    int px(float dip)const{return type.px(dip);}
    static void capacity(char (&buf)[16],uint64_t bytes){
        double amount=bytes/1073741824.;
        const char* unit="GiB";
        if(amount>=1023.5){amount/=1024;unit="TiB";}
        if(amount>=99.95)sprintf_s(buf,"%.0f %s",amount,unit);
        else sprintf_s(buf,"%.1f %s",amount,unit);
    }
    void rowText(int j,float center,unsigned accent){
        const auto& colors=palette();
        const auto& secondary=type.detail;
        const char* name=j==0?"CPU":j==1?"RAM":j==2?"GPU":j==3?"VRAM":data.disk.solid?"SSD":"DSK";
        char detail[16]{};
        if(j==0 && tray.enabled(Placement::PeakCore) && data.details.peak>=0)sprintf_s(detail,"%d%%",data.details.peak);
        if(j==1 && tray.enabled(Placement::RamAmount) && data.totalRam)capacity(detail,data.ramBytes(tray.showAvailable));
        if(j==2 && tray.gpuTemperature && data.gpuCelsius>=0)sprintf_s(detail,"%d*C",data.gpuCelsius);
        if(j==3 && tray.enabled(Placement::VramAmount) && data.vramValue>=0)capacity(detail,data.vramBytes(tray.showAvailable));
        if(j==4 && tray.enabled(Placement::DiskTemp) && data.disk.celsius>=0)sprintf_s(detail,"%d*C",data.disk.celsius);
        int mid=px(center),x=px(labelX);
        int gap=px(4);
        bool two=*detail && secondary.width(detail)<=px(graphX-labelX-3);
        int baseline=mid+(type.label.cap-(two?secondary.cap+gap:0))/2;
        type.label.draw(layer,name,x,baseline,accent);
        if(two)secondary.draw(layer,detail,x,baseline+gap+secondary.cap,colors.border);

        float value=data.count?data.history[j].back():-1;
        char number[32]="--";
        if(j==3 && value>0 && value<1)strcpy_s(number,"<1");
        else if(value>=0)sprintf_s(number,"%.0f",value);
        int right=layer.size.cx-px(inset);
        baseline=mid+type.value.cap/2;
        if(value>=0){
            right-=secondary.width("%");
            secondary.draw(layer,"%",right,baseline,colors.secondary);
            right-=px(2);
        }
        type.value.draw(layer,number,right-type.value.width(number),baseline,colors.text);
        if(j!=4 || !tray.rates())return;
        // Both read/write lanes share the exact left and right stops of the bars.
        for(int i=0;i<2;i++){
            float v=i?data.disk.write:data.disk.read;
            auto units=formatRate(v,v>=0,number);
            int y=mid+(i?1:-1)*px(7)+secondary.cap/2;
            secondary.draw(layer,i?"W":"R",px(graphX),y,colors.border);
            int unitX=px(tray.designWidth()-valueLane)-secondary.width(units);
            secondary.draw(layer,units,unitX,y,colors.border);
            secondary.draw(layer,number,unitX-px(4)-secondary.width(number),y,colors.secondary);
        }
    }
    void monitorText(float bottom){
        auto& colors=palette();
        type.label.draw(layer,"BYTECAT",px(32),px(Placement::header*.5f)+type.label.cap/2,colors.text,px(1.6f));
        float top=Placement::header;
        for(int j=0;j<=Placement::Disk;j++)if(tray.visibleRow(j)){
            float height=float(tray.rowHeight(j));
            rowText(j,top+height*.5f,colors.accent[j==4?0:j]);top+=height;
        }
        if(!tray.enabled(Placement::Network))return;
        const int mid=px(bottom-Placement::footer*.5f),baseline=mid+type.label.cap/2;
        for(int j=0;j<2;j++){
            char buf[32];auto units=formatRate(j?data.up:data.down,data.connected,buf);
            int numberWidth=type.label.width(buf),unitWidth=type.detail.width(units);
            int x=j?layer.size.cx-px(inset)-unitWidth-px(4)-numberWidth:px(inset+18);
            type.label.draw(layer,buf,x,baseline,colors.text);
            type.detail.draw(layer,units,x+numberWidth+px(4),baseline,colors.border);
            int ax=x-px(13),sign=j?-1:1,len=std::max(3,px(5));
            unsigned color=j?colors.accent[1]:colors.highlight(colors.accent[0]);
            int stroke=std::max(1,px(1.4f));
            layer.fill(ax,mid-len,ax+stroke,mid+len+1,color);
            for(int k=1;k<len;k++)for(int side:{-1,1}){
                int col=ax+k*side,y=mid+sign*(len-k);
                layer.fill(col,y,col+stroke,y+stroke,color);
            }
        }
    }
    static bool canFly(const pet::Scene& s){
        return s.touch<0 && s.move.cue==pet::Moves::None && (s.reaction.kind==Reactions::None || s.reaction.kind==Reactions::Fast);
    }
    void headerCat(ULONGLONG now){
        pet::Seat seat;auto s=scene(now);s.mini=true;seat.paint(household.cat,s);
        // The standing cat spans cells 48..111, not the whole 156-cell scene.
        // Anchor its tail to the value column, never to the transparent margin.
        const int h=px(Placement::header),right=layer.size.cx-px(inset);
        const float unit=.54f*zoom;
        int ox=right-int(std::round(112*unit));
        // Compress just the space above the ears. Letters and props stay in
        // frame without shifting the cat's baseline each time the user types.
        int oy=h/2-int(std::round(55*unit));
        int ears=std::max(1,oy+int(std::round(28*unit)));
        for(int y=1;y<h-1;y++){
            int row=y<ears?(y-1)*28/ears:int((y-oy)/unit);
            if(row>=pet::Seat::H)break;
            for(int x=ox+int(34*unit);x<std::min(int(layer.size.cx),ox+int(122*unit));x++){
                auto color=seat.pixels[row][int((x-ox)/unit)];
                if(color)layer.bytes[y*layer.size.cx+x]=color;
            }
        }
        if(canFly(s))trail.draw(layer,s.gesture,right-px(26),std::max(6,ears/2+1),std::max(8,px(9)),std::max(9,px(10)));
    }
    void render(HWND window, ULONGLONG now=GetTickCount64()){
        if(!prepare(window)) return;
        if(tray.view!=Placement::Monitor){
            pet::Seat seat;auto s=scene(now);s.softEdges=!s.mini;
            seat.paint(household.cat,s);
            GdiFlush();seat.scale(layer.bytes,layer.size.cx,layer.size.cy,s.mini);
            int w=layer.size.cx,h=layer.size.cy;
            if(canFly(s)){
                int pitch=std::max(12,w/(s.mini?8:11));
                trail.draw(layer,s.gesture,w/2,h/7,pitch,std::max(11,int(std::round(zoom*(s.mini?16:20)))));
            }
            if(!layer.present(window,tray.currentOpacity()))reset();
            return;
        }
        const auto& colors=palette();
        const unsigned background=colors.spot?0x171717:colors.background;
        const unsigned divider=colors.spot?0x373737:colors.divider;
        if(target){
            target->BeginDraw();
            target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            target->Clear(ColorF(background,tray.opacity/100.f));
        }else layer.clear(background,tray.opacity);
        const float width=float(tray.designWidth()),bottom=float(tray.designHeight());
        constexpr float titleY=Placement::header*.5f;
        for(int i=0;i<5;i++){
            auto color=colors.highlight(colors.accent[0]);
            box(inset+i,titleY-5+i,2,1,color);box(inset+i,titleY+4-i,2,1,color);
        }
        const float step=1.5f;
        bool interactPreview=cat.activity.preview!=0;
        auto face=cat.pose(now);
        if(interactPreview){face.mood=Companion::Alert;face.blink=face.twitch=false;}
        bool showPreview=(cat.demo || interactPreview) &&
            (tray.companion>=2 || (cat.demo && cat.previewKind==Reactions::None));
        const bool portrait=showPreview || tray.companion<2;
        if(!portrait || tray.companion==0){
            // In the monitor header the sky lives to the left of the tiny companion.
            Companion::paint(face,portrait?2:tray.companion,[&](int x,int y,unsigned c){
                float sunX=width-inset-(portrait?56.f:8.f);
                box(sunX+(x-38.5f)*step,titleY+(y-8.5f)*step,step,step,c);
            },{},colors);
        }
        box(inset,Placement::header,width-2*inset,1/zoom,divider);
        if(tray.enabled(Placement::Network)){
            box(inset,bottom-Placement::footer,width-2*inset,1/zoom,divider);
            box(width/2,bottom-Placement::footer*.5f-6,1/zoom,12,divider);
        }
        advance(now);
        float rowTop=Placement::header;
        for(int j=0;j<=Placement::Disk;j++){
            if(!tray.visibleRow(j))continue;
            const float center=rowTop+.5f*tray.rowHeight(j);
            rowTop+=tray.rowHeight(j);
            unsigned accent=colors.accent[j==4?0:j];
            const auto& h=data.history[j];
            float value=data.count?h.back():-1;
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
            const bool running=tray.sprites.styleFor(j)==Sprites::Cat && iconValue>=8;
            float unit=running?std::max(1.f,std::round(zoom))/zoom:1.35f;
            tray.sprites.paint(j,iconValue,phase,accent,[&](int xx,int yy,int w,int hh,unsigned c){
                box(iconX+(xx-8)*unit,center+(yy-8)*unit,w*unit,hh*unit,c);
            },colors,demo?int(1+phase%3):diskLights(phase));
            if(j==4 && tray.rates())continue;
            const float span=width-graphX-valueLane;
            const float chartX=graphX;
            if(!tray.chart(j)){
                const float ratio=std::clamp(value*.01f,0.f,1.f);
                if(j==1){
                    box(chartX,center-2.5f,span,5,colors.empty);
                    if(ratio>0)box(chartX,center-2.5f,span*ratio,5,accent);
                }else{
                    constexpr int ticks=16;
                    const float gap=2,part=(span+gap)/ticks;
                    for(int i=0;i<ticks;i++){
                        const float left=chartX+i*part;
                        const float amount=std::clamp(ratio*ticks-i,0.f,1.f);
                        if(j==3){
                            for(int n=0;n<2;n++)box(left,center+1-4*n,part-gap,3,
                                amount*2>n?accent:colors.empty);
                        }else{
                            box(left,center-3,part-gap,6,colors.empty);
                            if(amount>0)box(left,center-3,(part-gap)*amount,6,accent);
                        }
                    }
                }
                continue;
            }
            const float base=center+16;
            const float pitch=span/60;
            auto peak=[&](int index){
                float v=index>=60-data.count?h[index]:-1;
                return index+1>=60-data.count?std::max(v,h[index+1]):v;
            };
            if(j==3){
                // Thirty columns, each representing the peak of two seconds.
                for(int col=0;col<30;col++){
                    float v=peak(col*2);
                    float left=chartX+2*pitch*col;
                const float barWidth=2*pitch-1;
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
        if(target && FAILED(target->EndDraw())) {reset();return;}
        GdiFlush();
        // The panel dissolves at the edge; type and the portrait stay sharp.
        int margin=int(std::round(13*zoom));
        layer.feather(margin,margin);
        if(type.prepare(layer.dc,zoom))monitorText(bottom);
        if(portrait)headerCat(now);
        if(!layer.present(window)) reset();
    }
};


static Card card;
static MediaPlayback media;
static void syncInteraction(HWND w,bool visible){
    auto& a=card.cat.activity;
    bool demo=card.cat.demo || a.preview;
    bool live=visible && tray.companionMode()<2 && !demo;
    if(!live || (!tray.reactions && card.moves.cue!=pet::Moves::PlainFive))card.stopMove(w);
    a.setLetters(tray.letterMode);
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
    // No fast chart or runner timers while only the companion is visible.
    unsigned ms=tray.view!=Placement::Monitor?0:GetTickCount64()<tray.demoEnd?75:pixel::period(card.data.history[0].back());
    unsigned fast=0;
    if(tray.view==Placement::Monitor && IsWindowVisible(w))for(int j=0;j<=Placement::Disk;j++){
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
static void switchView(HWND w,int mode){
    if(mode<0 || mode>2)return;
    tray.view=mode;
    tray.commit(w);
    if(!IsWindowVisible(w))tray.show(w);
}
static void petCat(HWND w){
    if(card.cat.demo || card.cat.activity.preview)SendMessageW(w,WM_APP+4,0,0);
    if(!IsWindowVisible(w))tray.show(w);
    if(tray.companionMode()>=2)switchView(w,Placement::WindowSeat);
    auto next=household.cat;card.day=pet::today();
    if(!next.given)next.given=card.day;
    else if(next.reunionDue(card.day))next.reunited=1;
    if(next!=household.cat)household.commit(next);
    auto& reactions=card.cat.activity.reactions;
    if(reactions.current==Reactions::Letter)reactions.current=Reactions::None;
    reactions.letterDue=false;
    card.ending=card.endings.next(next.habit);
    card.beginMove(w,tray.reactions?pet::Moves::Five:pet::Moves::PlainFive,GetTickCount64());
}
static LRESULT CALLBACK events(HWND w,UINT msg,WPARAM a,LPARAM b){
    if(tray.restart && msg==tray.restart){
        if(!tray.attach(w) && !tray.shortcut) tray.show(w);
        return 0;
    }
    switch(msg){
    case WM_SYSCOMMAND:
        if((a&0xfff0)==SC_MINIMIZE){switchView(w,Placement::Mini);return 0;}
        break;
    case Tray::openSettings:settings.open(w,tray,household,card.cat.activity);return 0;
    case Tray::catChanged:{
        tray.setNickname(household.cat.name);
        card.stopMove(w);card.moves={};card.endings={};card.ending=6;
        // Don't credit an in-progress song or coffee scene to the new cat.
        auto& cat=card.cat;
        card.remembered=cat.activity.reactions.start;card.day=pet::today();
        if(cat.activity.preview || cat.demo)SendMessageW(w,WM_APP+4,0,0);
        cat.mood=Companion::Welcome;cat.until=GetTickCount64()+2000;
        InvalidateRect(w,nullptr,FALSE);return 0;
    }
    case pet::highFive:
        if(a)pet::saveCard(w,household.cat,tray.sceneBackground);else petCat(w);
        return 0;
    case pet::viewChanged:switchView(w,int(a));return 0;
    case WM_LBUTTONUP:
        if(tray.view!=Placement::Monitor && !tray.transparent())petCat(w);
        return 0;
    case WM_SHOWWINDOW:
        if(!a){card.cat.activity.preview=0;card.cat.demo=0;card.cat.previewMoves=false;KillTimer(w,6);}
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
        positionCard(w);pace(w);settings.sync();
        return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_NCHITTEST:
        if(tray.transparent())return HTTRANSPARENT;
        break;
    case Tray::reveal: tray.show(w); return 0;
    case Tray::callback:
        switch(LOWORD(b)){
        case WM_LBUTTONUP:
            if(tray.modern)break;
            [[fallthrough]];
        case NIN_SELECT: case NIN_KEYSELECT:
            if(IsWindowVisible(w))switchView(w,tray.toggleData());else tray.show(w);
            break;
        case WM_CONTEXTMENU: tray.menu(w,card.data); break;
        case WM_RBUTTONUP: if(!tray.modern) tray.menu(w,card.data); break;
        }
        return 0;
    case WM_HOTKEY:
        if(a==Tray::key) tray.toggle(w);
        if(a==2 && tray.passKey){tray.clickThrough()=!tray.clickThrough();tray.commit(w);}
        return 0;
    case WM_CREATE:{
        DWORD corner=1;
        DwmSetWindowAttribute(w,33,&corner,sizeof(corner));
        if(!card.data.stamp)card.data.sample(tray.gpuTemperature,&tray);
        card.cat.sample(w,card.data,tray.companionMode());
        if(!SetTimer(w,1,1000,nullptr)) return -1;
        card.watchPower(w,tray.enabled(Placement::Battery));
        tray.start(w);
        return 0;
    }
    case WM_APP+5:
        KillTimer(w,6);
        card.cat.demo=0;card.cat.previewMoves=false;
        card.cat.activity.clear();
        card.cat.activity.preview=GetTickCount64();
        syncInteraction(w,true);
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_APP+4:
        card.cat.activity.preview=0;
        KillTimer(w,6);
        card.cat.previewMoves=a==Companion::movesDemo;
        card.cat.previewKind=a>=2 && a<2+Reactions::Count?Reactions::Kind(a-2):Reactions::None;
        card.cat.demo=a && SetTimer(w,6,75,nullptr)?GetTickCount64():0;
        syncInteraction(w,IsWindowVisible(w)!=FALSE);
        InvalidateRect(w,nullptr,FALSE);
        return 0;
    case WM_APP+3: pace(w); InvalidateRect(w,nullptr,FALSE); return 0;

    case WM_TIMER:
        if(a==10){
            auto now=GetTickCount64();
            if(!card.moves.running(now) || (!card.moves.touch() && card.scene(now).move.cue==pet::Moves::None) ||
               (card.moves.cue==pet::Moves::Five && card.cat.activity.tapAt>card.moves.start))card.stopMove(w);
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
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
                card.cat.demo=0;card.cat.previewMoves=false;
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
            if(tray.view==Placement::Monitor && !card.refresh && IsWindowVisible(w)) InvalidateRect(w,nullptr,FALSE);
            return 0;
        }
        if(a==2){if(!tray.added) tray.attach(w);return 0;}
        card.data.sample(tray.gpuTemperature && IsWindowVisible(w),&tray,IsWindowVisible(w)!=FALSE);
        {
            bool changed=tray.updateRows(card.data.gpuValue>=0,card.data.vramValue>=0);
            if(tray.updateDisk(card.data.disk.busy>=0) || changed)positionCard(w);
        }
        {
            auto previousSky=card.cat.sky;
            card.cat.sample(w,card.data,tray.companionMode(),
                tray.sing && card.cat.activity.reactions.enabled && media.poll(GetTickCount64()));
            if(previousSky!=card.cat.sky && settings.window())settings.sync();
        }
        card.memories(w,GetTickCount64());
        card.sampleMoves(w,GetTickCount64());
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
        if(settings.window())DestroyWindow(settings.window());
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
    bool configure=wcscmp(args,L"--settings")==0;
    if(HWND existing=FindWindowW(L"DesktopWidgets.Performance",L"Bytecat")){
        PostMessageW(existing,configure?Tray::openSettings:Tray::reveal,0,0);
        return 0;
    }
    tray.sprites.load();
    tray.load(tray.sprites.config);
    household.load(tray.sprites.config);
    tray.setNickname(household.cat.name);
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
    if(configure)PostMessageW(window,Tray::openSettings,0,0);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){
        if(settings.dispatch(msg))continue;
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return 0;
}
























