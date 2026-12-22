#pragma once
#include "Tray.h"
#include "FlyingText.h"
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")

// A single modeless window. The widget remains the source of truth: both
// surfaces use the same Placement commands, persistence and change notifications.
class Settings {
public:
    enum Control { Cat=801,Seat,Stats,Background,Size=Background+int(backdrop::Count),Position,Opacity,Theme,Compact,Top,Through,
                   Login,Follow,Typing,Letters,Pad,Reactions,Music,Regenerate,Undo,End };
    HWND window()const{return hwnd;}
    void open(HWND widget,Tray& current,pet::Profile& household,Interaction& input){
        if(hwnd){
            if(IsIconic(hwnd))ShowWindow(hwnd,SW_RESTORE);
            sync();SetForegroundWindow(hwnd);return;
        }
        host=widget;state=&current;profile=&household;activity=&input;
        WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"Bytecat.Settings";
        wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(101));
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
        auto rect=bounds(widget,GetDpiForWindow(widget),nullptr);
        auto w=CreateWindowExW(0,wc.lpszClassName,L"Bytecat Settings",style,rect.left,rect.top,
            rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,wc.hInstance,this);
        if(!w){MessageBoxW(widget,L"Could not open settings.",L"Bytecat",MB_ICONWARNING);return;}
        BOOL dark=TRUE;DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        COLORREF caption=pet::rgb(background);DwmSetWindowAttribute(hwnd,35,&caption,sizeof(caption));
        ShowWindow(hwnd,SW_SHOWNORMAL);SetForegroundWindow(hwnd);
        SendMessageW(hwnd,WM_CHANGEUISTATE,MAKEWPARAM(UIS_SET,UISF_HIDEFOCUS),0);
        SetFocus(control(selectedView()));
    }
    bool dispatch(MSG& message){
        if(!hwnd || (message.hwnd!=hwnd && !IsChild(hwnd,message.hwnd)))return false;
        if(message.message==WM_KEYDOWN){
            if(message.wParam==VK_ESCAPE){DestroyWindow(hwnd);return true;}
            int id=GetDlgCtrlID(message.hwnd);
            if(id>=Cat && id<Size && (message.wParam==VK_LEFT || message.wParam==VK_RIGHT)){
                int first=id<=Stats?Cat:Background,last=id<=Stats?Stats:Size-1;
                int next=id+(message.wParam==VK_LEFT?-1:1);
                next=next<first?last:next>last?first:next;
                SetFocus(control(next));activate(next);return true;
            }
            if(message.wParam==VK_RETURN && IsWindowEnabled(message.hwnd)){
                if(message.lParam&(1L<<30))return true;
                SendMessageW(message.hwnd,BM_CLICK,0,0);return true;
            }
        }
        return IsDialogMessageW(hwnd,&message)!=FALSE;
    }
    void sync(){
        if(!hwnd)return;
        if(expanded!=isMonitor() || padVisible!=wantsPad()){
            RECT rect{};GetWindowRect(hwnd,&rect);resize(GetDpiForWindow(hwnd),rect);
        }
        startupState=Startup{}.state();
        InvalidateRect(hwnd,nullptr,FALSE);
        for(int id=Cat;id<End;id++){
            HWND child=control(id);
            if(id==Pad)continue;
            if(id==Regenerate || id==Undo){
                if(id==Undo)ShowWindow(child,profile->previous?SW_SHOWNA:SW_HIDE);
                EnableWindow(child,!profile->protectedFile);
                InvalidateRect(child,nullptr,FALSE);continue;
            }
            if(id==Opacity){
                SetWindowTextW(child,expanded?L"Panel opacity":L"Opacity");
                SendMessageW(child,TBM_SETPOS,TRUE,state->currentOpacity());
                InvalidateRect(child,nullptr,FALSE);continue;
            }
            bool active=!(id==Login && startupState==Startup::Unavailable) &&
                        !(id==Letters && !state->typing) && !(id==Music && !state->reactions) &&
                        !(id==Through && !state->passKey && !state->added);
            EnableWindow(child,active);
            std::wstring desc=labels[id-Cat];
            if(id<Size){if(id==selectedView() || id==Background+int(state->sceneBackground))desc+=L", selected";}
            else if(selector(id))desc+=L": "+value(id);
            else desc+=on(id)?L", on":L", off";
            SetWindowTextW(child,desc.c_str());
            InvalidateRect(child,nullptr,FALSE);
        }
    }
