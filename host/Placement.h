#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include <shellscalingapi.h>
#include "Pixel.h"
#include "CatCoat.h"
#include "Backdrop.h"

struct Placement {
    static constexpr UINT recheck=WM_APP+6;
    // Bits are persisted. Keep metric IDs stable even when a GPU row disappears.
    enum Metric { Cpu, Ram, Gpu, Vram, Disk, Network, RamAmount, VramAmount, DiskTemp,
                  DiskRates, Battery, Space, Latency, PeakCore, Commit, MetricCount };
    static constexpr int all=(1<<MetricCount)-1;
    int metrics=all & ~(1<<PeakCore) & ~(1<<Commit);
    bool enabled(int id)const{return (metrics & (1<<id))!=0;}
    int rows=4;
    bool diskAvailable=false;
    int diskMisses=15;
    bool visibleRow(int j)const{return enabled(j) && (j==Disk?diskAvailable:j<rows);}
    bool updateDisk(bool valid,bool initial=false){
        diskMisses=valid?0:initial?15:std::min(15,diskMisses+1);
        bool before=diskAvailable;
        diskAvailable=diskMisses<15;
        return before!=diskAvailable;
    }
    bool rates()const{return enabled(DiskRates);}
    int footerHeight()const{return enabled(Network)?footer:8;}
    int gpuMisses=0, vramMisses=0;
    bool compact=false;
    int theme=0;
    backdrop::Kind sceneBackground=backdrop::Lamplight;
    static constexpr int themeCount=int(std::size(pixel::themes));
    static constexpr int header=48,footer=40;
    int compactCharts=0;
    bool gpuTemperature=true;
    bool showAvailable=false;
    enum View { Monitor,WindowSeat,Mini };
    int view=Mini;
    int toggleData()const{return view==Monitor?Mini:Monitor;}
    bool roomPass=false;
    bool& clickThrough(){return view==Monitor?pass:roomPass;}
    int companionMode()const{return view==Monitor?companion:0;}
    int designWidth() const {return view==WindowSeat?312:view==Mini?144:compact?272:320;}
    bool chart(int index) const {return !compact || (compactCharts & (1<<index));}
    int rowHeight(int index) const {return index==Disk && rates()?(compact?36:48):chart(index)?56:36;}
    int designHeight() const {
        if(view!=Monitor)return view==WindowSeat?184:141;
        int h=header+footerHeight();
        for(int j=0;j<=Disk;j++)if(visibleRow(j))h+=rowHeight(j);
        return h;
    }
    bool updateRows(bool gpu,bool vram,bool initial=false){
        // Allow a driver restart without moving the widget on every missed sample.
        auto visible=[&](bool valid,int& misses){
            misses=valid?0:initial?15:std::min(15,misses+1);
            return misses<15;
        };
        bool showGpu=visible(gpu,gpuMisses);
        bool showVram=visible(vram,vramMisses);
        int previous=rows;
        rows=showGpu?(showVram?4:3):2;
        return rows!=previous;
    }
    static constexpr int sizes[]={5,6,7,8,10,12}; // eighths of the design size
    static constexpr int margins[]={0,8,16,24,32};
    int companion=0, corner=1, scale=6, margin=16;
    // Keep the original monitor background key and independent scene values.
    int opacity=82,catOpacity=100,seatOpacity=100;
    int& currentOpacity(){return view==Monitor?opacity:view==Mini?catOpacity:seatOpacity;}
    void saveOpacity(const std::wstring& path)const{
        if(path.empty())return;
        auto write=[&](const wchar_t* key,int percent){
            WritePrivateProfileStringW(L"Window",key,std::to_wstring(percent).c_str(),path.c_str());
        };
        write(L"Opacity",opacity);write(L"CatOpacity",catOpacity);write(L"SeatOpacity",seatOpacity);
    }
    int letterMode=1; // Off / Random bursts / Random / Typed here
    bool pinned=true, pass=true, follow=true, typing=true, reactions=true, sing=true;
    std::wstring device; // Empty follows the primary display.

