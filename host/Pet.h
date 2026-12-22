#pragma once
#include "CatCoat.h"
#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <charconv>
#include <optional>

namespace pet {
inline unsigned today(){
    SYSTEMTIME t{};GetLocalTime(&t);
    return t.wYear*10000u+t.wMonth*100u+t.wDay;
}
inline bool dateOK(unsigned d){
    if(d<16010101 || d>99991231)return false;
    SYSTEMTIME t{};t.wYear=WORD(d/10000);t.wMonth=WORD(d/100%100);t.wDay=WORD(d%100);
    FILETIME f{};return SystemTimeToFileTime(&t,&f)!=FALSE;
}
inline auto& random(){
    static std::minstd_rand engine([]{LARGE_INTEGER t{};QueryPerformanceCounter(&t);return t.LowPart;}());
    return engine;
}
inline unsigned pick(unsigned count){return std::uniform_int_distribution<unsigned>(0,count-1)(random());}
inline constexpr const wchar_t* names[]={
    L"Rice Cake",L"Chestnut",L"Bean",L"Sunny",L"Oolong",L"Cinnamon",L"Pudding",L"Pumpkin",
    L"Orange",L"Sticky Rice",L"Taro",L"Sesame",L"Cloud",L"Truffle",L"Dumpling",L"Coal"
};
// Keep these indices in the V1 seed order.
enum Nature : unsigned { Curious, Shy, Affectionate, Playful };
inline constexpr const wchar_t* natures[]={L"Curious",L"Shy",L"Affectionate",L"Playful"};
inline constexpr const wchar_t* habits[]={L"Tail flick",L"Slow blink",L"Nuzzle"};
// V1 is a stable mapping, not a platform-dependent uniform distribution.
// Never reorder the palette, name list or draws. New traits append at the end.
struct Cat {
    unsigned seed=0;
    std::wstring name;
    unsigned look=coat::BrownTabby,fur=0xa5886b,left=0xffcb62,right=0xffcb62,nose=0x241d36;
    unsigned socks=0,spot=0,tail=0,nature=0,paw=0,habit=0,gift=0;
    unsigned met=0,given=0,reunited=0,coffee=0,duet=0;
    bool operator==(const Cat&)const=default;
    bool striped()const{return look>=coat::BrownTabby && look<=coat::TabbyWhite;}
    bool bib()const{return look==coat::GingerWhite || look==coat::TabbyWhite || look==coat::Tuxedo;}
    bool reunionDue(unsigned day)const{return given && !reunited && day>given;}
    bool anniversary(unsigned day)const{return met && day>met && met%10000==day%10000;}
    bool valid()const{
        return dateOK(met) && (!given || dateOK(given)) && reunited<=1 && (!reunited || given) && coffee<=2 && duet<=1;
    }
};
inline Cat fromSeed(unsigned seed,unsigned met){
    static_assert(std::size(names)==16 && coat::Count==13);
    std::mt19937 gen(seed);
    Cat c;c.seed=seed;c.met=met;
    c.name=names[gen()%16];
    c.look=1+gen()%12;c.fur=coat::looks[c.look].fur;
    c.nature=gen()%4;c.paw=gen()%2;c.habit=gen()%3;c.gift=gen()%4;
    constexpr unsigned iris[]={0x83d89c,0xffcb62,0x88dfff,0xbfe887,0xf1ac55};
    c.left=c.right=iris[gen()%5];
    const auto odd=gen()%4;
    if(c.look==coat::Point)c.left=c.right=iris[2];
    if(c.look==coat::White && !odd){c.left=iris[2];c.right=iris[1];}
    auto feet=gen()%12;
    if(c.bib() || c.look==coat::Calico)c.socks=3;
    else if(c.look!=coat::White && c.look!=coat::Point && feet<3)c.socks=feet+1;
    auto spot=gen()%12;c.spot=spot<3 && c.look!=coat::White?spot+1:0;
    auto tip=gen()%8;c.tail=c.striped()?3:c.bib() && tip<4?1:0;
    if(c.look==coat::White || c.look==coat::Cream || c.look==coat::Black || c.bib())c.nose=0xe28188;
    return c;
}
inline Cat newCat(const Cat* current=nullptr){
    GUID id{};
    unsigned seed=SUCCEEDED(CoCreateGuid(&id))?id.Data1:unsigned(random()());
    auto day=today();
    for(;;){
        auto next=fromSeed(seed++,day);
        // Make every reroll visibly different, even when two seeds share a coat.
        if(!current || (next.name!=current->name && next.look!=current->look))return next;
    }
}
// Two full favorites, one soft version, one other habit, one quiet ending.
// Only the bag lives in memory, not a log of the user's interactions.
struct Endings {
    std::array<int,5> bag{};
    int remaining=0,last=-1;
    int next(unsigned habit){
        if(!remaining){
            int h=int(habit);
            bag={h,h,h+3,(h+1+int(pick(2)))%3,6};
            do std::shuffle(bag.begin(),bag.end(),random());
            while(bag.back()==last || std::adjacent_find(bag.begin(),bag.end())!=bag.end());
            remaining=5;
        }
        return last=bag[--remaining];
    }
};

// Only the seed and a handful of shared moments live on disk. A window reset
// never rerolls a cat. Unknown file versions are left alone, not overwritten.
struct Profile {
    std::wstring path;
    Cat cat;
    // Keep a single undo record in the same atomic write as the current cat.
    // Files without a previous cat retain the original single-record format.
    std::optional<Cat> previous;
    bool protectedFile=false;
    static std::string encode(const Cat& c){
        if(!c.valid())return {};
        char buf[128];
        sprintf_s(buf,"BYTECAT-SEED/1\n%u %u %u %u %u %u\n",c.seed,c.met,c.given,c.reunited,c.coffee,c.duet);
        return buf;
    }
    static bool decode(const std::string& s,Cat& out){
        constexpr char header[]="BYTECAT-SEED/1\n";
        if(!s.starts_with(header) || s.size()>128)return false;
        const char* pos=s.data()+sizeof(header)-1;
        const char* end=s.data()+s.size();unsigned values[6]{};
        for(auto& v:values){
            auto result=std::from_chars(pos,end,v);
            if(result.ec!=std::errc{} || result.ptr==end)return false;
            pos=result.ptr+1;
        }
        auto c=fromSeed(values[0],values[1]);
        c.given=values[2];c.reunited=values[3];c.coffee=values[4];c.duet=values[5];
        if(encode(c)!=s)return false;
        out=c;return true;
    }
    bool read(){
        const auto& file=path;
        HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        char buf[513];DWORD n=0;bool ok=ReadFile(f,buf,sizeof(buf),&n,nullptr)!=FALSE;CloseHandle(f);
        if(!ok)return false;
        std::string bytes(buf,n);
        auto split=bytes.find("UNDO\n");
        Cat active,prior;
        if(!decode(bytes.substr(0,split),active))return false;
        if(split!=std::string::npos){
            if(!decode(bytes.substr(split+5),prior) || prior.seed==active.seed)return false;
            previous=prior;
        }else previous.reset();
        cat=active;return true;
    }
    bool write(const Cat& c,const Cat* undo,bool replace=true)const{
        const auto& file=path;
        auto bytes=encode(c);if(protectedFile || file.empty() || bytes.empty())return false;
        if(undo){
            if(!undo->valid() || undo->seed==c.seed)return false;
            bytes+="UNDO\n"+encode(*undo);
        }
        auto tmp=file+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;bool ok=WriteFile(f,bytes.data(),DWORD(bytes.size()),&n,nullptr) && n==bytes.size() && FlushFileBuffers(f);
        CloseHandle(f);
        if(ok && MoveFileExW(tmp.c_str(),file.c_str(),(replace?MOVEFILE_REPLACE_EXISTING:0)|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(tmp.c_str());return false;
    }
    void load(const std::wstring& ini){
        protectedFile=false;previous.reset();
        path=ini.empty()?L"":ini.substr(0,ini.find_last_of(L"\\/")+1)+L"companion.seed";
        if(!path.empty() && read())return;
        cat=newCat();
        if(!write(cat,nullptr,false) && !read())protectedFile=true;
    }
    bool regenerate(){
        Cat next=newCat(&cat);
        if(!write(next,&cat))return false;
        previous=cat;cat=next;return true;
    }
    bool undoRegeneration(){
        if(!previous || !write(*previous,nullptr))return false;
        cat=*previous;previous.reset();return true;
    }
    bool commit(const Cat& next){
        if(next.seed!=cat.seed || next.met!=cat.met || !next.valid())return false;
        cat=next; // Even on a read-only volume, the cat can still respond this session.
        return write(next,previous?&*previous:nullptr);
    }
};
}
