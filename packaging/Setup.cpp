#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <msi.h>
#include <shlobj.h>
#include <string>
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using namespace std;

static bool ask(const wchar_t* title,const wchar_t* detail,const wchar_t* action,const wchar_t* close){
    TASKDIALOG_BUTTON buttons[]={{100,action},{IDCANCEL,close}};
    TASKDIALOGCONFIG d{sizeof(d)};
    d.hInstance=GetModuleHandleW(nullptr);
    d.pszWindowTitle=L"Bytecat Setup";
    d.pszMainIcon=MAKEINTRESOURCE(101);
    d.pszMainInstruction=title;
    d.pszContent=detail;
    d.cButtons=2; d.pButtons=buttons;
    int result=0;
    return SUCCEEDED(TaskDialogIndirect(&d,&result,nullptr,nullptr)) && result==100;
}

static UINT unpack(bool verify,bool upgrade=false){
    auto res=FindResourceW(nullptr,MAKEINTRESOURCE(102),RT_RCDATA);
    if(!res)return ERROR_RESOURCE_DATA_NOT_FOUND;
    auto bytes=SizeofResource(nullptr,res);
    auto data=LockResource(LoadResource(nullptr,res));
    if(!data || !bytes)return ERROR_INVALID_DATA;
    wchar_t temp[MAX_PATH]{},name[40]{};
    GUID id{};
    DWORD size=GetTempPathW(MAX_PATH,temp);
    if(!size || size>=MAX_PATH || FAILED(CoCreateGuid(&id)) || !StringFromGUID2(id,name,40))return ERROR_BAD_PATHNAME;
    auto folder=wstring(temp)+name;
    auto path=folder+L"\\Bytecat.msi";
    if(!CreateDirectoryW(folder.c_str(),nullptr))return GetLastError();
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    UINT status=GetLastError();
    if(f!=INVALID_HANDLE_VALUE){
        DWORD written=0;
        bool ok=WriteFile(f,data,bytes,&written,nullptr) && written==bytes;
        CloseHandle(f);
        status=ok?MsiVerifyPackageW(path.c_str()):ERROR_WRITE_FAULT;
        if(!status && !verify){
            MsiSetInternalUI(INSTALLUILEVEL_BASIC,nullptr);
            status=MsiInstallProductW(path.c_str(),upgrade?
                L"REBOOT=ReallySuppress REINSTALL=ALL REINSTALLMODE=vomus":L"REBOOT=ReallySuppress");
        }
        DeleteFileW(path.c_str());
    }
    RemoveDirectoryW(folder.c_str());
    return status;
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR args,int){
    if(wstring(args).find_first_not_of(L" \t",8)==wstring::npos && wstring(args).starts_with(L"--verify"))return unpack(true);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    PWSTR base=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&base)))return ERROR_PATH_NOT_FOUND;
#ifdef _M_ARM64
    auto folder=wstring(base)+L"\\Programs\\Bytecat ARM64";
    constexpr auto product=L"{7DF62087-4889-4809-AA63-48077259225D}";
#else
    auto folder=wstring(base)+L"\\Programs\\Bytecat";
    constexpr auto product=L"{564CBC2F-E31D-4057-A02E-5741DFC1938C}";
#endif
    CoTaskMemFree(base);
    wchar_t version[64]{};
    DWORD length=64;
    bool installed=MsiQueryProductStateW(product)==INSTALLSTATE_DEFAULT;
    bool upgrade=installed && MsiGetProductInfoW(product,INSTALLPROPERTY_VERSIONSTRING,version,&length)==ERROR_SUCCESS
                 && (wcscmp(version,L"0.14.0")==0 || wcscmp(version,L"0.14.1")==0 ||
                     wcscmp(version,L"0.15.0")==0 || wcscmp(version,L"0.15.1")==0 || wcscmp(version,L"0.16.0")==0 || wcscmp(version,L"0.17.0")==0 || wcscmp(version,L"0.18.0")==0 || wcscmp(version,L"0.19.0")==0 || wcscmp(version,L"0.20.0")==0 || wcscmp(version,L"0.21.0")==0 || wcscmp(version,L"0.21.1")==0 || wcscmp(version,L"0.21.2")==0 || wcscmp(version,L"0.21.3")==0 || wcscmp(version,L"0.22.0")==0);
    if(!installed || upgrade){
        auto info=L"Install for your account and add Bytecat to the Start menu.\n\n"+folder+
            L"\n\nBytecat starts when you sign in by default. You can turn off Start with Windows in Settings."
            L"\n\nIf Bytecat is running, exit it from the system tray first.";
        if(!ask(upgrade?L"Update Bytecat to 0.23.0":L"Install Bytecat 0.23.0",info.c_str(),upgrade?L"Update":L"Install",L"Cancel"))return ERROR_INSTALL_USEREXIT;
        UINT code=unpack(false,upgrade);
        if(code==ERROR_SUCCESS_REBOOT_REQUIRED){
            MessageBoxW(nullptr,L"Restart Windows to finish installation.",L"Bytecat Setup",MB_OK);
            return code;
        }
        if(code && code!=ERROR_INSTALL_USEREXIT)
            MessageBoxW(nullptr,(L"Installation failed. Windows Installer error "+to_wstring(code)).c_str(),L"Bytecat Setup",MB_ICONERROR);
        if(code)return code;
    }
    if(ask(L"Bytecat is installed",L"Click the tray cat to show or collapse stats. Right-click for settings.",L"Open Bytecat",L"Close")){
        if(INT_PTR(ShellExecuteW(nullptr,L"open",(folder+L"\\Bytecat.exe").c_str(),nullptr,folder.c_str(),SW_SHOWNORMAL))<=32)
            MessageBoxW(nullptr,L"Could not open Bytecat. Check the Start menu.",L"Bytecat Setup",MB_ICONERROR);
    }
    CoUninitialize();
    return 0;
}
