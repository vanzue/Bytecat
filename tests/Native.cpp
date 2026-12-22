#include "../host/Main.cpp"
#include <cstdio>
#include <thread>
#include <vector>
#include <cmath>
#include <SystemMediaTransportControlsInterop.h>

// Exercise the tray read/write path without touching Windows startup.
static bool testStartup(){
    std::wstring path=L"Software\\BytecatStartupTest-"+std::to_wstring(GetCurrentProcessId());
    HKEY key=nullptr;
    DWORD disposition=0;
    auto status=RegCreateKeyExW(HKEY_CURRENT_USER,path.c_str(),0,nullptr,REG_OPTION_VOLATILE,
                                KEY_READ|KEY_WRITE,nullptr,&key,&disposition);
    if(status!=ERROR_SUCCESS)return false;
    RegCloseKey(key);
    if(disposition!=REG_CREATED_NEW_KEY)return false;
    Startup setting{path.c_str()};
    bool ok=setting.state()==Startup::Off && setting.toggle(Startup::Off) &&
        setting.state()==Startup::On && !setting.toggle(Startup::Off) &&
        setting.toggle(Startup::On) && setting.state()==Startup::Off;
    constexpr wchar_t other[]=L"Different executable";
    ok=ok && RegSetKeyValueW(HKEY_CURRENT_USER,path.c_str(),Startup::name,REG_SZ,other,sizeof(other))==ERROR_SUCCESS &&
        setting.state()==Startup::Unavailable && !setting.toggle(Startup::On) && !setting.toggle(Startup::Off);
    return RegDeleteKeyW(HKEY_CURRENT_USER,path.c_str())==ERROR_SUCCESS && ok;
}

// Opt-in integration test. Publish a temporary, silent session belonging to
// the test window. Never touch another player's transport controls.
static int mediaTest(){
    using namespace ABI::Windows::Media;
    auto waitFor=[](bool expected){
        for(int i=0;i<60;i++){
            auto now=GetTickCount64();
            bool playing=media.poll(now);
            if(media.manager && playing==expected)return true;
            if(media.retryAt>now)return false;
            MSG msg{};
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))DispatchMessageW(&msg);
            Sleep(50);
        }
        return false;
    };
    if(!waitFor(false)){
        puts(media.manager?"Another session is playing, skipping silent test":"Session manager unavailable");
        media.stop();return 73;
    }
    int result=[](auto& wait){
        ComPtr<ISystemMediaTransportControlsInterop> factory;
        ComPtr<ISystemMediaTransportControls> ctl;
        auto id=Microsoft::WRL::Wrappers::HStringReference(RuntimeClass_Windows_Media_SystemMediaTransportControls);
        if(FAILED(RoGetActivationFactory(id.Get(),IID_PPV_ARGS(&factory))))return 74;
        HWND w=CreateWindowExW(0,L"STATIC",L"Bytecat playback test",WS_POPUP,0,0,10,10,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
        if(!w)return 75;
        int code=76;
        if(SUCCEEDED(factory->GetForWindow(w,IID_PPV_ARGS(&ctl))) && ctl){
            ctl->put_IsEnabled(true);
            ctl->put_IsPlayEnabled(true);
            ctl->put_IsPauseEnabled(true);
            ctl->put_PlaybackStatus(MediaPlaybackStatus_Playing);
            bool started=wait(true);
            ctl->put_PlaybackStatus(MediaPlaybackStatus_Paused);
            bool paused=wait(false);
            printf("Windows media observed playing=%d paused=%d\n",started,paused);
            code=started && paused?0:77;
            ctl->put_IsEnabled(false);
            ctl.Reset();
        }
        DestroyWindow(w);
        return code;
    }(waitFor);
    media.stop();
    return result;
}

