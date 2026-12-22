// Offline media fixture. Use the actual widget renderer with a reproducible
// companion, scripted gestures and sample counters. No user profile, desktop
// capture, global input registration or instrumentation of the shipped app.
#include "../host/Main.cpp"
#include <filesystem>

static void sampleReadings(){
    tray.theme=3;tray.compact=true;tray.opacity=100;tray.rows=4;tray.diskAvailable=true;
    auto& data=card.data;
    data.count=60;data.disk.solid=true;data.disk.celsius=34;
    data.disk.read=579000;data.disk.write=1420000;
    data.totalRam=32ull<<30;data.availableRam=14ull<<30;
    data.connected=true;data.down=12300000;data.up=895000;data.gpuCelsius=47;
    data.vram.capacity=8ull<<30;data.vram.used=3ull<<30;
    constexpr float values[]={18,56.25f,7,37.5f,4};
    for(int i=0;i<5;++i)data.history[i].back()=values[i];
}

// Five 2.4-second shots at the native 75 ms animation cadence. The day cut
// and the switch to the performance panel are explicitly captioned in media.
static bool exportShot(int shot){
    tray.view=shot==2?Placement::WindowSeat:shot==3?Placement::Monitor:Placement::Mini;
    int width=tray.view==Placement::Mini?264:tray.view==Placement::Monitor?544:624;
    int height=MulDiv(tray.designHeight(),width,tray.designWidth());
    HWND w=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE,L"STATIC",L"Bytecat media fixture",WS_POPUP,
        0,0,width,height,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(!w)return false;
    card.reset();card.cat.activity.clear();card.cat.activity.setLetters(0);
    card.cat.activity.reactions={};card.cat.activity.reactions.configure(true,true,true);
    card.cat.mood=Companion::Alert;card.cat.sky=Companion::Sunset;
    card.day=shot<2?20260105:20260106;
    card.moves={};card.ending=6;
    constexpr ULONGLONG start=60000;
    for(int i=0;i<32;i++){
        const auto now=start+i*75;
        if(shot==0 && i<29 && i%2==0)card.cat.activity.tap(now);
        if(shot==1 && i==6){
            card.moves.begin(pet::Moves::Five,now,household.cat.seed);card.ending=int(household.cat.habit);
            household.cat.given=card.day;
        }
        if(shot==2 && i==0)card.cat.activity.reactions.play(Reactions::Wave,now);
        if(shot==3)household.cat.reunited=1;
        if(shot==4){
            if(i==3)card.cat.blinkAt=now;
            if(i==12)card.cat.mood=Companion::Proud;
            if(i==29)card.cat.mood=Companion::Alert;
        }
        card.render(w,now);
        if(!card.layer.bytes)return false;
        char path[80];sprintf_s(path,"obj/Launch/%03d.bin",shot*32+i);
        FILE* file=nullptr;if(fopen_s(&file,path,"wb"))return false;
        const size_t count=size_t(width)*height;
        bool ok=fwrite(&card.layer.size,sizeof(SIZE),1,file)==1 && fwrite(card.layer.bytes,4,count,file)==count;
        if(fclose(file)!=0 || !ok)return false;
    }
    DestroyWindow(w);return true;
}

int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(!card.init())return 1;
    std::filesystem::create_directories(L"obj/Launch");
    // Fixed seed: Coal, a playful ginger-and-white cat whose keepsake is a star.
    household.cat=pet::fromSeed(598,20260105);
    auto& cat=household.cat;
    if(!cat.valid() || cat.look!=coat::GingerWhite || cat.nature!=pet::Nature::Playful || cat.gift!=3)return 2;
    sampleReadings();
    for(int shot=0;shot<5;shot++)if(!exportShot(shot))return 3;
    return 0;
}