    struct Display { std::wstring name; RECT work; UINT dpi; bool primary; };
    static BOOL CALLBACK collect(HMONITOR monitor,HDC,LPRECT,LPARAM context){
        MONITORINFOEXW mi{};
        mi.cbSize=sizeof(mi);
        if(GetMonitorInfoW(monitor,&mi)){
            UINT x=96,y=96;
            if(FAILED(GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&x,&y)))x=GetDpiForSystem();
            reinterpret_cast<std::vector<Display>*>(context)->push_back(
                {mi.szDevice,mi.rcWork,x,(mi.dwFlags&MONITORINFOF_PRIMARY)!=0});
        }
        return TRUE;
    }
    static std::vector<Display> displays(){
        std::vector<Display> list;
        EnumDisplayMonitors(nullptr,nullptr,collect,reinterpret_cast<LPARAM>(&list));
        if(list.empty()){
            RECT work{};
            SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
            list.push_back({L"",work,GetDpiForSystem(),true});
        }
        return list;
    }
    RECT bounds(RECT work,UINT dpi) const {
        const LONG width=work.right-work.left,height=work.bottom-work.top;
        const int factor=int(dpi)*scale;
        LONG w=MulDiv(designWidth(),factor,96*8),h=MulDiv(designHeight(),factor,96*8);
        if(w>width || h>height){
            double fit=std::min(double(width)/w,double(height)/h);
            w=std::max(1L,LONG(w*fit)); h=std::max(1L,LONG(h*fit));
        }
        const LONG pad=MulDiv(margin,dpi,96);
        const LONG dx=std::min(pad,(width-w)/2),dy=std::min(pad,(height-h)/2);
        LONG x=(corner&1)?work.right-dx-w:work.left+dx;
        LONG y=(corner&2)?work.bottom-dy-h:work.top+dy;
        return {x,y,x+w,y+h};
    }
    RECT current() const {
        auto list=displays();
        auto selected=&list.front();
        for(auto& d:list){
            if(d.primary)selected=&d;
            if(!device.empty() && d.name==device){selected=&d;break;}
        }
        return bounds(selected->work,selected->dpi);
    }
    void load(const std::wstring& path){
        if(path.empty())return;
        auto read=[&](const wchar_t* key,int def){
            return int(GetPrivateProfileIntW(L"Window",key,def,path.c_str()));
        };
        auto valid=[](int v,const auto& options,int def){
            for(auto opt:options)if(opt==v)return v;
            return def;
        };
        companion=valid(read(L"Companion",0),std::array{0,1,2,3},0);
        // Older builds had no PetView. Keep Sky Only / Off in Monitor so an
        // upgrade does not silently resume pointer, keyboard or media reactions.
        const int fallbackView=companion>=2?Monitor:Mini;
        view=valid(read(L"PetView",fallbackView),std::array{0,1,2},fallbackView);
        roomPass=read(L"PetThrough",0)==1;
        corner=valid(read(L"Corner",1),std::array{0,1,2,3},1);
        scale=valid(read(L"ScaleEighths",6),sizes,6);
        margin=valid(read(L"Margin",16),margins,16);
        auto percent=[&](const wchar_t* key,int fallback){
            int v=read(key,fallback);return v>=0 && v<=100?v:fallback;
        };
        opacity=percent(L"Opacity",82);
        catOpacity=percent(L"CatOpacity",100);
        seatOpacity=percent(L"SeatOpacity",100);
        int sceneId=read(L"SeatBackground",backdrop::Lamplight);
        sceneBackground=sceneId>=0 && sceneId<backdrop::Count?backdrop::Kind(sceneId):backdrop::Lamplight;
        theme=read(L"Theme",0);
        if(theme<0 || theme>=themeCount)theme=0;
        compact=read(L"Compact",0)==1;
        compactCharts=read(L"CompactCharts",0)&31;
        metrics=read(L"Metrics",Placement{}.metrics)&all;
        showAvailable=read(L"ShowAvailableMemory",0)==1;
        gpuTemperature=read(L"GpuTemperature",1)!=0;
        follow=read(L"FollowMouse",1)!=0;
        typing=read(L"Typing",1)!=0;
        letterMode=valid(read(L"FlyingLetters",1),std::array{0,1,2,3},1);
        reactions=read(L"Reactions",1)!=0;
        sing=read(L"Sing",1)!=0;
        pinned=read(L"Pinned",1)!=0;
        pass=read(L"ClickThrough",1)!=0;
        wchar_t name[CCHDEVICENAME]{};
        GetPrivateProfileStringW(L"Window",L"Display",L"",name,CCHDEVICENAME,path.c_str());
        device=name;
    }
    void save(const std::wstring& path) const {
        if(path.empty())return;
        auto write=[&](const wchar_t* key,int v){
            WritePrivateProfileStringW(L"Window",key,std::to_wstring(v).c_str(),path.c_str());
        };
        write(L"FollowMouse",follow);write(L"Typing",typing);
        write(L"FlyingLetters",letterMode);
        write(L"Reactions",reactions);
        write(L"Sing",sing);
        write(L"PetView",view);write(L"PetThrough",roomPass);
        write(L"Companion",companion);
        write(L"Theme",theme);write(L"SeatBackground",sceneBackground);
        write(L"Compact",compact);
        write(L"CompactCharts",compactCharts);
        write(L"Metrics",metrics);
        write(L"ShowAvailableMemory",showAvailable);
        write(L"GpuTemperature",gpuTemperature);
        write(L"Corner",corner);write(L"ScaleEighths",scale);write(L"Margin",margin);
        saveOpacity(path);write(L"Pinned",pinned);write(L"ClickThrough",pass);
        WritePrivateProfileStringW(L"Window",L"Display",device.c_str(),path.c_str());
    }

    void options(HMENU root,const std::vector<Display>& list) const {
        auto submenu=[&](const wchar_t* title){
            HMENU m=CreatePopupMenu();
            if(m)AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(m),title);
            return m;
        };
        auto item=[](HMENU m,int id,const wchar_t* label,bool active){
            if(m)AppendMenuW(m,active?MF_CHECKED:MF_STRING,id,label);
        };
        if(view==Monitor)monitorOptions(submenu,item);
        auto m=submenu(L"Position");
        constexpr const wchar_t* names[]={L"Top Left",L"Top Right",L"Bottom Left",L"Bottom Right"};
        for(int i=0;i<4;i++)item(m,400+i,names[i],corner==i);
        m=submenu(L"Display");
        item(m,500,L"Follow Primary Display",device.empty());
        bool found=device.empty();
        int id=501;
        for(auto& d:list){
            auto label=d.name+L"   "+std::to_wstring(MulDiv(100,d.dpi,96))+L"%";
            if(d.primary)label+=L"  (Primary)";
            item(m,id++,label.c_str(),device==d.name);
            found|=device==d.name;
        }
        if(!found && m)AppendMenuW(m,MF_GRAYED,0,L"Display disconnected. Using primary display.");
        m=submenu(L"Widget Size");
        constexpr const wchar_t* labels[]={L"XS    62.5%",L"S      75%",L"M     87.5%",L"L      100%",L"XL    125%",L"XXL  150%"};
        for(int i=0;i<6;i++)item(m,410+i,labels[i],scale==sizes[i]);
        m=submenu(L"Screen Margin");
        for(int i=0;i<5;i++)item(m,420+i,(std::to_wstring(margins[i])+L" DIP").c_str(),margin==margins[i]);
    }
    void monitorOptions(auto& submenu,auto& item)const{
        auto m=submenu(L"Theme");
        for(int i=0;i<themeCount;i++)item(m,430+i,pixel::themes[i].name,theme==i);
        m=submenu(L"Layout");
        item(m,440,L"Standard",!compact);
        item(m,441,L"Compact",compact);
        if(compact && m){
            AppendMenuW(m,MF_SEPARATOR,0,nullptr);
            constexpr const wchar_t* charts[]={L"CPU Chart",L"RAM Chart",L"GPU Chart",L"VRAM Chart",L"Disk Chart"};
            for(int i=0;i<=Disk;i++)if(visibleRow(i) && !(i==Disk && rates()))item(m,i==Disk?447:442+i,charts[i],chart(i));
        }
        if(m && rows>=3){
            AppendMenuW(m,MF_SEPARATOR,0,nullptr);
            item(m,446,L"GPU Temperature",gpuTemperature);
        }
        m=submenu(L"Metrics");
        constexpr const wchar_t* metricsText[]={L"CPU",L"RAM",L"GPU",L"VRAM",L"System Disk",L"Network",
            L"RAM Amount",L"VRAM Amount",L"Disk Temperature",L"Disk Read / Write Rates",
            L"Battery and Power",L"Disk Free Space",L"Disk Latency",L"Busiest Logical Processor",L"Committed Memory"};
        static_assert(std::size(metricsText)==MetricCount);
        for(int i=0;i<MetricCount;i++){
            if(m && (i==RamAmount || i==Battery || i==PeakCore))AppendMenuW(m,MF_SEPARATOR,0,nullptr);
            item(m,600+i,metricsText[i],enabled(i));
            if(m && i==VramAmount){
                if(auto mode=CreatePopupMenu()){
                    AppendMenuW(mode,MF_STRING,620,L"Used");
                    AppendMenuW(mode,MF_STRING,621,L"Available");
                    CheckMenuRadioItem(mode,620,621,showAvailable?621:620,MF_BYCOMMAND);
                    AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(mode),L"Memory Display");
                }
            }
        }
    }
    bool change(int id,const std::vector<Display>& list){
        if(id==2)pinned=!pinned;
        else if(id>=450 && id<=453)companion=id-450;
        else if(id==454)follow=!follow;
        else if(id==455)typing=!typing;
        else if(id==456)reactions=!reactions;
        else if(id==457)sing=!sing;
        else if(id>=480 && id<=483)letterMode=id-480;
        else if(id==6)clickThrough()=!clickThrough();
        else if(id==7){
            Placement defaults;
            defaults.rows=rows;
            defaults.diskAvailable=diskAvailable;
            defaults.diskMisses=diskMisses;
            defaults.gpuMisses=gpuMisses;
            defaults.vramMisses=vramMisses;
            *this=defaults;
        }
        else if(id>=430 && id<430+themeCount)theme=id-430;
        else if(id==440 || id==441)compact=id==441;
        else if(id>=442 && id<446)compactCharts^=1<<(id-442);
        else if(id==446)gpuTemperature=!gpuTemperature;
        else if(id==447)compactCharts^=1<<Disk;
        else if(id==620 || id==621)showAvailable=id==621;
        else if(id>=600 && id<600+MetricCount)metrics^=1<<(id-600);
        else if(id>=400 && id<404)corner=id-400;
        else if(id>=410 && id<416)scale=sizes[id-410];
        else if(id>=420 && id<425)margin=margins[id-420];
        else if(id==500)device.clear();
        else if(id>=501 && id<600 && size_t(id-501)<list.size())device=list[id-501].name;
        else if(id==3){device.clear();corner=1;}
        else return false;
        return true;
    }
};