static bool testReactions(bool exportFrames){
    using R=Reactions;
    Interaction input;
    auto& r=input.reactions;
    r.configure(true,true,true);
    for(int i=0;i<11;i++)input.tap(1000+i*150);
    if(r.pose(2500).kind!=R::None)return false;
    input.tap(2650);
    if(r.pose(2650).kind!=R::Fast || r.pose(5050).kind!=R::None)return false;
    for(int i=0;i<12;i++)input.tap(6000+i*150);
    if(r.pose(7650).kind!=R::None)return false; // cooldown
    r.sample(15649,12,7999);
    if(r.pose(15649).kind!=R::None)return false;
    r.sample(15650,12,8000);
    if(r.pose(15650).kind!=R::Stretch)return false;
    r.configure(true,true,false);
    if(r.pose(15651).kind!=R::None || r.stretchDue)return false;
    input.move({0,0},20000);
    for(int i=0;i<10;i++)input.move({i%2?15:0,0},20100+i*100);
    for(int i=0;i<4;i++)input.move({i%2?0:32,0},21500+i*225);
    if(r.pose(22175).kind!=R::None)return false;
    input.move({32,0},22400);
    if(r.pose(22400).kind!=R::Stars)return false;
    r.configure(false,false,false);
    if(r.pose(22401).kind!=R::None)return false;
    r.configure(true,false,false);
    for(int i=0;i<=1200;i++)r.sample(23000+i*1000,22,0);
    if(r.pose(1223000).kind!=R::None)return false;
    r.sample(1224000,23,0);
    if(r.pose(1224000).kind!=R::Yawn)return false;
    for(int i=1202;i<=3000;i++)r.sample(23000+i*1000,0,0);
    if(r.pose(3023000).kind!=R::None)return false;
    r.sample(3024000,0,3000);
    if(r.pose(3024000).kind!=R::Coffee)return false;
    r.sample(3621000,0,600000);
    r.sample(3622000,0,0);
    if(r.pose(3622000).kind!=R::Wave)return false;
    r.sample(3626000,0,0);
    if(r.pose(3626000).kind!=R::None || r.active>1000)return false;

    R alerts;
    alerts.configure(true,false,false);
    alerts.pressure(1000,89.99f,-1);
    if(alerts.pose(1000).kind!=R::None)return false;
    alerts.media(1100,true);
    if(alerts.pose(1100).kind!=R::Sing)return false;
    alerts.pressure(1200,90,-1);
    if(alerts.pose(1200).kind!=R::RamSpill)return false;
    alerts.pressure(33000,88,40);
    alerts.pressure(34000,91,40);
    if(alerts.pose(34000).kind!=R::None)return false;
    alerts.pressure(35000,84,90);
    if(alerts.pose(35000).kind!=R::VramSpill)return false;
    alerts.pressure(70000,84,-1);
    alerts.pressure(71000,84,95);
    if(alerts.pose(71000).kind!=R::None)return false;
    alerts.pressure(72000,90,50);
    if(alerts.pose(72000).kind!=R::RamSpill)return false;
    alerts.pressure(76000,40,50);
    alerts.media(76000,true);
    if(alerts.pose(76000).kind!=R::Sing)return false;
    alerts.media(77000,false);
    if(alerts.pose(77000).kind!=R::None)return false;
    alerts.media(78000,true);
    if(alerts.pose(78000).kind!=R::Sing)return false;
    alerts.media(85000,true);
    if(alerts.pose(85000).kind!=R::None)return false;
    alerts.media(108000,true);
    if(alerts.pose(108000).kind!=R::Sing)return false;
    alerts.play(R::Fast,108100);
    alerts.pressure(108200,91,95);
    if(alerts.pose(108200).kind!=R::VramSpill)return false;
    alerts.pressure(114000,91,95);
    if(alerts.pose(114000).kind!=R::None)return false;
    alerts.configure(false,false,false);
    alerts.pressure(120000,100,100);
    alerts.media(120000,true);
    if(alerts.pose(120000).kind!=R::None)return false;
    // A virtual NIC may stay up throughout the transition. Throughput must
    // not prevent the Internet reaction, even with a gap in Windows hints.
    R network;
    network.configure(true,false,false);
    Sampler traffic;
    traffic.connected=true;
    auto observe=[&](unsigned tick,NL_NETWORK_CONNECTIVITY_LEVEL_HINT level){
        traffic.connectivity=level;
        R::Signals sample;
        sample.internet=traffic.internetState();
        network.status(tick*1000,sample);
        return network.pose(tick*1000).kind;
    };
    if(observe(1,NetworkConnectivityLevelHintInternetAccess)!=R::None ||
       observe(2,NetworkConnectivityLevelHintLocalAccess)!=R::None ||
       observe(3,NetworkConnectivityLevelHintUnknown)!=R::None ||
       observe(4,NetworkConnectivityLevelHintNone)!=R::None ||
       observe(5,NetworkConnectivityLevelHintLocalAccess)!=R::None ||
       observe(6,NetworkConnectivityLevelHintConstrainedInternetAccess)!=R::Offline)return false;
    if(observe(10,NetworkConnectivityLevelHintHidden)!=R::None ||
       observe(11,NetworkConnectivityLevelHintInternetAccess)!=R::None ||
       observe(12,NetworkConnectivityLevelHintInternetAccess)!=R::None ||
       observe(13,NetworkConnectivityLevelHintInternetAccess)!=R::Online)return false;
    // Letter Block uses timing only. Four pulses arm one short pause, not a burst.
    R toy;
    toy.configure(true,false,true);
    for(int i=0;i<4;i++)toy.tap(1000+i*400);
    toy.sample(5199,12,2999);
    if(toy.pose(5199).kind!=R::None)return false;
    toy.sample(5200,12,3000);
    if(toy.pose(5200).kind!=R::Letter || toy.pose(6400).block!=toy.pose(5200).block)return false;
    toy.status(6500,{0,10,1,44,0,50});
    if(toy.pose(6500).kind!=R::LowBattery)return false;
    for(int i=0;i<4;i++)toy.tap(12000+i*400);
    toy.sample(16200,12,3000);
    if(toy.pose(16200).kind!=R::None || toy.letterDue)return false;
    for(int i=0;i<12;i++)toy.tap(200000+i*150);
    toy.sample(204650,12,3000);
    if(toy.pose(204650).kind!=R::None)return false;
    toy.sample(209650,12,8000);
    if(toy.pose(209650).kind!=R::Stretch)return false;
    for(int i=0;i<4;i++)toy.tap(220000+i*400);
    toy.sample(224200,12,3000);
    if(toy.pose(224200).kind!=R::Letter || toy.pose(224200).block!=1)return false;
    toy.configure(true,false,false);
    if(toy.pose(224201).kind!=R::None || toy.letterDue)return false;
    // Decorative letters advance with merged pulses, never key codes.
    Interaction keys;
    keys.tap(1000);
    auto firstGlyph=keys.pose(1001).letters[0];
    if(!firstGlyph || keys.pose(1075).letters[1]!=firstGlyph ||
       keys.pose(1525)!=Interaction::Gesture{})return false;
    keys.tap(4000);
    if(keys.pose(4001).letters[0])return false;
    keys.tap(31000);
    if(!keys.pose(31001).letters[0] || keys.pose(31001).letters[0]==firstGlyph)return false;
    keys.setLetters(0);
    keys.tap(32000);
    if(!keys.pose(32001).paw || keys.pose(32001).letters[0])return false;
    keys.setLetters(2);
    for(int i=0;i<5;i++)keys.tap(33000+i*110);
    auto trail=keys.pose(33440);
    if(std::count_if(trail.letters.begin(),trail.letters.end(),[](unsigned v){return v!=0;})!=5)return false;
    keys.clear();
    if(keys.pose(33441)!=Interaction::Gesture{})return false;
    keys.preview=40000;
    if(!keys.pose(44000).letters[0])return false;
    keys.setLetters(0);
    if(keys.pose(44000).letters[0])return false;
    keys.preview=0;keys.setLetters(2);
    bool seen[128]{};int unique=0;
    for(unsigned i=0;i<128;i++){
        auto time=50000+i*120;keys.tap(time);auto ch=keys.pose(time).letters[0];
        if(!ch || ch>=128 || Interaction::alphabet.find(char(ch))==std::string_view::npos)return false;
        if(!seen[ch]){seen[ch]=true;++unique;}
    }
    if(unique<20)return false;
    keys.setLetters(Interaction::typedMode);keys.tap(70000);
    if(keys.pose(70000).letters[0])return false; // A background pulse must never produce literal text.
    keys.typed(U'x',70001);keys.typed(U'8',70001);keys.typed(U'?',70001);
    auto literal=keys.pose(70001);
    if(literal.letters[0]!=U'?' || literal.letters[1]!=U'8' || literal.letters[2]!=U'x' || keys.pose(70526).letters[6])return false;
    for(int id=1;id<coat::Count;id++){
        unsigned face[17][46]{};
        bool clipped=false;
        auto plot=[&](int x,int y,unsigned color){
            if(unsigned(x)>=46 || unsigned(y)>=17)clipped=true;
            else face[y][x]=color;
        };
        Companion::Pose alert{Companion::Alert,Companion::Day,0,false,false};
        Companion::paint(alert,0,plot,{},pixel::terminal,{},coat::Kind(id));
        if(id==coat::White && face[7][32]!=0xffffff)return false;
        if(id==coat::BrownTabby && face[6][32]!=coat::looks[id].shade)return false;
        Companion::paint(alert,0,plot,trail,pixel::terminal,{},coat::Kind(id));
        for(int k=0;k<R::Count;k++)for(unsigned ms=0;ms<R::scenes[k].duration;ms+=75)
            Companion::paint(alert,0,plot,{},pixel::terminal,R::frame(R::Kind(k),ms),coat::Kind(id));
        if(clipped)return false;
    }
    R device;
    device.configure(true,false,false);
    R::Signals sig{1,100,1,44,0,50};
    device.status(1000,sig);
    if(device.pose(1000).kind!=R::None)return false;
    sig.ac=0;
    device.status(2000,sig);
    if(device.pose(2000).kind!=R::Unplug)return false;
    sig.ac=1;
    device.status(5000,sig);
    if(device.pose(5000).kind!=R::Plug)return false;
    sig.ac=0;sig.battery=14;
    device.status(8000,sig);
    if(device.pose(8000).kind!=R::LowBattery)return false;
    sig.internet=0;
    device.status(12000,sig);
    device.status(13000,sig);
    if(device.pose(13000).kind!=R::None)return false;
    sig.internet=1;device.status(14000,sig);
    sig.internet=0;
    for(int i=15;i<=17;i++)device.status(i*1000,sig);
    if(device.pose(17000).kind!=R::Offline)return false;
    sig.internet=1;
    for(int i=18;i<=21;i++)device.status(i*1000,sig);
    if(device.pose(21000).kind!=R::Online)return false;
    sig.busy=85;
    for(int i=24;i<=28;i++)device.status(i*1000,sig);
    if(device.pose(28000).kind!=R::Moving)return false;
    sig.freePercent=4;
    device.status(32000,sig);
    if(device.pose(32000).kind!=R::FullDisk)return false;
    sig.gpuC=83;
    for(int i=33;i<=37;i++)device.status(i*1000,sig);
    if(device.pose(37000).kind!=R::Cooling)return false;
    device.status(700000,sig);
    if(device.pose(700000).kind!=R::None)return false;
    sig.gpuC=74;sig.busy=0;sig.battery=21;sig.freePercent=10;
    device.status(701000,sig);
    if(device.hot || device.moving || device.low || device.full)return false;
    device.configure(false,false,false);
    device.status(702000,{0,10,0,90,100,0});
    if(device.pose(702000).kind!=R::None)return false;
    // Frame digests lock each scene and palette to its reviewed pixel art.
    constexpr unsigned reference[][R::Count]={
        {0xd70fd40fu,0x848d8548u,0xf03c0bf1u,0xfc46319du,0xe71ef45du,0xe5c94804u,0x8a39d904u,0x5b9cb36eu,0x5383bf4au,
         0x5875531du,0xcf5d38e8u,0x759bed2bu,0x8b9bb02bu,0x71de541fu,0x87fa5152u,0xa764354du,0x77c27399u,0xfec9078du},
        {0x18c70b31u,0xb55916c0u,0xc2376a83u,0xec18f7fcu,0x7d872497u,0x10a9ea99u,0xbc409990u,0xeeca8d5du,0x8e24fcfau,
         0xa5a1daf6u,0x289097ccu,0xb49da9d5u,0x2d6fd254u,0xa73e252cu,0x69188638u,0x955bb9aeu,0xf1d5f781u,0x39ec752du},
        {0xf26ac7fau,0xce8a4cdcu,0x3bf6f60du,0x33e0d3ccu,0xe3a9bec5u,0x73dd020au,0xa64daf6au,0x109bc08bu,0x7fdff896u,
         0xc973048du,0x50c928b4u,0xa8cbd1c7u,0x4c2815b1u,0xde88c711u,0x5216b94cu,0xe4573debu,0xd6f00ad7u,0x3c786769u},
        {0xbc0e8d1eu,0x9c2f04d6u,0x81e1cd2bu,0x7fd6ed83u,0xf8081820u,0x6fe45725u,0xc9f0142au,0xef87e4a3u,0xfe555b6du,
         0xcafdad51u,0xcac6b861u,0x0f89768du,0x6007e2c8u,0x6532f4c2u,0x696be6a3u,0xcdb6b359u,0xd68480ccu,0x9bfacb94u}
    };
    static_assert(std::size(reference)==Placement::themeCount);
    int frames=0;
    FILE* stream=nullptr;
    if(exportFrames && fopen_s(&stream,"obj/reactions.bin","wb"))return false;
    for(int theme=0;theme<Placement::themeCount;theme++)for(int scene=0;scene<R::Count;scene++){
        unsigned hash=2166136261u;
        for(unsigned ms=0;ms<R::scenes[scene].duration;ms+=75){
            unsigned pixels[46*17]{};
            bool clipped=false;
            Companion::paint({Companion::Alert,Companion::Day,0,false,false},1,
                [&](int x,int y,unsigned c){
                    if(unsigned(x)>=46 || unsigned(y)>=17)clipped=true;
                    else pixels[y*46+x]=c;
                },{},pixel::themes[theme].palette,R::frame(R::Kind(scene),ms));
            if(clipped)return false;
            if(stream && theme==0 && scene>=R::RamSpill)fwrite(pixels,sizeof(pixels),1,stream);
            for(auto c:pixels){
                if(theme==3 && c!=pixel::graphite.spot && (c>>8)!=(c&0xffff))return false;
                hash=(hash^c)*16777619u;
            }
            ++frames;
        }
        if(hash!=reference[theme][scene]){
            printf("pixel mismatch theme=%d scene=%d hash=%x\n",theme,scene,hash);
            return false;
        }
    }
    if(stream)fclose(stream);
    printf("%d reactions and cooldowns, %d frames checked across %d themes\n",int(R::Count),frames,Placement::themeCount);
    return true;
}

