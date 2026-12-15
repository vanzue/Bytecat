#include "Placement.h"
#pragma once
#include "Sprites.h"
#include "Reactions.h"
#include "Startup.h"
struct Tray : Placement {
    Sprites sprites;
    static constexpr UINT callback=WM_APP+1, reveal=WM_APP+2;
    static constexpr int key=1;
    UINT restart=RegisterWindowMessageW(L"TaskbarCreated");
    NOTIFYICONDATAW info{};
    bool added=false, shortcut=false, modern=false;

    int lastFrame=-1;
    bool passKey=false;
    bool transparent() const {return pass && (added || passKey);}
    void input(HWND w) const {
        auto style=GetWindowLongPtrW(w,GWL_EXSTYLE);
        auto next=style|WS_EX_NOACTIVATE;
        if(transparent())next|=WS_EX_TRANSPARENT;
        else next&=~LONG_PTR(WS_EX_TRANSPARENT);
        if(style!=next)SetWindowLongPtrW(w,GWL_EXSTYLE,next);
    }
    void commit(HWND w){
        save(sprites.config);
        animate(lastFrame);
        input(w);
        SendMessageW(w,recheck,0,0);
    }
    ULONGLONG demoEnd=0;
    int iconTheme=-1;
    HICON trayIcon(int frame)const{
        const auto& palette=pixel::themes[theme].palette;
        return pixel::icon(frame,palette.spot?palette:pixel::terminal);
    }
    void animate(int frame){
        if(!added || (frame==lastFrame && theme==iconTheme))return;
        HICON next=trayIcon(frame);
        if(!next) return;
        NOTIFYICONDATAW update=info;
        update.uFlags=NIF_ICON;
        update.hIcon=next;
        if(Shell_NotifyIconW(NIM_MODIFY,&update)){
            DestroyIcon(info.hIcon);
            info.hIcon=next;
            lastFrame=frame;
            iconTheme=theme;
        } else DestroyIcon(next);
    }
    bool attach(HWND w){
        info.cbSize=sizeof(info);
        info.hWnd=w;
        info.uID=1;
        info.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP|NIF_SHOWTIP;
        info.uCallbackMessage=callback;
        if(!info.hIcon || iconTheme!=theme){
            if(info.hIcon)DestroyIcon(info.hIcon);
            info.hIcon=trayIcon(lastFrame);
            iconTheme=theme;
        }
        wcscpy_s(info.szTip,shortcut?L"Bytecat · Show or hide (Ctrl+Alt+W)":L"Bytecat · Click to show or hide (shortcut unavailable)");
        added=info.hIcon && FindWindowW(L"Shell_TrayWnd",nullptr) && Shell_NotifyIconW(NIM_ADD,&info);
        if(added){
            info.uVersion=NOTIFYICON_VERSION_4;
            modern=Shell_NotifyIconW(NIM_SETVERSION,&info)!=FALSE;
            KillTimer(w,2);
        } else SetTimer(w,2,10000,nullptr);
        input(w);
        return added;
    }
    void start(HWND w){
        passKey=RegisterHotKey(w,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'P')!=FALSE;
        shortcut=RegisterHotKey(w,key,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,'W')!=FALSE;
        attach(w);
    }
    void stop(HWND w){
        KillTimer(w,2);
        if(passKey)UnregisterHotKey(w,2);
        passKey=false;
        if(shortcut) UnregisterHotKey(w,key);
        if(added) Shell_NotifyIconW(NIM_DELETE,&info);
        if(info.hIcon) DestroyIcon(info.hIcon);
        info={}; added=shortcut=false;
    }
    void show(HWND w){
        SendMessageW(w,recheck,0,0);
        ShowWindow(w,SW_SHOWNOACTIVATE);
        InvalidateRect(w,nullptr,FALSE);
    }
    void hide(HWND w){
        if(added || shortcut) ShowWindow(w,SW_HIDE);
        else MessageBeep(MB_ICONWARNING);
    }
    void toggle(HWND w){
        if(IsWindowVisible(w) && !IsIconic(w)) hide(w); else show(w);
    }
    void menu(HWND w,const auto& data){
        POINT pt{};
        GetCursorPos(&pt);
        HMENU m=CreatePopupMenu();
        if(!m) return;
        bool visible=IsWindowVisible(w)!=FALSE;
        AppendMenuW(m,(!visible || added || shortcut)?MF_STRING:MF_GRAYED,1,
            visible?(shortcut?L"Hide Widget\tCtrl+Alt+W":L"Hide Widget"): 
                    (shortcut?L"Show Widget\tCtrl+Alt+W":L"Show Widget"));
        if(!shortcut) AppendMenuW(m,MF_GRAYED,0,L"Ctrl+Alt+W unavailable");
        AppendMenuW(m,pinned?MF_CHECKED:MF_STRING,2,L"Always on Top");
        const Startup startup;
        auto launch=startup.state();
        AppendMenuW(m,launch==Startup::On?MF_CHECKED:launch==Startup::Off?MF_STRING:MF_GRAYED,
                    10,launch==Startup::Unavailable?L"Start with Windows (unavailable)":L"Start with Windows");
        AppendMenuW(m,transparent()?MF_CHECKED:MF_STRING,6,passKey?L"Click Through\tCtrl+Alt+P":L"Click Through (shortcut unavailable)");
        auto list=displays();
        options(m,list);
        if(auto readings=CreatePopupMenu()){
            wchar_t line[96];
            auto add=[&](){AppendMenuW(readings,MF_GRAYED,0,line);};
            if(enabled(Network))AppendMenuW(readings,MF_GRAYED,0,data.internetLabel());
            if(enabled(Battery) && data.details.battery>=0){
                swprintf_s(line,L"Battery   %d%%   %s%s",data.details.battery,
                    data.details.ac==1?L"Plugged in":data.details.ac==0?L"On battery":L"",
                    data.details.saver?L" · Energy saver":L"");add();
            }
            if(enabled(Disk) && enabled(Space) && data.disk.totalBytes){
                swprintf_s(line,L"%c:   %.1f of %.1f GiB free",data.disk.root[0],
                    data.disk.freeBytes/1073741824.,data.disk.totalBytes/1073741824.);add();
            }
            if(enabled(Disk) && enabled(Latency) && data.disk.latency>=0){
                swprintf_s(line,L"Disk latency   %.2f ms",data.disk.latency);add();
            }
            if(enabled(PeakCore) && data.details.peak>=0){
                swprintf_s(line,L"Busiest logical processor   %d%%",data.details.peak);add();
            }
            if(enabled(Commit) && data.details.commit>=0){
                swprintf_s(line,L"Memory committed   %d%% of limit",data.details.commit);add();
            }
            if(GetMenuItemCount(readings))AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(readings),L"Current Readings");
            else DestroyMenu(readings);
        }
        HMENU face=CreatePopupMenu();
        if(face){
            constexpr const wchar_t* labels[]={L"Cat and Sky",L"Cat Only",L"Sky Only",L"Off"};
            for(int i=0;i<4;i++)AppendMenuW(face,i==companion?MF_CHECKED:MF_STRING,450+i,labels[i]);
            AppendMenuW(face,MF_SEPARATOR,0,nullptr);
            AppendMenuW(face,follow?MF_CHECKED:MF_STRING,454,L"Follow Mouse Movement");
            AppendMenuW(face,typing?MF_CHECKED:MF_STRING,455,L"Tap Paws While Typing");
            AppendMenuW(face,reactions?MF_CHECKED:MF_STRING,456,L"Play Special Reactions");
            AppendMenuW(face,sing?MF_CHECKED:MF_STRING,457,L"Sing Along with Media");
            AppendMenuW(face,MF_SEPARATOR,0,nullptr);
            if(auto previews=CreatePopupMenu()){
                for(int i=0;i<Reactions::Count;i++){
                    if(i==Reactions::Plug)AppendMenuW(previews,MF_SEPARATOR,0,nullptr);
                    AppendMenuW(previews,MF_STRING,460+i,Reactions::scenes[i].name);
                }
                AppendMenuW(face,MF_POPUP,reinterpret_cast<UINT_PTR>(previews),L"Preview Special Reaction");
            }
            AppendMenuW(face,MF_STRING,9,L"Preview Mouse and Keyboard Reactions (8 s)");
            AppendMenuW(face,MF_STRING,8,L"A Day with Bytecat (16 s)");
            AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(face),L"Companion");
        }
        sprites.menu(m,*this);
        HMENU opacityMenu=CreatePopupMenu();
        if(opacityMenu){
            for(int level:{65,82,92,100}){
                wchar_t name[16];
                swprintf_s(name,L"%d%%",level);
                AppendMenuW(opacityMenu,level==opacity?MF_CHECKED:MF_STRING,100+level,name);
            }
            AppendMenuW(m,MF_POPUP,reinterpret_cast<UINT_PTR>(opacityMenu),L"Background Opacity");
        }
        AppendMenuW(m,MF_STRING,7,L"Reset Window Settings");
        AppendMenuW(m,MF_STRING,3,L"Move to Primary Display (Top Right)");
        AppendMenuW(m,MF_STRING,5,L"Preview All Icons (10 s)");
        AppendMenuW(m,MF_SEPARATOR,0,nullptr);
        AppendMenuW(m,MF_STRING,4,L"Exit Bytecat");
        SetForegroundWindow(w);
        int action=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,w,nullptr);
        DestroyMenu(m);
        PostMessageW(w,WM_NULL,0,0);
        if(action>=450 && action<=453)SendMessageW(w,WM_APP+4,0,0);
        if(action>=460 && action<460+Reactions::Count){
            show(w);SendMessageW(w,WM_APP+4,2+action-460,0);
        }
        if(change(action,list))commit(w);
        if(action>=300 && action<=340+Sprites::Drive && action%10<=Sprites::Drive){
            sprites.select((action-300)/10,action%10);
            SendMessageW(w,WM_APP+3,0,0);
            InvalidateRect(w,nullptr,FALSE);
        }
        switch(action){
        case 1: toggle(w); break;
        case 3: show(w); break;
        case 4: DestroyWindow(w); break;
        case 10:
            if(!startup.toggle(launch))
                MessageBoxW(w,L"Could not update the sign-in setting. Check your Windows startup apps.",
                            L"Bytecat",MB_ICONWARNING|MB_OK);
            break;
        case 9: show(w); SendMessageW(w,WM_APP+5,1,0); break;
        case 8: show(w); SendMessageW(w,WM_APP+4,1,0); break;
        case 5: demoEnd=GetTickCount64()+10000; show(w); SendMessageW(w,WM_APP+3,0,0); break;
        }
    }
};