private:
    static constexpr DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    static constexpr int width=400,pad=22,line=35;
    static constexpr unsigned background=0x191a1f,well=0x27282f,rule=0x37383f,
        white=0xf4f2ee,muted=0xadaeb9,disabled=0x787985,accent=0xffbb78;
    static constexpr const wchar_t* labels[]={L"Cat",L"Window seat",L"Monitor",
        backdrop::names[0],backdrop::names[1],backdrop::names[2],backdrop::names[3],
        L"Size",L"Position",
        L"Opacity",L"Theme",L"Compact layout",L"Always on top",L"Click through",L"Start with Windows",
        L"Follow pointer",L"Tap while typing",L"Flying letters",L"Type here",L"Special reactions",L"Sing along with music",
        L"Regenerate cat",L"Undo"};
    static_assert(std::size(labels)==End-Cat);
    static constexpr const wchar_t* corners[]={L"Top left",L"Top right",L"Bottom left",L"Bottom right"};
    static constexpr const wchar_t* letterChoices[]={L"Off",L"Random bursts",L"Random",L"Typed here"};
    static constexpr const wchar_t* sizes[]={L"62.5%",L"75%",L"87.5%",L"100%",L"125%",L"150%"};
    static_assert(std::size(sizes)==std::size(Placement::sizes));
    HWND host=nullptr,hwnd=nullptr;
    Tray* state=nullptr;
    pet::Profile* profile=nullptr;
    Startup::State startupState=Startup::Unavailable;
    float scale=1;
    bool expanded=false,padVisible=false,composing=false;
    Interaction* activity=nullptr;
    FlyingText previewText;
    ULONGLONG padUntil=0;
    bool wantsPad()const{return state->typing && state->letterMode==Interaction::typedMode;}
    int hover=0;
    HFONT body=nullptr,captionFont=nullptr,heading=nullptr;
    Layer canvas;
    HWND control(int id)const{return GetDlgItem(hwnd,id);}
    bool isMonitor()const{return state->view==Placement::Monitor;}
    static constexpr int views[]={Placement::Mini,Placement::WindowSeat,Placement::Monitor};
    int selectedView()const{
        for(int i=Cat;i<=Stats;i++)if(views[i-Cat]==state->view)return i;
        return Cat;
    }
    static bool selector(int id){return id==Size || id==Position || id==Theme || id==Letters;}
    int px(int dip)const{return int(std::round(scale*dip));}
    static constexpr int backgroundTop=154,fieldTop=201,sliderTop=fieldTop+64;
    int desktopTop()const{return sliderTop+line+(expanded?line:0);}
    int interactionTop()const{return desktopTop()+(expanded?4:3)*line+47;}
    int height()const{return interactionTop()+(padVisible?6:5)*line+16;}
    RECT bounds(HWND anchor,UINT dpi,const RECT* previous){
        expanded=isMonitor();padVisible=wantsPad();
        MONITORINFO monitor{sizeof(monitor)};
        auto display=previous?MonitorFromRect(previous,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(anchor,MONITOR_DEFAULTTONEAREST);
        GetMonitorInfoW(display,&monitor);
        auto r=monitor.rcWork;
        int sw=r.right-r.left,sh=r.bottom-r.top;
        RECT frame{};AdjustWindowRectExForDpi(&frame,style,FALSE,0,dpi);
        int border=frame.right-frame.left,bar=frame.bottom-frame.top;
        scale=std::max(.5f,std::min({dpi/96.f,(sw-border-12)/float(width),(sh-bar-12)/float(height())}));
        int w=px(width)+border,h=px(height())+bar;
        int x=previous?previous->left:r.left+(sw-w)/2,y=previous?previous->top:r.top+(sh-h)/2;
        x=std::max(int(r.left),std::min(x,int(r.right)-w));y=std::max(int(r.top),std::min(y,int(r.bottom)-h));
        return {x,y,x+w,y+h};
    }
    void release(){
        canvas.reset();
        for(auto f:{&body,&captionFont,&heading}){if(*f)DeleteObject(*f);*f=nullptr;}
    }
    void resize(UINT dpi,const RECT& suggested){
        auto r=bounds(hwnd,dpi,&suggested);
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
        if(!layout())PostMessageW(hwnd,WM_CLOSE,0,0);
    }
    bool layout(){
        SendMessageW(control(Pad),WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),FALSE);
        release();
        if(!canvas.init({0,0,px(width),px(height())}))return false;
        auto font=[&](int size,bool strong){return CreateFontW(-px(size),0,0,0,strong?FW_SEMIBOLD:FW_NORMAL,
            FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,strong?L"Segoe UI Semibold":L"Segoe UI");};
        body=font(14,false);captionFont=font(12,true);heading=font(24,true);
        auto place=[&](int id,int x,int y,int w,int h,bool visible=true){
            SetWindowPos(control(id),nullptr,px(x),px(y),px(x+w)-px(x),px(y+h)-px(y),
                SWP_NOZORDER|SWP_NOACTIVATE|(visible?SWP_SHOWWINDOW:SWP_HIDEWINDOW));
        };
        for(int i=0;i<3;i++)place(Cat+i,25+i*117,105,116,32);
        for(int i=0;i<backdrop::Count;i++)place(Background+i,130+i*64,backgroundTop,56,36);
        place(Size,pad,fieldTop+22,172,33);
        place(Position,pad+184,fieldTop+22,172,33);
        place(Opacity,pad,sliderTop,width-2*pad,line);
        place(Theme,pad,sliderTop+line,width-2*pad,line,expanded);
        for(int i=Compact;i<=Login;i++)place(i,pad,desktopTop()+(i-(expanded?Compact:Top))*line,width-2*pad,line,i!=Compact || expanded);
        for(int i=Follow;i<=Music;i++){
            int y=interactionTop()+(i-Follow-(i>Pad && !padVisible?1:0))*line;
            if(i==Pad){
                SendMessageW(control(Pad),WM_SETFONT,WPARAM(body),FALSE);
                place(i,193,y+8,174,20,padVisible);
            }else place(i,pad,y,width-2*pad,line);
        }
        place(Regenerate,pad,55,104,25);
        place(Undo,pad+112,55,50,25,profile->previous.has_value());
        RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
        return true;
    }
    bool on(int id)const{
        switch(id){
        case Compact:return state->compact;
        case Top:return state->pinned;
        case Through:return state->transparent();
        case Login:return startupState==Startup::On;
        case Follow:return state->follow;
        case Typing:return state->typing;
        case Reactions:return state->reactions;
        case Music:return state->sing;
        default:return false;
        }
    }
    std::wstring value(int id)const{
        if(id==Size){for(int i=0;i<int(std::size(sizes));i++)if(Placement::sizes[i]==state->scale)return sizes[i];}
        if(id==Position)return corners[state->corner];
        if(id==Theme)return pixel::themes[state->theme].name;
        return letterChoices[state->letterMode];
    }
    int choose(int id){
        HMENU menu=CreatePopupMenu();if(!menu)return 0;
        auto add=[&](int cmd,const wchar_t* s,bool selected){AppendMenuW(menu,selected?MF_CHECKED:MF_STRING,cmd,s);};
        if(id==Size)for(int i=0;i<int(std::size(sizes));i++)add(410+i,sizes[i],state->scale==Placement::sizes[i]);
        if(id==Position)for(int i=0;i<4;i++)add(400+i,corners[i],i==state->corner);
        if(id==Theme)for(int i=0;i<Placement::themeCount;i++)add(430+i,pixel::themes[i].name,i==state->theme);
        if(id==Letters)for(int i=0;i<int(std::size(letterChoices));i++)add(480+i,letterChoices[i],i==state->letterMode);
        RECT r{};GetWindowRect(control(id),&r);
        int cmd=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_RIGHTALIGN|TPM_NONOTIFY,r.right,r.bottom,hwnd,nullptr);
        DestroyMenu(menu);return cmd;
    }
    void changeCat(bool undo){
        if(!undo && profile->previous){
            auto warning=L"Generate another cat? Undo will bring back "+profile->cat.name+
                L" instead of "+profile->previous->name+L". Only one previous cat is kept.";
            if(MessageBoxW(hwnd,warning.c_str(),L"Bytecat",MB_OKCANCEL|MB_DEFBUTTON2)!=IDOK)return;
        }
        if(!(undo?profile->undoRegeneration():profile->regenerate())){
            MessageBoxW(hwnd,L"Could not save the change. Your current cat is unchanged.",L"Bytecat",MB_ICONWARNING);
            return;
        }
        SendMessageW(host,Tray::catChanged,0,0);
        if(undo)SetFocus(control(Regenerate));
        sync();InvalidateRect(hwnd,nullptr,FALSE);
    }
    void activate(int id){
        if(id==IDCANCEL){DestroyWindow(hwnd);return;}
        if(id<Cat || id>=End || id==Opacity || id==Pad || !IsWindowEnabled(control(id)) || !IsWindowVisible(control(id)))return;
        if(id<=Stats){SendMessageW(host,pet::viewChanged,views[id-Cat],0);return;}
        if(id>=Background && id<Size){
            auto choice=backdrop::Kind(id-Background);
            if(state->sceneBackground!=choice){state->sceneBackground=choice;state->commit(host);}
            return;
        }
        if(id==Regenerate || id==Undo){changeCat(id==Undo);return;}
        if(id==Login){
            if(!Startup{}.toggle(startupState))MessageBoxW(hwnd,L"Could not update the Windows startup setting.",L"Bytecat",MB_ICONWARNING);
            sync();return;
        }
        int cmd=0;
        switch(id){
        case Compact:cmd=state->compact?440:441;break;
        case Top:cmd=2;break;
        case Through:cmd=6;break;
        case Follow:cmd=454;break;
        case Typing:cmd=455;break;
        case Reactions:cmd=456;break;
        case Music:cmd=457;break;
        default:cmd=choose(id);break;
        }
        if(cmd && hwnd && state->change(cmd,{})){
            state->commit(host);
            if(id==Letters && padVisible)SetFocus(control(Pad));
        }
    }
    // The small drawing buffer exists only while Settings is open. Render every
    // button through a native, keyboard-focusable control rather than hit maps.
    void rounded(int x,int y,int w,int h,int radius,unsigned color){
        int r=std::min({radius,w/2,h/2});
        canvas.fill(x+r,y,x+w-r,y+h,color);canvas.fill(x,y+r,x+r,y+h-r,color);canvas.fill(x+w-r,y+r,x+w,y+h-r,color);
        for(int j=0;j<r;j++)for(int i=0;i<r;i++){
            float dx=r-i-.5f,dy=r-j-.5f;
            unsigned a=unsigned(std::round(64*std::clamp(r+.5f-std::sqrt(dx*dx+dy*dy),0.f,1.f)));
            for(int v:{y+j,y+h-1-j})for(int u:{x+i,x+w-1-i}){
                auto& p=canvas.bytes[v*canvas.size.cx+u];p=monitor::over(p,color,a);
            }
        }
    }
    void text(const wchar_t* s,RECT r,unsigned color,HFONT font,UINT align=DT_LEFT){
        auto old=SelectObject(canvas.dc,font);pet::label(canvas.dc,r,s,color,align);SelectObject(canvas.dc,old);
    }
    // Keep a native trackbar for keyboard navigation and accessibility. Draw
    // the rail and number together, with the same geometry used for dragging.
    int railStart()const{return px(101);}
    int railEnd(int w)const{return w-px(54);}
    bool opacityDirty=false;
    void finishOpacity(){
        if(!opacityDirty)return;
        state->saveOpacity(state->sprites.config);
        opacityDirty=false;
    }
    void previewOpacity(int percent){
        int& value=state->currentOpacity();
        percent=std::clamp(percent,0,100);
        if(value==percent)return;
        value=percent;opacityDirty=true;
        auto slider=control(Opacity);
        SendMessageW(slider,TBM_SETPOS,FALSE,value);
        InvalidateRect(slider,nullptr,FALSE);
        InvalidateRect(host,nullptr,FALSE);
        NotifyWinEvent(EVENT_OBJECT_VALUECHANGE,slider,OBJID_CLIENT,CHILDID_SELF);
    }
    void paintOpacity(HWND slider,HDC dc){
        if(!canvas.bytes)return;
        RECT r{};GetClientRect(slider,&r);
        int w=r.right,h=r.bottom,x=railStart(),end=railEnd(w);
        if(end<=x || w>canvas.size.cx || h>canvas.size.cy)return;
        int percent=state->currentOpacity(),thumb=x+MulDiv(end-x,percent,100);
        int bar=std::max(2,px(4)),radius=px(GetCapture()==slider?8:7);
        GdiFlush();canvas.fill(0,0,w,h,background);
        rounded(x,(h-bar)/2,end-x,bar,bar/2,0x474953);
        rounded(x,(h-bar)/2,thumb-x,bar,bar/2,accent);
        rounded(thumb-radius,h/2-radius,2*radius,2*radius,radius,accent);
        int dot=px(3);
        rounded(thumb-dot,h/2-dot,2*dot,2*dot,dot,background);
        text(expanded?L"Panel opacity":L"Opacity",{0,0,x-px(9),h},white,body);
        text((std::to_wstring(percent)+L"%").c_str(),{end+px(9),0,w,h},accent,body,DT_RIGHT);
        BitBlt(dc,0,0,w,h,canvas.dc,0,0,SRCCOPY);
        if(GetFocus()==slider && !(SendMessageW(slider,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)){
            RECT focus{x-px(10),h/2-px(11),end+px(10),h/2+px(11)};DrawFocusRect(dc,&focus);
        }
    }
    static LRESULT CALLBACK sliderProc(HWND slider,UINT msg,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR context){
        auto& self=*reinterpret_cast<Settings*>(context);
        switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            PAINTSTRUCT ps{};auto dc=BeginPaint(slider,&ps);self.paintOpacity(slider,dc);EndPaint(slider,&ps);return 0;
        }
        case WM_PRINTCLIENT:self.paintOpacity(slider,HDC(a));return 0;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_MOUSEMOVE:case WM_LBUTTONUP:{
            RECT r{};GetClientRect(slider,&r);
            int x=short(LOWORD(b)),left=self.railStart(),right=self.railEnd(r.right);
            if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK){
                SetFocus(slider);
                if(x<left-self.px(10) || x>right+self.px(10))return 0;
                SetCapture(slider);InvalidateRect(slider,nullptr,FALSE);
            }
            if(GetCapture()!=slider)return 0;
            self.previewOpacity(MulDiv(x-left,100,right-left));
            if(msg==WM_LBUTTONUP)ReleaseCapture();
            return 0;
        }
        case WM_CAPTURECHANGED:case WM_KILLFOCUS:
            self.finishOpacity();InvalidateRect(slider,nullptr,FALSE);break;
        case WM_NCDESTROY:RemoveWindowSubclass(slider,sliderProc,1);break;
        }
        return DefSubclassProc(slider,msg,a,b);
    }
    bool createSlider(){
        INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_BAR_CLASSES};
        if(!InitCommonControlsEx(&ic))return false;
        HWND slider=CreateWindowExW(0,TRACKBAR_CLASSW,L"Opacity",WS_CHILD|WS_TABSTOP|TBS_NOTICKS|TBS_DOWNISLEFT,
            0,0,0,0,hwnd,HMENU(INT_PTR(Opacity)),GetModuleHandleW(nullptr),nullptr);
        if(!slider || !SetWindowSubclass(slider,sliderProc,1,DWORD_PTR(this)))return false;
        SendMessageW(slider,TBM_SETRANGE,FALSE,MAKELONG(0,100));
        SendMessageW(slider,TBM_SETLINESIZE,0,1);
        SendMessageW(slider,TBM_SETPAGESIZE,0,10);
        return true;
    }
    // This edit control belongs to Settings. It is the only literal text source;
    // the desktop widget continues to receive timing pulses, never key contents.
    void clearPad(){
        KillTimer(hwnd,3);padUntil=0;composing=false;
        if(activity->letterMode==Interaction::typedMode){
            activity->clearLetters();activity->schedule(host);
            InvalidateRect(host,nullptr,FALSE);
        }
        HWND edit=control(Pad);
        if(edit){SetWindowTextW(edit,L"");SendMessageW(edit,EM_EMPTYUNDOBUFFER,0,0);}
        InvalidateRect(hwnd,nullptr,FALSE);
    }
    void inputText(HWND edit){
        if(!padVisible || composing || edit!=GetFocus() || !IsWindowVisible(edit))return;
        wchar_t chars[33]{};
        int length=GetWindowTextW(edit,chars,int(std::size(chars)));
        if(!length)return;
        if(IS_HIGH_SURROGATE(chars[length-1]) && length<32){SecureZeroMemory(chars,sizeof(chars));return;}
        SetWindowTextW(edit,L"");SendMessageW(edit,EM_EMPTYUNDOBUFFER,0,0);
        auto now=GetTickCount64();
        for(int i=0;i<length;i++){
            char32_t ch=chars[i];
            if(IS_HIGH_SURROGATE(ch) && i+1<length && IS_LOW_SURROGATE(chars[i+1]))
                ch=0x10000+((ch-0xd800)<<10)+(chars[++i]-0xdc00);
            activity->typed(ch,now);
        }
        SecureZeroMemory(chars,sizeof(chars));
        activity->refresh(host,now);
        padUntil=now+Interaction::lifetime;
        SetTimer(hwnd,3,Interaction::step,nullptr);InvalidateRect(hwnd,nullptr,FALSE);
    }
    static LRESULT CALLBACK padProc(HWND edit,UINT msg,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR context){
        auto& self=*reinterpret_cast<Settings*>(context);
        if(msg==WM_PASTE || msg==WM_CONTEXTMENU)return 0;
        if(msg==WM_IME_STARTCOMPOSITION)self.composing=true;
        if(msg==WM_IME_ENDCOMPOSITION){
            auto result=DefSubclassProc(edit,msg,a,b);
            self.composing=false;self.inputText(edit);return result;
        }
        if(msg==WM_NCDESTROY)RemoveWindowSubclass(edit,padProc,1);
        return DefSubclassProc(edit,msg,a,b);
    }
    bool createPad(){
        HWND edit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_TABSTOP|ES_AUTOHSCROLL,
            0,0,0,0,hwnd,HMENU(INT_PTR(Pad)),GetModuleHandleW(nullptr),nullptr);
        if(!edit || !SetWindowSubclass(edit,padProc,1,DWORD_PTR(this)))return false;
        SendMessageW(edit,EM_SETLIMITTEXT,32,0);
        return true;
    }
    void paint(HDC dc){
        if(!canvas.bytes)return;
        canvas.clear(background,100);
        int w=canvas.size.cx,h=px(86);
        const auto& cat=profile->cat;
        auto pose=pet::stillLife(state->sceneBackground);
        if(padUntil && GetFocus()==control(Pad))pose.gesture=activity->pose(GetTickCount64());
        pet::Seat seat;seat.paint(cat,pose);
        // Blend the selected scene into the title, leaving the name on solid ink.
        int artWidth=px(172),left=w-artWidth;
        for(int y=0;y<h;y++)for(int i=0;i<artWidth;i++){
            unsigned color=seat.pixels[5+y*87/h][i*pet::Seat::W/artWidth];
            auto& p=canvas.bytes[y*w+left+i];
            float t=std::min(1.f,float(i)/px(58));
            auto opacity=Layer::falloff(std::min(y,h-1-y),px(16))*
                         Layer::falloff(artWidth-1-i,px(16))/256;
            p=monitor::over(p,color,unsigned(opacity*t*t*(3-2*t)*.25f));
        }
        if(padUntil)previewText.draw(canvas,pose.gesture,left+artWidth/2,px(10),px(14),px(13));
        if(padVisible){
            int y=interactionTop()+(Pad-Follow)*line;
            rounded(px(182),px(y+2),px(196),px(31),px(7),well);
            text(L"Type here only",{px(pad),px(y),px(175),px(y+line)},muted,body);
        }
        rounded(px(pad),px(102),px(width-pad)-px(pad),px(38),px(10),well);
        int div=px(interactionTop()-35);
        canvas.fill(px(pad),div,w-px(pad),div+1,rule);
        text(cat.name.c_str(),{px(pad),px(5),left,px(36)},white,heading);
        auto detail=std::wstring(pet::natures[cat.nature])+L"  ·  "+pet::habits[cat.habit];
        text(detail.c_str(),{px(pad),px(33),left,px(55)},muted,body);
        text(L"Background",{px(pad),px(backgroundTop),px(126),px(backgroundTop+19)},white,body);
        text(backdrop::names[state->sceneBackground],{px(pad),px(backgroundTop+19),px(126),px(backgroundTop+36)},muted,captionFont);
        for(int i=0;i<2;i++){
            int x=pad+184*i,y=fieldTop;
            text(labels[Size+i-Cat],{px(x),px(y),px(x+170),px(y+20)},muted,captionFont);
        }
        text(L"Interactions",{px(pad),div+px(8),w,div+px(33)},muted,captionFont);
        BitBlt(dc,0,0,w,canvas.size.cy,canvas.dc,0,0,SRCCOPY);
    }
    void paintControl(const DRAWITEMSTRUCT& d){
        if(!canvas.bytes)return;
        int id=int(d.CtlID),w=d.rcItem.right,h=d.rcItem.bottom;
        if(d.CtlType!=ODT_BUTTON || id<Cat || id>=End || w>canvas.size.cx || h>canvas.size.cy)return;
        bool pressed=d.itemState&ODS_SELECTED,enabled=!(d.itemState&ODS_DISABLED);
        bool hot=enabled && hover==id;
        const wchar_t* name=labels[id-Cat];
        unsigned fg=enabled?white:disabled;
        GdiFlush();canvas.fill(0,0,w,h,id<=Stats?well:background);
        if(id<=Stats){
            bool selected=id==selectedView();
            if(selected || pressed || hot)rounded(0,0,w,h,px(7),selected?accent:rule);
            text(name,d.rcItem,selected?background:white,body,DT_CENTER);
        }else if(id>=Background && id<Size){
            auto choice=backdrop::Kind(id-Background);
            backdrop::Canvas tile;tile.paint(choice,pet::stillLife(choice).face.sky);
            rounded(0,0,w,h,px(7),choice==state->sceneBackground?accent:hot?muted:rule);
            int gap=std::max(2,px(3));
            rounded(gap-1,gap-1,w-2*gap+2,h-2*gap+2,px(5),background);
            int iw=w-2*gap,ih=h-2*gap;
            for(int y=0;y<ih;y++)for(int x=0;x<iw;x++){
                int edge=std::min(x,iw-1-x)+std::min(y,ih-1-y);
                if(edge>=px(2))canvas.bytes[(y+gap)*canvas.size.cx+x+gap]=tile.pixels[y*tile.H/ih][x*tile.W/iw];
            }
        }else if(id==Regenerate || id==Undo){
            unsigned color=!enabled?disabled:hot || pressed?white:id==Undo?muted:accent;
            text(name,d.rcItem,color,captionFont);
        }else if(selector(id)){
            bool inlineMenu=id==Letters || id==Theme;
            int x=inlineMenu?w-px(133):0,y=inlineMenu?px(2):0;
            rounded(x,y,w-x,h-2*y,px(7),pressed || hot?rule:well);
            int half=px(4);
            for(int i=0;i<half;i++)for(int side:{-1,1}){
                int col=w-px(16)+side*i,top=h/2+half/2-i;
                canvas.fill(col,top,col+1,top+std::max(1,px(1)+1),enabled?muted:disabled);
            }
            text(value(id).c_str(),{x+px(11),0,w-px(26),h},fg,body);
            if(inlineMenu)text(name,{0,0,x,h},fg,body);
        }else{
            bool checked=on(id);int sw=px(34),sh=px(19),gap=px(3),knob=sh-gap*2;
            int x=w-sw,y=(h-sh)/2;
            unsigned track=checked?(hot?0xffcd99:accent):(hot?0x666975:0x51535e);
            rounded(x,y,sw,sh,sh/2,enabled?track:well);
            rounded(checked?w-gap-knob:x+gap,y+gap,knob,knob,knob/2,!enabled?disabled:checked?background:white);
            text(name,{0,0,x-px(9),h},pressed?accent:fg,body);
            if(id==Through && state->passKey)text(L"Ctrl+Alt+P",{0,0,x-px(12),h},muted,captionFont,DT_RIGHT);
            if(id==Login && !enabled)text(L"Unavailable",{0,0,x-px(12),h},muted,captionFont,DT_RIGHT);
        }
        BitBlt(d.hDC,0,0,w,h,canvas.dc,0,0,SRCCOPY);
        if((d.itemState&ODS_FOCUS) && !(d.itemState&ODS_NOFOCUSRECT)){
            RECT r=d.rcItem;InflateRect(&r,-2,-2);DrawFocusRect(d.hDC,&r);
        }
    }
    static LRESULT CALLBACK proc(HWND window,UINT msg,WPARAM a,LPARAM b){
        auto self=reinterpret_cast<Settings*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if(msg==WM_NCCREATE){
            self=static_cast<Settings*>(reinterpret_cast<CREATESTRUCTW*>(b)->lpCreateParams);
            SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(self));self->hwnd=window;
        }
        if(self)return self->handle(msg,a,b);
        return DefWindowProcW(window,msg,a,b);
    }
    LRESULT handle(UINT msg,WPARAM a,LPARAM b){
        switch(msg){
        case WM_CREATE:
            for(int id=Cat;id<End;id++){
                if(id==Opacity){if(!createSlider())return -1;continue;}
                if(id==Pad){if(!createPad())return -1;continue;}
                if(!CreateWindowExW(0,L"BUTTON",labels[id-Cat],WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,
                    0,0,0,0,hwnd,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr))return -1;
            }
            if(!layout())return -1;
            sync();return 0;
        case WM_PAINT:{PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);paint(dc);EndPaint(hwnd,&ps);return 0;}
        case WM_PRINTCLIENT:paint(HDC(a));return 0;
        case WM_ERASEBKGND:return 1;
        case WM_DRAWITEM:paintControl(*reinterpret_cast<DRAWITEMSTRUCT*>(b));return TRUE;
        case WM_HSCROLL:
            if(HWND(b)==control(Opacity)){
                previewOpacity(int(SendMessageW(HWND(b),TBM_GETPOS,0,0)));
                if(LOWORD(a)==TB_ENDTRACK || LOWORD(a)==TB_THUMBPOSITION)finishOpacity();
            }
            return 0;
        case WM_CTLCOLOREDIT:
            SetTextColor(HDC(a),pet::rgb(white));SetBkColor(HDC(a),pet::rgb(well));SetDCBrushColor(HDC(a),pet::rgb(well));
            return LRESULT(GetStockObject(DC_BRUSH));
        case WM_TIMER:
            if(a==3){
                if(GetTickCount64()>=padUntil){KillTimer(hwnd,3);padUntil=0;}
                RECT banner{0,0,px(width),px(86)};InvalidateRect(hwnd,&banner,FALSE);return 0;
            }
            break;
        case WM_DESTROY:finishOpacity();clearPad();previewText.release();return 0;
        case WM_COMMAND:
            if(LOWORD(a)==Pad && HWND(b)==control(Pad)){
                if(HIWORD(a)==EN_CHANGE)inputText(HWND(b));
                if(HIWORD(a)==EN_KILLFOCUS)clearPad();
            }else if(HIWORD(a)==BN_CLICKED)activate(LOWORD(a));
            return 0;
        case WM_ACTIVATE:if(LOWORD(a)!=WA_INACTIVE && canvas.bytes)sync();break;
        case WM_DPICHANGED:resize(LOWORD(a),*reinterpret_cast<RECT*>(b));return 0;
        case WM_SETCURSOR:{
            int next=HWND(a)!=hwnd && IsWindowEnabled(HWND(a))?GetDlgCtrlID(HWND(a)):0;
            if(next<Cat || next>=End)next=0;
            if(next!=hover){
                if(hover)InvalidateRect(control(hover),nullptr,FALSE);
                hover=next;
                if(hover)InvalidateRect(control(hover),nullptr,FALSE);
            }
            if(hover && hover!=Pad){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
            break;
        }
        case WM_NCDESTROY:{auto old=hwnd;hwnd=nullptr;hover=0;release();return DefWindowProcW(old,msg,a,b);}
        }
        return DefWindowProcW(hwnd,msg,a,b);
    }
};
