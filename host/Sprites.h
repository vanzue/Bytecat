#pragma once
#include <array>
#include <string>
#include <cmath>

struct Sprites {
    enum Kind { Cat, Tank, Fan, Bars, Custom, Off, Matrix, Stack, Drive };
    static constexpr int defaults[]={Cat,Tank,Fan,Stack,Drive};
    static constexpr const wchar_t* keys[]={L"CPU",L"RAM",L"GPU",L"VRAM",L"Disk"};
    int kind[5]={Cat,Tank,Fan,Stack,Drive};
    std::string image[5];
    std::wstring config;

    void load(){
        wchar_t base[MAX_PATH]{};
        auto len=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
        if(!len || len>=MAX_PATH-32)return;
        config=std::wstring(base)+L"\\Bytecat";
        CreateDirectoryW(config.c_str(),nullptr);
        config+=L"\\sprites.ini";
        for(int i=0;i<5;i++){
            int value=GetPrivateProfileIntW(L"Icons",keys[i],defaults[i],config.c_str());
            if(value>=Cat && value<=(i==4?Drive:Stack))kind[i]=value;
        }
    }
    void select(int i,int v){
        kind[i]=v;
        if(!config.empty())WritePrivateProfileStringW(L"Icons",keys[i],std::to_wstring(v).c_str(),config.c_str());
    }
    void refresh(){
        wchar_t file[MAX_PATH]{};
        auto n=GetModuleFileNameW(nullptr,file,MAX_PATH);
        if(!n || n>=MAX_PATH)return;
        std::wstring folder(file);
        folder.resize(folder.find_last_of(L'\\')+1);
        for(int i=0;i<5;i++){
            image[i].clear();
            FILE* f=nullptr;
            auto path=folder+keys[i]+L".pixel";
            if(_wfopen_s(&f,path.c_str(),L"rb"))continue;
            char line[32];
            while(image[i].size()<256 && fgets(line,sizeof(line),f)){
                if(strspn(line,".#*+X")!=16)break;
                image[i].append(line,16);
            }
            fclose(f);
            if(image[i].size()!=256)image[i].clear();
        }
    }
    void menu(HMENU parent,const Placement& layout){
        HMENU all=CreatePopupMenu();
        if(!all)return;
        const wchar_t* labels[]={L"Running Cat",L"Liquid Gauge",L"Fan",L"Signal Bars",L"Custom (.pixel)",L"None",L"Pixel Matrix",L"Memory Stack",L"Drive Lights"};
        refresh();
        for(int i=0;i<5;i++){
            if(!layout.visibleRow(i))continue;
            HMENU choices=CreatePopupMenu();
            if(!choices)continue;
            for(int v=0;v<=(i==4?Drive:Stack);v++){
                UINT flags=v==kind[i]?MF_CHECKED:MF_STRING;
                if(v==Custom && image[i].empty())flags|=MF_GRAYED;
                AppendMenuW(choices,flags,300+10*i+v,labels[v]);
            }
            AppendMenuW(all,MF_POPUP,reinterpret_cast<UINT_PTR>(choices),keys[i]);
        }
        AppendMenuW(parent,MF_POPUP,reinterpret_cast<UINT_PTR>(all),L"Pixel Icons");
    }
    int styleFor(int i) const {
        return kind[i]==Custom && image[i].empty()?defaults[i]:kind[i];
    }
    static unsigned cadence(int style,float value,bool demo){
        if(value<0 && !demo)return 0;
        if((style==Matrix || style==Stack) && demo)return 100;
        if(style==Drive && demo)return 240;
        if(style==Cat)return demo?75:pixel::period(value);
        if(style==Tank)return demo?150:value<5?0:value>=80?150:225;
        if(style==Fan){
            if(demo)return 50;
            if(value<.5f)return 0; // Matches a displayed reading of 0%.
            // Interpolate the rotation rate, not the frame duration.
            constexpr float load[]={0,5,10,20,45,75};
            constexpr float fps[]={0,2.5f,4,8,13,20};
            for(int i=1;i<6;i++){
                if(value<=load[i]){
                    float t=(value-load[i-1])/(load[i]-load[i-1]);
                    return unsigned(std::lround(1000.f/(fps[i-1]+t*(fps[i]-fps[i-1]))));
                }
            }
            return 50;
        }
        return 0;
    }
    template<typename Draw>
    void paint(int i,float value,unsigned phase,unsigned accent,Draw draw,
               const pixel::Palette& colors=pixel::terminal,int lights=0) const {
        if(value<0 || kind[i]==Off)return;
        int style=styleFor(i);
        auto dot=[&](int x,int y,unsigned color){draw(x,y,1,1,color);};
        switch(style){
        case Cat:
            if(value>=8){
                pixel::runner(phase,[&](int x,int y,int w,int h,unsigned c){draw(x-4,y,w,h,c);},colors);
            }else for(int y=0;y<16;y++) for(int x=0;x<16;x++){
                char ch=pixel::cat[y][x];
                if(ch!='.')dot(x,y,pixel::color(ch,colors));
            }
            break;
        case Tank:{
            draw(3,1,10,1,accent);draw(3,14,10,1,accent);
            draw(2,2,1,12,accent);draw(13,2,1,12,accent);
            int level=std::clamp(int(value*.1f+.5f),0,10);
            // Opposing crests keep the average fluid height tied to the reading.
            constexpr int wave[]={0,1,1,0,0,-1,-1,0};
            for(int x=0;x<8;x++){
                int h=level;
                if(level>0 && level<10)h+=wave[(x+phase)%8];
                if(h>0)draw(4+x,13-h,1,h,accent);
            }
            if(level>=3){
                for(int lane=0;lane<2;lane++){
                    int rise=(phase+lane*4)%(level+3);
                    int x=6+lane*3+((rise/2+lane)%2);
                    if(rise<level-1)dot(x,12-rise,colors.background);
                    else if(rise<level+1)dot(x,12-rise,colors.text);
                }
            }
            break;
        }
        case Drive:
            draw(2,2,12,1,accent);draw(2,13,12,1,accent);
            draw(1,3,1,10,accent);draw(14,3,1,10,accent);
            draw(2,8,12,1,colors.border);
            draw(4,5,8,1,colors.secondary);
            draw(4,10,3,2,lights&1?colors.highlight(accent):colors.divider);
            draw(9,10,3,2,lights&2?colors.text:colors.divider);
            break;
        case Fan:{
            // Precompute four orientations of a four-blade rotor once.
            static const auto blades=[]{
                std::array<std::array<unsigned char,256>,4> frames{};
                for(int f=0;f<4;f++)for(int y=0;y<16;y++)for(int x=0;x<16;x++){
                    int a=x*2-15,b=y*2-15,r=a*a+b*b;
                    auto& p=frames[f][y*16+x];
                    if(r>=185 && r<=230)p=1;
                    if(r<=8)p=3;
                    if(r>=18 && r<150 && std::cos(4*std::atan2(double(b),double(a))-1.57079632679*f+.008*r)>.06)p=2;
                }
                return frames;
            }();
            const auto& rotor=blades[phase%4];
            for(int k=0;k<256;k++)if(rotor[k])
                dot(k%16,k/16,rotor[k]==1?colors.secondary:rotor[k]==2?accent:colors.text);
            break;
        }
        case Stack:{
            // Three isometric layers. Each pair of columns is 1/24 of capacity.
            int filled=std::clamp(int(std::round(value*.24f)),0,24);
            for(int iLayer=0;iLayer<3;iLayer++){
                for(int n=0;n<8;n++){
                    const int x=n*2,ridge=std::min(n,7-n);
                    const int y=11-4*iLayer+ridge;
                    const bool lit=iLayer*8+n<filled;
                    draw(x,y,2,2,lit?accent:colors.divider);
                    if(iLayer==2){
                        draw(x,3-ridge,2,1,accent);
                        if(ridge>0)draw(x,4-ridge,2,2*ridge-1,lit?accent:colors.empty);
                    }
                }
            }
            break;
        }
        case Matrix:{
            float blocks=std::clamp(value,0.f,100.f)*.36f;
            for(int n=0;n<36;n++){
                unsigned color=n<int(blocks)?accent:n<blocks?colors.partial:colors.empty;
                draw((n%6)*3,15-(n/6)*3,2,2,color);
            }
            break;
        }
        case Bars:
            for(int n=0;n<4;n++)draw(1+4*n,11-3*n,2,3+3*n,value>n*25?accent:colors.divider);
            break;
        case Custom:
            for(int y=0;y<16;y++)for(int x=0;x<16;x++){
                char c=image[i][y*16+x];
                if(c!='.')dot(x,y,c=='X'?colors.text:c=='+'?colors.secondary:
                    c=='*' && (15-y)*100>=value*16?colors.divider:accent);
            }
            break;
        }
    }
};



