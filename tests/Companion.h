#pragma once

// Exercise the modeless panel using the isolated widget and preferences below.
static int testSettings(HWND widget){
    auto open=[&]{SendMessageW(widget,Tray::openSettings,0,0);return settings.window();};
    HWND panel=open();
    if(!panel || !IsWindowVisible(panel) || open()!=panel)return 140;
    auto control=[&](int id){return GetDlgItem(panel,id);};
    auto click=[&](int id){SendMessageW(control(id),BM_CLICK,0,0);};
    auto capture=[&](const wchar_t* path){
        RECT area{};GetClientRect(panel,&area);Layer shot;
        if(!shot.init(area) || !PrintWindow(panel,shot.dc,PW_CLIENTONLY))return false;
        GdiFlush();auto com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        bool ok=pet::encodePNG(path,shot);
        if(SUCCEEDED(com))CoUninitialize();return ok;
    };
    // Use only the temporary profile created by testCompanion, never the live cat.
    const auto original=household.cat;
    if(IsWindowVisible(control(Settings::Undo)))return 165;
    click(Settings::Regenerate);
    auto next=household.cat;
    if(next.seed==original.seed || next.name==original.name || next.look==original.look ||
       next.given || next.reunited || next.coffee || next.duet || next.met!=pet::today())return 166;
    if(!IsWindowVisible(control(Settings::Undo)) || tray.nickname!=next.name ||
       !wcsstr(tray.info.szTip,next.name.c_str()) || card.moves.cue!=pet::Moves::None || card.endings.remaining)return 167;
    if(!capture(L"obj/settings-regenerated.png"))return 168;
    SendMessageW(panel,WM_CLOSE,0,0);
    next.duet=1;
    if(!household.commit(next))return 169;
    pet::Profile reloaded;reloaded.load(tray.sprites.config);
    if(reloaded.cat!=next || reloaded.previous!=original)return 170;
    household=reloaded;panel=open();
    if(!IsWindowVisible(control(Settings::Undo)))return 171;
    click(Settings::Undo);
    reloaded.load(tray.sprites.config);
    if(reloaded.cat!=original || reloaded.previous || household.cat!=original ||
       tray.nickname!=original.name || IsWindowVisible(control(Settings::Undo)))return 172;
    auto locked=household;locked.protectedFile=true;
    if(locked.regenerate() || locked.cat!=original || locked.previous)return 173;
    if(locked.undoRegeneration() || !capture(L"obj/settings-restored.png"))return 174;
    puts("Regenerate, tray refresh, independent memories, persisted undo and protected file checks passed");
    auto slider=control(Settings::Opacity);
    auto position=[&]{return SendMessageW(slider,TBM_GETPOS,0,0);};
    auto press=[&](int vk){SendMessageW(slider,WM_KEYDOWN,vk,0);SendMessageW(slider,WM_KEYUP,vk,0);};
    if(!IsWindowVisible(slider) || position()!=100 || IsWindowVisible(control(Settings::Theme)))return 141;
    RECT rail{};GetClientRect(slider,&rail);
    auto middle=MAKELPARAM(rail.right/2,rail.bottom/2);
    SendMessageW(slider,WM_LBUTTONDOWN,MK_LBUTTON,middle);
    if(tray.catOpacity<=0 || tray.catOpacity>=100 || GetCapture()!=slider)return 153;
    SendMessageW(slider,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(-20,0));
    if(tray.catOpacity!=0 || position()!=0)return 154;
    SendMessageW(slider,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(rail.right+20,0));
    if(tray.catOpacity!=100)return 155;
    SendMessageW(slider,WM_LBUTTONUP,0,middle);
    int dragged=tray.catOpacity;Placement check;check.load(tray.sprites.config);
    if(check.catOpacity!=dragged || GetCapture()==slider)return 156;
    press(VK_RIGHT);if(tray.catOpacity!=dragged+1)return 157;
    press(VK_LEFT);if(tray.catOpacity!=dragged)return 158;
    press(VK_END);if(tray.catOpacity!=100)return 159;
    if(!capture(L"obj/settings-cat.png"))return 160;
    for(int i=0;i<backdrop::Count;i++){
        click(Settings::Background+i);check.load(tray.sprites.config);
        if(check.sceneBackground!=i || card.scene(GetTickCount64()).background!=i ||
           check.view!=Placement::Mini || household.cat!=original)return 175;
    }
    MSG arrow{};arrow.hwnd=control(Settings::Background+int(backdrop::CityLights));
    arrow.message=WM_KEYDOWN;arrow.wParam=VK_RIGHT;
    if(!settings.dispatch(arrow) || tray.sceneBackground!=backdrop::Lamplight)return 176;
    bool pinned=tray.pinned,monitorPass=tray.pass,compact=tray.compact;
    click(Settings::Top);click(Settings::Through);click(Settings::Follow);
    if(tray.pinned==pinned || !tray.roomPass || tray.pass!=monitorPass || tray.follow)return 142;
    click(Settings::Typing);click(Settings::Reactions);
    if(IsWindowEnabled(control(Settings::Letters)) || IsWindowEnabled(control(Settings::Music)))return 143;
    click(Settings::Typing);click(Settings::Reactions);
    if(!IsWindowEnabled(control(Settings::Letters)) || !IsWindowEnabled(control(Settings::Music)))return 144;
    click(Settings::Seat);if(tray.view!=Placement::WindowSeat || position()!=100)return 145;
    click(Settings::Background+int(backdrop::Stillwater));
    if(!capture(L"obj/settings-stillwater.png"))return 177;
    if(!tray.change(483,{}))return 184;
    tray.commit(widget);check.load(tray.sprites.config);
    auto pad=control(Settings::Pad);
    if(!IsWindowVisible(pad) || check.letterMode!=Interaction::typedMode)return 185;
    SetFocus(pad);
    for(auto ch:std::wstring(L"a7Z"))SendMessageW(pad,WM_CHAR,ch,0);
    auto& input=card.cat.activity;
    if(input.flights[0].glyph!='Z' || input.flights[1].glyph!='7' || input.flights[2].glyph!='a' || GetWindowTextLengthW(pad))return 186;
    if(!capture(L"obj/settings-typed.png"))return 187;
    SendMessageW(pad,WM_CHAR,0x754c,0);
    if(input.flights[0].glyph!=0x754c || GetWindowTextLengthW(pad))return 194;
    SendMessageW(pad,WM_CHAR,0xd83d,0);SendMessageW(pad,WM_CHAR,0xde42,0);
    if(input.flights[0].glyph!=0x1f642 || GetWindowTextLengthW(pad))return 195;
    SetFocus(slider);
    if(input.flights[0].glyph || input.shown.letters[0])return 188;
    tray.change(482,{});tray.commit(widget);
    if(IsWindowVisible(pad))return 189;
    puts("Typed pad focus, case, punctuation, persistence and clearing passed");
    press(VK_HOME);press(VK_RIGHT);if(tray.seatOpacity!=1)return 161;
    click(Settings::Stats);click(Settings::Compact);
    if(position()!=82 || tray.opacity!=82)return 162;
    press(VK_LEFT);if(tray.opacity!=81 || tray.seatOpacity!=1 || tray.catOpacity!=100)return 163;
    if(tray.view!=Placement::Monitor || !IsWindowVisible(control(Settings::Theme)) ||
       tray.compact==compact || !capture(L"obj/settings-monitor.png"))return 146;
    Placement saved;saved.load(tray.sprites.config);
    if(saved.pinned!=tray.pinned || saved.view!=tray.view || saved.compact!=tray.compact || saved.follow)return 147;
    SendMessageW(widget,Tray::callback,0,NIN_SELECT);
    if(tray.view!=Placement::Mini || !IsWindowVisible(slider) || position()!=100)return 148;
    saved.load(tray.sprites.config);
    if(saved.opacity!=81 || saved.seatOpacity!=1 || saved.catOpacity!=100)return 164;
    if(saved.sceneBackground!=backdrop::Stillwater || household.cat!=original)return 178;
    puts("Opacity drag, endpoints, keyboard steps and separate saved view values passed");
    MSG key{};key.hwnd=control(Settings::Cat);key.message=WM_KEYDOWN;key.wParam=VK_RIGHT;
    if(!settings.dispatch(key) || tray.view!=Placement::WindowSeat)return 151;
    key.wParam=VK_ESCAPE;
    if(!settings.dispatch(key) || settings.window())return 149;
    for(int i=0;i<4;i++){
        if(!open())return 150;
        SendMessageW(settings.window(),WM_CLOSE,0,0);
    }
    tray.change(7,{});tray.commit(widget);
    puts("Native Settings, live controls, disabled dependencies, view sync, persistence and reopen passed");
    return 0;
}