#include "Companion.h"

int main(int argc,char** argv){
    if(argc>1 && !strcmp(argv[1],"--startup")){
        if(!testStartup())return 81;
        puts("Isolated startup toggle and conflicting path checks passed");
        return 0;
    }
    if(argc>1 && !strcmp(argv[1],"--media"))return mediaTest();
    if(!testReactions(argc>1 && !strcmp(argv[1],"--themes")))return 66;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(argc>1 && !strcmp(argv[1],"--companion"))return testCompanion();
    tray.view=Placement::Monitor; // Original chart geometry and renderer coverage.
    bool referenceFrames=argc>1 && !strcmp(argv[1],"--d2d-themes");
    if(referenceFrames && FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,card.factory.GetAddressOf())))return 97;
    if(argc>1 && !strcmp(argv[1],"--auto"))card.backend=D2D1_RENDER_TARGET_TYPE_DEFAULT;
    if(!card.init()) return 1;
    Interaction probe;
    int directions=0;
    for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++){
        if(!dx && !dy)continue;
        probe.clear();probe.move({100,100},100);
        probe.move({100+dx*7,100+dy*7},200);
        auto gaze=probe.pose(201);
        if(gaze.dx!=dx*2 || gaze.dy!=dy || probe.pose(810)!=Interaction::Gesture{})return 46;
        ++directions;
    }
    if(!probe.tap(900) || probe.tap(950) || !probe.tap(1050) ||
        probe.pose(1060).paw!=-1 || probe.pose(1320).paw)return 47;
    printf("directions=%d, alternating paws and return timing passed\n",directions);
    Companion cat;
    ULONGLONG time=1000;
    auto feed=[&](int count,float work,DWORD idle=0,float ram=50){
        for(int i=0;i<count;i++)cat.observe(time+=1000,12,idle,work,0,ram,0);
        return cat.mood;
    };
    if(feed(1,4)!=Companion::Alert || feed(2,24)!=Companion::Curious ||
       feed(3,55)!=Companion::Focus || feed(3,94)!=Companion::Hot ||
       feed(3,5)!=Companion::Proud || feed(5,5,64000)!=Companion::Drowsy ||
       feed(1,5,180000)!=Companion::Asleep || feed(1,5)!=Companion::Welcome ||
       feed(8,5,0,93)!=Companion::Hot)return 42;
    for(int mode=0;mode<4;mode++){
        int sky=0,face=0;
        Companion::paint({Companion::Alert,Companion::Day,0,false,false},mode,
            [&](int x,int,unsigned){if(mode==2 || x<14)sky++;else face++;});
        if(bool(sky)!=(mode==0||mode==2) || bool(face)!=(mode<=1))return 43;
    }
    printf("8 moods, 4 modes passed\n");
    for(int sky=0;sky<4;sky++)for(int mood=0;mood<Companion::Count;mood++){
        bool unexpected=false;
        int spots=0;
        Companion::paint({Companion::Mood(mood),Companion::Sky(sky),0,false,false},0,
            [&](int,int,unsigned c){
                if(c==pixel::graphite.spot)++spots;
                else if((c>>8)!=(c&0xffff))unexpected=true;
            },{},pixel::graphite);
        if(unexpected || (sky==Companion::Day && !spots))return 86;
    }
    RECT area{-2560,40,0,1400};
    int cases=0;
    HDC screen=GetDC(nullptr);
    for(bool compact:{false,true})for(int dpi:{96,120,144,168,192})for(int c=0;c<4;c++)
    for(int scale:Placement::sizes)for(int margin:Placement::margins){
        Placement p;p.view=Placement::Monitor;
        p.compact=compact;p.corner=c;p.scale=scale;p.margin=margin;
        auto r=p.bounds(area,dpi);
        int gap=MulDiv(margin,dpi,96);
        if(((c&1)?area.right-r.right:r.left-area.left)!=gap ||
           ((c&2)?area.bottom-r.bottom:r.top-area.top)!=gap ||
           r.right-r.left!=MulDiv((compact?34:40)*scale,dpi,96) ||
           r.bottom-r.top!=MulDiv((compact?29:39)*scale,dpi,96))return 24;
        float zoom=float(r.right-r.left)/p.designWidth();
        bool ready=card.type.prepare(screen,zoom);auto& ui=card.type;
        if(!ready || ui.value.cap<=ui.detail.cap)return 78;
        if(ui.label.width("VRAM")>=ui.px(Card::graphX-Card::labelX))return 79;
        if(ui.value.width("100")+ui.detail.width("%")+ui.px(2)>=ui.px(Card::valueLane-Card::inset))return 80;
        if(ui.detail.width("W 99.9 MB/s")>ui.px(p.designWidth()-Card::graphX-Card::valueLane))return 82;
        ++cases;
    }
    ReleaseDC(nullptr,screen);
    Placement cfg;cfg.view=Placement::Monitor;
    auto displays=cfg.displays();
    for(int command:{2,6,403,414,424,501,431,441,442,444,446,456,457})cfg.change(command,displays);
    cfg.opacity=73;cfg.catOpacity=1;cfg.seatOpacity=0;
    cfg.change(482,displays);
    wchar_t cwd[MAX_PATH]{};
    GetCurrentDirectoryW(MAX_PATH,cwd);
    auto fileName=std::wstring(cwd)+L"\\obj\\roundtrip.ini";
    cfg.save(fileName);
    Placement copy;
    copy.load(fileName);
    if(copy.gpuTemperature || copy.letterMode!=2 || copy.view!=Placement::Monitor)return 90;
    if(copy.pass || copy.pinned || copy.corner!=3 || copy.scale!=10 || copy.margin!=32 ||
       copy.opacity!=73 || copy.catOpacity!=1 || copy.seatOpacity!=0 ||
       copy.device!=displays[0].name || copy.theme!=1 || !copy.compact)return 26;
    WritePrivateProfileStringW(L"Window",L"Opacity",L"128",fileName.c_str());
    copy.load(fileName);if(copy.opacity!=82)return 152;
    cfg.change(432,displays);
    cfg.save(fileName);
    copy.load(fileName);
    if(copy.theme!=2 || copy.reactions || copy.sing)return 64;
    cfg.change(433,displays);
    cfg.save(fileName);
    copy.load(fileName);
    if(copy.theme!=3 || &pixel::themes[copy.theme].palette!=&pixel::graphite)return 83;
    for(int frame=-1;frame<8;frame++){
        auto icon=pixel::icon(frame,pixel::graphite);
        if(!icon)return 84;
        DestroyIcon(icon);
    }
    if(!copy.chart(0) || copy.chart(1) || !copy.chart(2) || copy.chart(3) || copy.designHeight()!=272)return 61;
    copy.updateRows(false,false,true);
    if(copy.designHeight()!=180)return 62;
    copy.change(7,displays);
    if(!copy.gpuTemperature || copy.letterMode!=1 || copy.view!=Placement::Mini ||
       copy.opacity!=82 || copy.catOpacity!=100 || copy.seatOpacity!=100)return 87;
    if(VramMeter::degrees(0)!=-1 || VramMeter::degrees(NAN)!=-1 || VramMeter::degrees(151)!=-1 ||
       VramMeter::degrees(44.2f)!=44 || VramMeter::degrees(99.6f)!=100)return 88;
    if(copy.theme!=0 || copy.compact || copy.rows!=2 || copy.compactCharts || !copy.reactions)return 56;
    Placement metricsCfg;metricsCfg.view=Placement::Monitor;
    metricsCfg.updateDisk(true,true);
    if(metricsCfg.designHeight()!=360 || metricsCfg.enabled(Placement::PeakCore))return 91;
    for(int id:{Placement::Gpu,Placement::Network,Placement::DiskRates,Placement::Commit})
        metricsCfg.change(600+id,displays);
    metricsCfg.save(fileName);copy.load(fileName);
    copy.updateRows(true,true,true);
    copy.updateDisk(true,true);
    if(copy.metrics!=metricsCfg.metrics || copy.designHeight()!=280 || copy.visibleRow(2) || !copy.visibleRow(4))return 92;
    for(int i=0;i<14;i++)if(copy.updateDisk(false))return 93;
    if(!copy.updateDisk(false) || copy.visibleRow(4) || !copy.updateDisk(true))return 94;
    char amount[16];
    Card::capacity(amount,24ull<<30);
    if(strcmp(amount,"24.0 GiB"))return 95;
    Card::capacity(amount,128ull<<30);
    if(strcmp(amount,"128 GiB"))return 96;
    if(metricsCfg.showAvailable || copy.showAvailable)return 98;
    Sampler memory;
    memory.totalRam=32ull<<30;
    memory.availableRam=20ull<<30;
    memory.vram.capacity=24137ull<<20;
    memory.vram.used=1399ull<<20;
    Card::capacity(amount,memory.vramBytes(copy.showAvailable));
    if(strcmp(amount,"1.4 GiB") || memory.ramBytes(copy.showAvailable)!=(12ull<<30))return 99;
    metricsCfg.change(621,displays);
    metricsCfg.save(fileName);copy.load(fileName);
    Card::capacity(amount,memory.vramBytes(copy.showAvailable));
    if(!copy.showAvailable || strcmp(amount,"22.2 GiB") || memory.ramBytes(copy.showAvailable)!=(20ull<<30))return 100;
    copy.change(620,displays);
    if(copy.showAvailable || copy.metrics!=metricsCfg.metrics)return 101;
    memory.vram.used=memory.vram.capacity+1;
    if(memory.vramBytes(true) || memory.vramBytes(false)!=memory.vram.capacity)return 102;
    char rate[32];
    if(strcmp(Card::formatRate(999900,true,rate),"MB/s") || strcmp(rate,"1.0"))return 57;
    if(strcmp(Card::formatRate(123400000,true,rate),"MB/s") || strcmp(rate,"123"))return 58;
    if(strcmp(Card::formatRate(0,false,rate),"KB/s") || strcmp(rate,"--"))return 59;
    if(!copy.pass || !copy.pinned || copy.scale!=6 || copy.margin!=16 || copy.corner!=1)return 27;
    printf("geometry=%d settings roundtrip passed\n",cases);
    PDH_FMT_COUNTERVALUE_ITEM_W metrics[4]{};
    wchar_t names[][64]={L"pid_1_luid_a_phys_0_eng_1_engtype_3D",L"pid_2_luid_a_phys_0_eng_1_engtype_3D",
                         L"pid_2_luid_b_phys_0_eng_1_engtype_3D",L"pid_2_luid_a_phys_0_eng_0_engtype_Copy"};
    for(int k=0;k<4;k++){metrics[k].szName=names[k];metrics[k].FmtValue.doubleValue=20+k;}
    if(GpuMeter::busiest(metrics,4)!=41 || GpuMeter::busiest(nullptr,0)!=-1)return 21;
    tray.sprites.refresh();
    for(int j=0;j<5;j++){
        for(int v=0;v<=(j==4?Sprites::Drive:Sprites::Stack);v++){
            tray.sprites.select(j,v);
            int painted=0;
            auto cb=[&](int,int,int,int,unsigned){painted++;};
            tray.sprites.paint(j,-1,0,0,cb);
            if(painted)return 22;
            tray.sprites.paint(j,45,0,0,cb);
            if((painted==0)!=(v==Sprites::Off))return 23;
        }
        tray.sprites.select(j,Sprites::defaults[j]);
    }
    for(int pct:{0,25,50,75,100}){
        tray.sprites.select(3,Sprites::Stack);
        int litPixels=0;
        tray.sprites.paint(3,float(pct),0,0x91a8c0,[&](int x,int y,int w,int h,unsigned c){
            if(x<0 || y<0 || x+w>16 || y+h>16)litPixels=-1000;
            if(h==2 && c==0x91a8c0)litPixels++;
        });
        if(litPixels!=pct*24/100)return 72;
        tray.sprites.select(3,Sprites::Matrix);
        int lit=0, cells=0;
        tray.sprites.paint(3,float(pct),0,0x91a8c0,[&](int,int,int,int,unsigned c){++cells;lit+=c==0x91a8c0;});
        if(cells!=36 || lit!=pct*36/100)return 41;
    }
    tray.sprites.select(3,Sprites::defaults[3]);
    bool preview=argc>1 && !strcmp(argv[1],"--faces");
    if(preview)tray.scale=5;
    auto initial=tray.current();
    int w=initial.right-initial.left,h=initial.bottom-initial.top;
    HWND win=CreateWindowExW(WS_EX_LAYERED,L"STATIC",L"WidgetTest",WS_POPUP,0,0,w,h,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    if(!win || !card.prepare(win)) return 2;
    bool load=argc>1 && !strcmp(argv[1],"--load");
    int seconds=load?10:(argc>1 && !strcmp(argv[1],"--minute"))?60:6;
    std::vector<std::thread> workers;
    ULONGLONG until=0;
    int running=0;
    for(int i=0;i<=seconds;i++){
        if(i) Sleep(1000);
        card.data.sample(i!=2);
        if(i==2 && card.data.gpuCelsius!=-1)return 89;
        if(i)printf("GPU temperature: %d C (-1 if absent or disabled) | ",card.data.gpuCelsius);
        if(i)printf("GPU %.2f%% VRAM %.2f%% (%.1f / %.1f MiB)\n",card.data.history[2].back(),card.data.history[3].back(),card.data.vram.used/1048576.,card.data.vram.capacity/1048576.);
        if(load && !i){
            until=GetTickCount64()+10000;
            for(unsigned k=0;k<std::thread::hardware_concurrency();k++) workers.emplace_back([until](){
                double val=1.0;
                while(GetTickCount64()<until){
                    for(int t=0;t<8192;t++) val=std::sqrt(val+1.0001);
                    volatile double result=val;
                    (void)result;
                }
            });
        }
        if(load && i){
            pace(win);
            printf("CPU %.1f%% | frame %u ms\n",card.data.history[0].back(),card.interval);
            if(card.interval) running++;
            card.frame=i%8;
        }
        card.render(win);
        if(!card.layer.bytes) return 3;
    }
    for(auto& worker:workers) worker.join();
    if(load && !running) return 15;
    if(card.data.count!=seconds || card.data.history[1].back()<=0) return 4;
    {
        const auto saved=card.data.history;
        card.data.history[2].back()=card.data.history[3].back()=-1;
        card.render(win);
        if(!card.layer.bytes || card.data.history[1]!=saved[1] || card.data.history[0]!=saved[0])return 44;
        card.data.history=saved;
        card.render(win);
        puts("Unavailable GPU and VRAM render passed");
    }
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO bi{};
    auto& b=bi.bmiHeader;
    b.biSize=sizeof(b); b.biWidth=w; b.biHeight=h; b.biPlanes=1; b.biBitCount=32;
    void* pixels=nullptr;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    if(!bmp) return 5;
    auto old=SelectObject(dc,bmp);
    card.print(win,dc);
    GdiFlush();
    BITMAPFILEHEADER fh{};
    fh.bfType=0x4d42; fh.bfOffBits=sizeof(fh)+sizeof(b); fh.bfSize=fh.bfOffBits+w*h*4;
    FILE* file=nullptr;
    if(fopen_s(&file,"obj/native.bmp","wb")) return 6;
    fwrite(&fh,sizeof(fh),1,file); fwrite(&b,sizeof(b),1,file);
    fwrite(pixels,4,w*h,file); fclose(file);
    if(preview){
        auto t=GetTickCount64();
        card.cat.demo=t;
        if(fopen_s(&file,"obj/poses.bin","wb"))return 44;
        fwrite(&w,4,1,file);fwrite(&h,4,1,file);
        for(int i=0;i<160;i++){
            card.render(win,t+100*i);
            if(!card.layer.bytes)return 45;
            fwrite(card.layer.bytes,4,w*(h*(Placement::header+1)/tray.designHeight()),file);
        }
        fclose(file);
        card.cat.demo=0;
        card.cat.activity.preview=t;
        if(fopen_s(&file,"obj/interaction.bin","wb"))return 48;
        fwrite(&w,4,1,file);fwrite(&h,4,1,file);
        for(int i=0;i<160;i++){
            card.render(win,t+50*i);
            if(!card.layer.bytes)return 49;
            fwrite(card.layer.bytes,4,w*(h*(Placement::header+1)/tray.designHeight()),file);
        }
        fclose(file);
        card.cat.activity.preview=0;
        tray.scale=6;
    }
    if(!load){
        tray.demoEnd=GetTickCount64()+10000;
        pace(win);
        if(!card.interval) return 16;
        for(int i=0;i<8;i++){
            events(win,WM_TIMER,3,0);
            if(card.frame!=unsigned((i+1)%8))return 17;
            HICON icon=pixel::icon(card.frame);
            if(!icon)return 18;
            DestroyIcon(icon);
            card.print(win,dc);
            GdiFlush();
            char path[64];
            sprintf_s(path,"obj/runner-%d.bmp",i);
            if(fopen_s(&file,path,"wb"))return 19;
            fwrite(&fh,sizeof(fh),1,file);fwrite(&b,sizeof(b),1,file);
            fwrite(pixels,4,w*h,file);fclose(file);
        }
        unsigned previous=5000;
        for(int t=5;t<=1000;t++){
            auto ms=Sprites::cadence(Sprites::Fan,t/10.f,false);
            if(!ms || ms>previous)return 38;
            previous=ms;
        }
        Card::Clock rotor;
        rotor.advance(0,2000);
        rotor.advance(1000,400);
        if(rotor.phase!=0)return 39;
        rotor.advance(1200,0);
        rotor.advance(5000,250);
        if(rotor.phase!=1)return 40;
        if(Sprites::cadence(Sprites::Fan,1,false)!=2000 ||
           Sprites::cadence(Sprites::Fan,3,false)!=667 ||
           Sprites::cadence(Sprites::Fan,5,false)!=400 ||
           Sprites::cadence(Sprites::Fan,10,false)!=250 ||
           Sprites::cadence(Sprites::Fan,90,false)!=50 ||
           Sprites::cadence(Sprites::Fan,0,false)!=0)return 33;
        auto start=GetTickCount64();
        const auto readings=card.data.history;
        for(auto& clock:card.clocks)clock={};
        for(int i=0;i<48;i++){
            card.render(win,start+i*50);
            if(!card.layer.bytes || card.clocks[3].phase!=unsigned(i/2) || card.clocks[2].phase!=unsigned(i) ||
                card.clocks[1].phase!=unsigned(i/3) || card.clocks[0].phase!=unsigned(i*2/3))return 34;
            if(argc>1 && !strcmp(argv[1],"--frames")){
                BitBlt(dc,0,0,w,h,card.layer.dc,0,0,SRCCOPY);
                GdiFlush();
                char path[64];sprintf_s(path,"obj/demo-%d.bmp",i);
                if(fopen_s(&file,path,"wb"))return 35;
                fwrite(&fh,sizeof(fh),1,file);fwrite(&b,sizeof(b),1,file);
                fwrite(pixels,4,w*h,file);fclose(file);
            }
        }
        if(readings!=card.data.history)return 36;
        card.advance(tray.demoEnd);
        if(card.clocks[2].period!=card.iconPeriod(2,false))return 37;
        printf("48 animation frames verified, samples unchanged\n");
        tray.demoEnd=0;KillTimer(win,3);card.interval=0;
    }
    bool ok=true;
    for(int level:{0,1,37,65,73,82,92,99,100}){
        tray.opacity=level;
        card.render(win);
        if(!card.layer.bytes) return 20;
        int bg=card.layer.bytes[w*20+w/2]>>24;
        int fg=card.layer.bytes[int(std::round(Placement::header*card.zoom))*w+w/2]>>24;
        if(card.layer.bytes[0] || card.layer.bytes[w/2] || card.layer.bytes[(h/2)*w+w-1] ||
           card.layer.bytes[(h-1)*w+w/2])return 133;
        printf("opacity %d bg %d fg %d\n",level,bg,fg);
        ok=ok && abs(bg-MulDiv(level,255,100))<=1 && fg==255;
    }
    SelectObject(dc,old); DeleteObject(bmp); DeleteDC(dc); DestroyWindow(win);
    printf("samples=%d cpu=%.1f ram=%.1f render=%d\n",card.data.count,card.data.history[0].back(),card.data.history[1].back(),int(ok));
    if(!ok) return 7;
    WNDCLASSW cls{};
    cls.hInstance=GetModuleHandle(nullptr); cls.lpszClassName=L"BytecatTest"; cls.lpfnWndProc=events;
    if(!RegisterClassW(&cls)) return 8;
    HWND test=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW,cls.lpszClassName,L"Test",WS_POPUP,0,0,w,h,nullptr,nullptr,cls.hInstance,nullptr);
    if(!test || !tray.info.hIcon) return 9;
    printf("tray added=%d hotkey registered=%d\n",tray.added,tray.shortcut);
    ShowWindow(test,SW_SHOWNOACTIVATE);
    printf("motion=%d typing=%d\n",card.cat.activity.tracking,card.cat.activity.keyboard);
    auto& input=card.cat.activity;
    input.enable(test,false,false,true,false);
    if(input.ticking)return 69;
    auto now=GetTickCount64();
    input.reactions.sample(now,12,600000);
    input.reactions.sample(now+1000,12,0);
    input.refresh(test,now+1000);
    if(!input.ticking || input.shownReaction.kind!=Reactions::Wave)return 70;
    input.refresh(test,now+5000);
    if(input.ticking)return 71;
    syncInteraction(test,true);
    for(int scene=0;scene<Reactions::Count;scene++){
        SendMessageW(test,WM_APP+4,scene+2,0);
        if(card.cat.reaction(GetTickCount64()).kind!=scene || card.cat.activity.ticking)return 67;
        card.render(test);
        card.cat.demo-=card.cat.demoDuration();
        SendMessageW(test,WM_TIMER,6,0);
        if(card.cat.demo || !card.cat.activity.ticking)return 68;
    }
    SendMessageW(test,WM_APP+4,2,0);
    ShowWindow(test,SW_HIDE);
    if(card.cat.demo || card.cat.activity.ticking || card.cat.activity.keyboard || card.cat.activity.tracking)return 50;
    ShowWindow(test,SW_SHOWNOACTIVATE);
    printf("Ctrl+Alt+P registered=%d\n",tray.passKey);
    if(SendMessageW(test,WM_MOUSEACTIVATE,0,0)!=MA_NOACTIVATE)return 28;
    if(tray.passKey){
        if(!(GetWindowLongPtrW(test,GWL_EXSTYLE)&WS_EX_TRANSPARENT))return 29;
        SendMessageW(test,WM_HOTKEY,2,0);
        if(GetWindowLongPtrW(test,GWL_EXSTYLE)&WS_EX_TRANSPARENT)return 30;
        SendMessageW(test,WM_HOTKEY,2,0);
        if(SendMessageW(test,WM_NCHITTEST,0,0)!=HTTRANSPARENT)return 31;
    }
    tray.updateRows(false,false,true);
    if(tray.rows!=2 || !tray.updateRows(true,false) || tray.rows!=3)return 51;
    if(!tray.updateRows(true,true) || tray.rows!=4)return 52;
    for(int i=0;i<14;i++)if(tray.updateRows(false,false))return 53;
    if(!tray.updateRows(false,false) || tray.rows!=2)return 54;
    const bool themes=referenceFrames || (argc>1 && !strcmp(argv[1],"--themes"));
    if(themes){
        card.data.count=60;
        card.data.connected=true;
        card.data.down=12700000;
        card.data.up=836000;
        card.cat.mood=Companion::Alert;
        card.cat.sky=Companion::Night;
        for(int n=0;n<60;n++){
            card.data.history[0][n]=float((n*11)%7+2+(n%13==0?15:0));
            card.data.history[1][n]=float(40+n/7);
            card.data.history[2][n]=float(20+(n*13)%19+(n>22 && n<39?37:0));
            card.data.history[3][n]=float(14+n/5);
        }
        card.data.history[0].back()=6;
        card.data.history[2].back()=36;
        card.data.gpuCelsius=45;
        card.data.totalRam=32ull<<30;
        card.data.availableRam=uint64_t(.52*card.data.totalRam);
        card.data.vram.capacity=24ull<<30;
        card.data.vram.used=6ull<<30;
        card.data.vramValue=25;
        card.data.disk.solid=true;
        card.data.disk.celsius=43;
        card.data.disk.read=12340000;
        card.data.disk.write=438000;
        card.data.history[4].back()=7;
        tray.opacity=82;
    }
    int layouts=0;
    for(int theme=0;theme<Placement::themeCount;theme++)for(int layout:{0,1,2})for(int rows:{2,3,4})for(int diskMode:{0,1,2}){
    tray.change(430+theme,displays);
    if(&card.palette()!=&pixel::themes[theme].palette)return 65;
    tray.compact=layout!=0;
    tray.compactCharts=layout==2?5:0;
    tray.updateRows(rows>=3,rows==4,true);
    tray.updateDisk(diskMode>0,true);
    if(tray.rates()!=(diskMode!=2))tray.change(600+Placement::DiskRates,displays);
    const int extra=layout==2?(rows==2?20:40):0;
    if(tray.rows!=rows || tray.designHeight()!=88+(tray.compact?36:56)*rows+extra+(diskMode==0?0:tray.compact?36:diskMode==1?48:56))return 55;
    for(int size:Placement::sizes){
        tray.scale=size;
        for(int c=0;c<4;c++){
            tray.corner=c;
            SendMessageW(test,Placement::recheck,0,0);
            card.render(test);
            RECT r{},goal=tray.current();
            GetWindowRect(test,&r);
            if(!card.layer.bytes || !EqualRect(&r,&goal) || card.layer.size.cx!=r.right-r.left || card.layer.size.cy!=r.bottom-r.top)return 32;
            ++layouts;
            if(themes && c==0 && rows==4 && diskMode==1){
                // Compare identical poses regardless of rendering speed or machine load.
                for(auto& clock:card.clocks)clock={};
                card.cat.blinkAt=card.cat.twitchAt=0;
                card.cat.activity.clear();
                card.render(test,30000);
                auto saveFrame=[&](const char* name){
                    if(fopen_s(&file,name,"wb"))return false;
                    auto dim=card.layer.size;
                    fwrite(&dim,sizeof(dim),1,file);
                    fwrite(card.layer.bytes,4,dim.cx*dim.cy,file);
                    return fclose(file)==0;
                };
                char path[80];
                sprintf_s(path,"obj/theme-%d-%d-%d.bin",theme,layout,size);
                if(!saveFrame(path))return 60;
                if(theme==3 && size==7){
                    card.cat.sky=Companion::Day;
                    card.render(test,30000);
                    sprintf_s(path,"obj/graphite-day-%d.bin",layout);
                    if(!saveFrame(path))return 85;
                    card.cat.sky=Companion::Night;
                }
                if(size==5){
                    const auto saved=card.data.history;
                    card.data.gpuCelsius=100;
                    for(auto& history:card.data.history)history.back()=100;
                    tray.opacity=65;
                    card.data.connected=false;
                    card.render(test,30000);
                    sprintf_s(path,"obj/limit-%d-%d.bin",theme,layout);
                    if(!saveFrame(path))return 63;
                    card.data.history=saved;
                    card.data.gpuCelsius=45;
                    card.data.connected=true;
                    tray.opacity=82;
                }
            }
        }
    }
    }
    printf("%d adaptive window layouts and counter recovery passed\n",layouts);
    if(tray.shortcut || tray.added){
        SendMessageW(test,WM_KEYDOWN,VK_ESCAPE,0);
        if(IsWindowVisible(test)) return 10;
        SendMessageW(test,WM_HOTKEY,Tray::key,0);
        if(!IsWindowVisible(test)) return 11;
        SendMessageW(test,Tray::callback,0,NIN_SELECT);
        if(!IsWindowVisible(test) || tray.view!=Placement::Mini)return 12;
        SendMessageW(test,WM_KEYDOWN,VK_ESCAPE,0);
        SendMessageW(test,Tray::reveal,0,0);
        if(!IsWindowVisible(test)) return 13;
    }
    DestroyWindow(test);
    return tray.added || tray.shortcut || tray.info.hIcon ? 14 : 0;
}
















