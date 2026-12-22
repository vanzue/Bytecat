#pragma once
#include <string>
#pragma comment(lib,"advapi32.lib")

// The installer owns the default and uninstall cleanup. The widget only
// writes in response to an explicit change in Settings.
struct Startup {
    static constexpr auto runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
#ifdef _M_ARM64
    static constexpr auto name=L"Bytecat (ARM64)";
#else
    static constexpr auto name=L"Bytecat";
#endif
    enum State { Off, On, Unavailable };
    const wchar_t* key=runKey;
    static std::wstring command(){
        wchar_t path[MAX_PATH]{};
        DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);
        if(!n || n+2>=MAX_PATH)return {};
        return L"\""+std::wstring(path)+L"\"";
    }
    State state()const{
        auto exe=command();
        if(exe.empty())return Unavailable;
        wchar_t value[MAX_PATH]{};
        DWORD size=sizeof(value);
        auto status=RegGetValueW(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ,nullptr,value,&size);
        if(status==ERROR_FILE_NOT_FOUND || status==ERROR_PATH_NOT_FOUND)return Off;
        if(status!=ERROR_SUCCESS || _wcsicmp(value,exe.c_str())!=0)return Unavailable;
        return On;
    }
    bool toggle(State expected)const{
        if(expected==Unavailable || state()!=expected)return false;
        auto exe=command();
        if(exe.empty())return false;
        auto status=expected==On?RegDeleteKeyValueW(HKEY_CURRENT_USER,key,name):
            RegSetKeyValueW(HKEY_CURRENT_USER,key,name,REG_SZ,exe.c_str(),DWORD((exe.size()+1)*sizeof(wchar_t)));
        return status==ERROR_SUCCESS && state()==(expected==On?Off:On);
    }
};