// Hold the coat and habit constant: each temperament must read differently
// from the motion alone, for either preferred paw and inside the Mini crop.
static bool testMoves(){
    using namespace pet;
    Moves moves;
    if(moves.opportunity(10000,0,123)!=Moves::None ||
       moves.opportunity(moves.quietAt,0,123)!=Moves::Quiet ||
       moves.opportunity(12999,10000,123)!=Moves::None || moves.opportunity(13000,10000,123)!=Moves::Pause ||
       moves.opportunity(15000,10000,123)!=Moves::None)return false;
    moves.begin(Moves::Pause,15000,123);
    if(moves.opportunity(19000,16000,123)!=Moves::None || moves.running(15000+Moves::duration))return false;
    moves.begin(Moves::Five,30000,123);
    int touch=-1;
    if(moves.pose(31019,touch).cue!=Moves::None || touch!=1019)return false;
    touch=-1;
    if(moves.pose(31020,touch).cue!=Moves::Five || touch!=-1 ||
       moves.pose(32820,touch).cue!=Moves::None || touch!=1020 || moves.running(33450))return false;
    moves.begin(Moves::PlainFive,30000,123);
    if(moves.pose(31020,touch).cue!=Moves::None || touch!=1020 || moves.running(31650))return false;
    for(unsigned paw:{0u,1u}){
        std::array<unsigned,12> signatures{};
        for(unsigned n=0;n<4;n++)for(int cue=0;cue<3;cue++){
            auto c=fromSeed(118,20251201);c.nature=n;c.paw=paw;
            Scene frame;frame.mini=true;Seat seat;
            unsigned digest=0;int changes=0;
            for(unsigned t=0;t<Moves::duration;t+=Moves::step){
                frame.move=Moves::Frame::preview(cue*Moves::slot+t);
                if(frame.move.cue!=cue || frame.move.tick!=int(t/Moves::step))return false;
                seat.paint(c,frame);
                unsigned hash=0;
                for(int y=0;y<Seat::H;y++)for(int x=0;x<Seat::W;x++){
                    auto pixel=seat.pixels[y][x];
                    if(pixel && (x<34 || x>=122 || y>=86))return false;
                    hash=hash*31+pixel;
                }
                if(hash!=digest)++changes;
                digest=hash;
                if(t==10*Moves::step)signatures[n*3+cue]=hash;
            }
            if(changes<5 || Moves::Frame::preview(cue*Moves::slot+Moves::duration).cue!=Moves::None)return false;
        }
        std::sort(signatures.begin(),signatures.end());
        if(std::adjacent_find(signatures.begin(),signatures.end())!=signatures.end())return false;
    }
    puts("12 distinct signature moves, both paws, 576 frames, Mini bounds, cooldowns and endings passed");
    return true;
}

