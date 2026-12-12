#include "../host/Main.cpp"
#include <cstdio>
#include <thread>
#include <vector>
#include <cmath>

int main(int argc,char** argv){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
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
    RECT area{-2560,40,0,1400};
    int cases=0;
    for(int dpi:{96,120,144,168,192})for(int c=0;c<4;c++)
    for(int scale:Placement::sizes)for(int margin:Placement::margins){
        Placement p;
        p.corner=c;p.scale=scale;p.margin=margin;
        auto r=p.bounds(area,dpi);
        int gap=MulDiv(margin,dpi,96);
        if(((c&1)?area.right-r.right:r.left-area.left)!=gap ||
           ((c&2)?area.bottom-r.bottom:r.top-area.top)!=gap ||
           r.right-r.left!=MulDiv(40*scale,dpi,96) ||
           r.bottom-r.top!=MulDiv(38*scale,dpi,96))return 24;
        ++cases;
    }
    Placement cfg;
    auto displays=cfg.displays();
    for(int command:{2,6,185,403,414,424,192,501})cfg.change(command,displays);
    wchar_t cwd[MAX_PATH]{};
    GetCurrentDirectoryW(MAX_PATH,cwd);
    auto fileName=std::wstring(cwd)+L"\\obj\\roundtrip.ini";
    cfg.save(fileName);
    Placement copy;
    copy.load(fileName);
    if(copy.pass || copy.pinned || copy.corner!=3 || copy.scale!=10 || copy.margin!=32 ||
       copy.opacity!=92 || copy.device!=displays[0].name)return 26;
    copy.change(7,displays);
    if(!copy.pass || !copy.pinned || copy.scale!=6 || copy.margin!=16 || copy.corner!=1)return 27;
    printf("geometry=%d settings roundtrip passed\n",cases);
    PDH_FMT_COUNTERVALUE_ITEM_W metrics[4]{};
    wchar_t names[][64]={L"pid_1_luid_a_phys_0_eng_1_engtype_3D",L"pid_2_luid_a_phys_0_eng_1_engtype_3D",
                         L"pid_2_luid_b_phys_0_eng_1_engtype_3D",L"pid_2_luid_a_phys_0_eng_0_engtype_Copy"};
    for(int k=0;k<4;k++){metrics[k].szName=names[k];metrics[k].FmtValue.doubleValue=20+k;}
    if(GpuMeter::busiest(metrics,4)!=41 || GpuMeter::busiest(nullptr,0)!=-1)return 21;
    tray.sprites.refresh();
    for(int j=0;j<4;j++){
        for(int v=0;v<=Sprites::Matrix;v++){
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
        int lit=0, cells=0;
        tray.sprites.paint(3,float(pct),0,0x91a8c0,[&](int,int,int,int,unsigned c){++cells;lit+=c==0x91a8c0;});
        if(cells!=36 || lit!=pct*36/100)return 41;
    }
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
        card.data.sample();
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
        if(!card.target) return 3;
    }
    for(auto& worker:workers) worker.join();
    if(load && !running) return 15;
    if(card.data.count!=seconds || card.data.history[1].back()<=0) return 4;
    {
        const auto saved=card.data.history;
        card.data.history[2].back()=card.data.history[3].back()=-1;
        card.render(win);
        if(!card.target || card.data.history[1]!=saved[1] || card.data.history[0]!=saved[0])return 44;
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
            if(!card.target)return 45;
            fwrite(card.layer.bytes,4,w*(h*41/304),file);
        }
        fclose(file);
        card.cat.demo=0;
        card.cat.activity.preview=t;
        if(fopen_s(&file,"obj/interaction.bin","wb"))return 48;
        fwrite(&w,4,1,file);fwrite(&h,4,1,file);
        for(int i=0;i<160;i++){
            card.render(win,t+50*i);
            if(!card.target)return 49;
            fwrite(card.layer.bytes,4,w*(h*41/304),file);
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
            if(!card.target || card.clocks[3].phase!=unsigned(i/2) || card.clocks[2].phase!=unsigned(i) ||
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
    for(int level:{65,82,92,100}){
        tray.opacity=level;
        card.render(win);
        if(!card.target) return 20;
        int bg=card.layer.bytes[w*20+w/2]>>24,fg=card.layer.bytes[0]>>24;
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
    ShowWindow(test,SW_HIDE);
    if(card.cat.activity.keyboard || card.cat.activity.tracking)return 50;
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
    for(int rows:{2,3,4}){
    tray.updateRows(rows>=3,rows==4,true);
    if(tray.rows!=rows || tray.designHeight()!=192+56*(rows-2))return 55;
    for(int size:Placement::sizes){
        tray.scale=size;
        for(int c=0;c<4;c++){
            tray.corner=c;
            SendMessageW(test,Placement::recheck,0,0);
            card.render(test);
            RECT r{},goal=tray.current();
            GetWindowRect(test,&r);
            if(!card.target || !EqualRect(&r,&goal) || card.layer.size.cx!=r.right-r.left || card.layer.size.cy!=r.bottom-r.top)return 32;
        }
    }
    }
    printf("72 adaptive window layouts and counter recovery passed\n");
    if(tray.shortcut || tray.added){
        SendMessageW(test,WM_KEYDOWN,VK_ESCAPE,0);
        if(IsWindowVisible(test)) return 10;
        SendMessageW(test,WM_HOTKEY,Tray::key,0);
        if(!IsWindowVisible(test)) return 11;
        SendMessageW(test,Tray::callback,0,NIN_SELECT);
        if(IsWindowVisible(test)) return 12;
        SendMessageW(test,Tray::reveal,0,0);
        if(!IsWindowVisible(test)) return 13;
    }
    DestroyWindow(test);
    return tray.added || tray.shortcut || tray.info.hIcon ? 14 : 0;
}
