static bool testMoveHandlers(HWND w){
    using namespace pet;
    auto before=household.cat;
    auto& cat=card.cat;
    SendMessageW(w,WM_APP+4,Companion::movesDemo,0);
    if(!cat.demo || cat.demoDuration()!=Moves::previewMs)return false;
    for(int cue=0;cue<3;cue++){
        auto t=cat.demo+cue*Moves::slot+750;
        if(card.scene(t).move.cue!=cue || card.scene(t).touch!=-1)return false;
        card.render(w,t);card.memories(w,t);
    }
    SendMessageW(w,WM_APP+4,0,0);
    if(cat.demo || household.cat!=before || card.endings.remaining || card.moves.cue!=Moves::None)return false;
    auto now=GetTickCount64();auto& r=cat.activity.reactions;
    cat.mood=Companion::Alert;
    r.tap(now);card.sampleMoves(w,now+3000);
    if(card.scene(now+3300).move.cue!=Moves::Pause)return false;
    cat.activity.tap(now+3500);
    if(card.scene(now+3550).move.cue!=Moves::None)return false;
    card.stopMove(w);cat.activity.clear();r.lastTap=0;
    auto quiet=card.moves.quietAt;
    cat.mood=Companion::Asleep;card.sampleMoves(w,quiet);
    if(card.moves.cue!=Moves::None)return false;
    cat.mood=Companion::Alert;card.sampleMoves(w,quiet);
    if(card.scene(quiet+750).move.cue!=Moves::Quiet)return false;
    r.pressure(quiet+800,95,0);
    if(card.scene(quiet+900).move.cue!=Moves::None || card.scene(quiet+900).reaction.kind!=Reactions::RamSpill)return false;
    tray.reactions=false;syncInteraction(w,true);
    if(card.moves.cue!=Moves::None)return false;
    r={};tray.reactions=true;syncInteraction(w,true);
    puts("Move preview, memory isolation, typing interruption, sleep, pressure and disabling passed");
    return household.cat==before;
}

// Exercise the actual window handlers without using the signed-in user's cat.
static int testCompanion(){
    using namespace pet;
    if(!testMoves())return 200;
    const auto fixture=fromSeed(5489,20251201);
    if(fixture.name!=L"Cloud" || fixture.look!=coat::Ginger || fixture.nature!=2)return 101;
    for(auto name:names)if(!*name || wcsspn(name,L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz ")!=wcslen(name))return 128;
    unsigned coatsSeen=0,naturesSeen=0;
    for(unsigned seed=0;seed<512;seed++){
        auto c=fromSeed(seed,20240229);Cat copy;
        if(c!=fromSeed(seed,20240229) || !Profile::decode(Profile::encode(c),copy) || c!=copy)return 102;
        if(c.look<1 || c.look>=coat::Count || c.nature>=4 || c.habit>=3 || c.paw>=2 || c.gift>=4)return 103;
        coatsSeen|=1u<<c.look;naturesSeen|=1u<<c.nature;
        Endings bag;int last=-1;
        for(int round=0;round<5;round++){
            int fav=0,quiet=0;
            for(int n=0;n<5;n++){
                int e=bag.next(c.habit);if(e==last)return 104;last=e;
                if(e==6)quiet++;else if(unsigned(e%3)==c.habit)fav++;
            }
            if(fav!=3 || quiet!=1)return 105;
        }
    }
    if(coatsSeen!=(1u<<coat::Count)-2 || naturesSeen!=15)return 106;
    Cat invalid;
    if(Profile::decode("BYTECAT-SEED/2\n0 20240101 0 0 0 0\n",invalid) ||
       Profile::decode("BYTECAT-SEED/1\n1 20230229 0 0 0 0\n",invalid) ||
       Profile::decode("BYTECAT-SEED/1\n1 20240301 0 1 0 0\n",invalid))return 107;
    puts("512 deterministic seeds, all coats and temperaments, validation and shuffled habits passed");
    Seat seat,transparent;Scene frame;frame.mini=true;
    transparent.paint(fixture,frame);
    for(int k=0;k<backdrop::Count;k++){
        frame.background=backdrop::Kind(k);
        for(int phase=Companion::Dawn;phase<=Companion::Night;phase++){
            frame.face.sky=Companion::Sky(phase);frame.mini=false;
            seat.paint(fixture,frame);
            for(auto& row:seat.pixels)for(auto pixel:row)if(pixel>>24!=255)return 182;
            frame.softEdges=true;seat.paint(fixture,frame);
            if(seat.pixels[0][78] || seat.pixels[45][0] || seat.pixels[45][155] || seat.pixels[91][78])return 196;
            for(int y=0;y<Seat::H;y++)for(int x=0;x<Seat::W;x++){
                unsigned p=seat.pixels[y][x],a=p>>24;
                if((p&255)>a || ((p>>8)&255)>a || ((p>>16)&255)>a)return 197;
                if(transparent.pixels[y][x] && p!=transparent.pixels[y][x])return 198;
            }
            frame.softEdges=false;seat.paint(fixture,frame);
            if((seat.pixels[45][0]>>24)!=255)return 199; // No fade in postcards.
            frame.mini=true;seat.paint(fixture,frame);
            if(memcmp(seat.pixels,transparent.pixels,sizeof(seat.pixels)))return 183;
        }
    }
    puts("Four backgrounds x four light phases, transparent cat unchanged");
    Layer fade;if(!fade.init({0,0,101,61}))return 190;
    fade.clear(0xffffff,81);auto middle=fade.bytes[30*101+50];fade.feather(20,10);
    if(fade.bytes[30*101+50]!=middle || fade.bytes[30*101] || fade.bytes[50] || fade.bytes[101*61-1])return 191;
    for(int i=1;i<20;i++){
        unsigned p=fade.bytes[30*101+i];
        if(p<fade.bytes[30*101+i-1] || p!=fade.bytes[30*101+100-i] || (p>>24)!=(p&255))return 192;
    }
    if(fade.bytes[5*101+10]>=fade.bytes[30*101+10])return 193;
    puts("Soft edge alpha, symmetry, center opacity and premultiplication passed");
    wchar_t base[MAX_PATH]{};GetCurrentDirectoryW(MAX_PATH,base);
    auto dir=std::wstring(base)+L"\\obj\\companion-"+std::to_wstring(GetCurrentProcessId());
    if(!CreateDirectoryW(dir.c_str(),nullptr))return 108;
    tray.sprites.config=dir+L"\\sprites.ini";
    // Simulate pre-PetView preferences, then an explicit choice in the new UI.
    const auto ini=tray.sprites.config.c_str();
    for(int mode:{0,1,2,3}){
        WritePrivateProfileStringW(L"Window",L"Companion",std::to_wstring(mode).c_str(),ini);
        Placement p;p.load(ini);
        if(p.companion!=mode || p.view!=(mode>=2?Placement::Monitor:Placement::Mini) ||
           (p.companionMode()>=2)!=(mode>=2))return 203;
    }
    for(int view:{Placement::Mini,Placement::WindowSeat}){
        WritePrivateProfileStringW(L"Window",L"PetView",std::to_wstring(view).c_str(),ini);
        Placement p;p.load(ini);
        if(p.view!=view || p.companion!=3 || p.companionMode()!=0)return 204;
    }
    WritePrivateProfileStringW(L"Window",L"PetView",nullptr,ini);
    WritePrivateProfileStringW(L"Window",L"Companion",nullptr,ini);
    puts("Legacy Sky Only / Off and explicit view migration passed");
    WritePrivateProfileStringW(L"Window",L"Compact",L"1",ini);
    tray.load(tray.sprites.config);household.load(tray.sprites.config);
    if(tray.sceneBackground!=backdrop::Lamplight)return 180;
    WritePrivateProfileStringW(L"Window",L"SeatBackground",L"100",tray.sprites.config.c_str());
    tray.load(tray.sprites.config);if(tray.sceneBackground!=backdrop::Lamplight)return 181;
    if(household.protectedFile || !card.init() || tray.view!=Placement::Mini || !tray.compact)return 109;
    tray.setNickname(household.cat.name);
    auto first=household.cat;Profile restored;restored.load(tray.sprites.config);
    if(restored.cat!=first || !first.valid())return 110;
    WNDCLASSW cls{};cls.lpfnWndProc=events;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"Bytecat.Seed.Test";
    if(!RegisterClassW(&cls))return 111;
    auto r=tray.current();auto w=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"Bytecat test",WS_POPUP,
        r.left,r.top,r.right-r.left,r.bottom-r.top,nullptr,nullptr,cls.hInstance,nullptr);
    if(!w)return 112;
    ShowWindow(w,SW_SHOWNOACTIVATE);
    if(!IsWindowVisible(w))ShowWindow(w,SW_SHOWNOACTIVATE);
    card.render(w);
    if(!card.layer.bytes || card.layer.bytes[0]!=0 || tray.transparent())return 113;
    if(!testMoveHandlers(w))return 201;
    SendMessageW(w,WM_LBUTTONUP,0,0);auto& c=household.cat;
    if(card.scene(card.moves.start+1300).move.cue!=Moves::Five)return 202;
    if(c.given!=today() || c.seed!=first.seed)return 114;
    if(!postcard(L"obj/postcard.png",c,tray.sceneBackground))return 115;
    auto mask=tray.metrics;
    SendMessageW(w,Tray::callback,0,NIN_SELECT);
    if(tray.view!=Placement::Monitor)return 116;
    SendMessageW(w,Tray::callback,0,NIN_KEYSELECT);
    if(tray.view!=Placement::Mini)return 117;
    for(auto mode:{Placement::WindowSeat,Placement::Monitor,Placement::Mini}){
        SendMessageW(w,pet::viewChanged,mode,0);card.render(w);
        Placement p;p.load(tray.sprites.config);
        if(p.view!=mode || p.metrics!=mask || !p.compact || c.seed!=first.seed || !card.layer.bytes)return 118;
    }
    SendMessageW(w,pet::viewChanged,Placement::Monitor,0);
    SendMessageW(w,WM_SYSCOMMAND,SC_MINIMIZE,0);
    if(tray.view!=Placement::Mini || !IsWindowVisible(w))return 119;
    SendMessageW(w,WM_APP+4,2+Reactions::Coffee,0);card.memories(w,GetTickCount64());
    if(c.coffee)return 120;
    SendMessageW(w,WM_APP+4,0,0);
    auto& rx=card.cat.activity.reactions;auto now=GetTickCount64();
    if(!rx.play(Reactions::Coffee,now))return 121;
    card.memories(w,now+1000);card.memories(w,now+2000);if(c.coffee!=1)return 122;
    if(!rx.play(Reactions::Coffee,now+5400000))return 123;
    card.memories(w,now+5401000);if(c.coffee!=2)return 124;
    auto older=c;older.given=20200101;
    if(!household.commit(older) || !c.reunionDue(today()))return 125;
    petCat(w);if(!c.reunited || c.reunionDue(today()))return 126;
    tray.change(7,{});tray.commit(w);restored.load(tray.sprites.config);
    if(restored.cat!=c || tray.view!=Placement::Mini || restored.cat.seed!=first.seed)return 127;
    int settingsResult=testSettings(w);if(settingsResult)return settingsResult;
    if(tray.sceneBackground!=backdrop::Lamplight)return 179;
    DestroyWindow(w);DeleteFileW(household.path.c_str());DeleteFileW(tray.sprites.config.c_str());RemoveDirectoryW(dir.c_str());
    puts("Transparent first launch, optional data, minimize, memories, PNG, reset and restart passed");return 0;
}
