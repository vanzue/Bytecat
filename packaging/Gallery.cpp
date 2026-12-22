// Offline animation catalogue. Only fixture seeds, synthetic input, and sample
// readings. Never start the application, open a profile or watch the desktop.
#include "../host/Main.cpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace gallery {
using namespace pet;
using C=Companion;
using R=Reactions;
constexpr unsigned seeds[]={231,149,34,118}; // Curious, Shy, Affectionate, Playful
Cat fixture(unsigned seed=598){return fromSeed(seed,20260105);}
std::string ascii(const wchar_t* s){
    std::string result;
    for(;*s;++s){
        if(*s>127)throw std::runtime_error("expected an ASCII label");
        result+=char(*s);
    }
    return result;
}

// One row of metadata per take, followed in the raw file by its BGRA frames.
// A second track is the original 46 x 17 artwork, not today's monitor view.
struct Export {
    std::ofstream index{"obj/Gallery.tsv"},pixels{"obj/Gallery.bgra",std::ios::binary};
    Seat seat;
    Layer text;
    FlyingText trail;
    Export(){
        index.exceptions(std::ios::failbit|std::ios::badbit);
        pixels.exceptions(std::ios::failbit|std::ios::badbit);
    }
    void write(const unsigned* data,int count){pixels.write(reinterpret_cast<const char*>(data),count*4);}
    void record(const char* group,const std::string& title,const std::string& tag,const std::string& cue,
                unsigned duration,unsigned step,int w,int h,bool classic=false){
        index<<group<<'\t'<<title<<'\t'<<tag<<'\t'<<cue<<'\t'<<duration<<'\t'<<step<<'\t'<<w<<'\t'<<h<<'\t'<<classic<<'\n';
    }
    enum Format { Mini, Compare, Letters, Room };
    void clip(const char* group,const std::string& title,const std::string& tag,const std::string& cue,
              unsigned duration,const Cat& model,auto animate,Format format=Mini,unsigned step=Moves::step){
        int w=format==Room?Seat::W:format==Letters?176:88;
        int h=format==Room?Seat::H:format==Letters?172:86;
        record(group,title,tag,cue,duration,step,w,h,format==Compare);
        if(format==Letters && !text.init({0,0,w,h}))throw std::runtime_error("text layer");
        for(unsigned t=0;t<duration;t+=step){
            auto c=model;Scene s;s.mini=format!=Room;s.face.sky=C::Day;
            animate(s,c,t);seat.paint(c,s);
            if(format==Room)write(seat.pixels[0],w*h);
            else if(format==Letters){
                seat.scale(text.bytes,w,h,true);
                trail.draw(text,s.gesture,w/2,h/7,w/8,20);
                write(text.bytes,w*h);
            }else for(int y=0;y<h;y++)write(seat.pixels[y]+34,w);
            if(format==Compare){
                unsigned strip[46*17]{};
                C::paint(s.face,0,[&](int x,int y,unsigned rgb){
                    if(x>=0 && x<46 && y>=0 && y<17)strip[y*46+x]=0xff000000|rgb;
                },s.gesture,pixel::terminal,s.reaction,coat::Kind(c.look));
                write(strip,46*17);
            }
        }
    }
    void signatures(){
        constexpr const char* titles[][4]={
            {"Paw Inspector","Peekaboo","Blown Kiss","Air Five"},
            {"One Last Key","Secret Smile","Making Biscuits","Paper Plane"},
            {"Firefly Watch","Tail Blanket","Cheek Rub","Yarn Pounce"}};
        constexpr const char* tags[]={"High five","Typing pause","Quiet moment"};
        constexpr const char* cues[]={
            "Give a high five. This move follows paw contact, before the usual ending.",
            "Pause for 3–5 seconds after typing. Letter Block and Big Stretch take priority.",
            "Leave the awake cat undisturbed. The first opportunity comes after 30–46 seconds of calm."};
        static_assert(std::size(seeds)==std::size(natures) && std::size(titles)==Moves::None);
        for(unsigned m=0;m<Moves::None;m++)for(unsigned n=0;n<std::size(seeds);n++){
            auto c=fixture(seeds[n]);if(c.nature!=n)throw std::runtime_error("personality fixture changed");
            clip("Signature moves",titles[m][n],ascii(natures[n])+" · "+tags[m],cues[m],Moves::duration,c,
                [=](Scene& s,Cat&,unsigned t){s.move=Moves::Frame::preview(m*Moves::slot+t);});
        }
    }
    void reactions(){
        struct Label {R::Kind kind;const char* tag;const char* trigger;};
        constexpr Label events[]={
            {R::Fast,"Keyboard","12 merged typing pulses in two seconds."},
            {R::Stretch,"Keyboard","Stop typing for eight seconds after a fast burst."},
            {R::Stars,"Pointer","Reverse direction horizontally four times in 1.5 seconds, moving at least 26 pixels per leg."},
            {R::Yawn,"Late night","20 active minutes between 11 PM and 5 AM, local time."},
            {R::Coffee,"Break","Pause for at least three seconds after 50 active minutes."},
            {R::Wave,"Return","Come back after at least ten minutes away. Your first return can leave a gift."},
            {R::RamSpill,"Memory","RAM reaches 90%. It must drop below 85% before this can repeat."},
            {R::VramSpill,"Graphics memory","VRAM reaches 90%. It must drop below 85% before this can repeat."},
            {R::Sing,"Music","A Windows media session starts playing. The animation itself is silent."},
            {R::Plug,"Power","AC power reconnects."},
            {R::Unplug,"Power","AC power disconnects."},
            {R::LowBattery,"Power","Battery falls below 15% while unplugged. This resets at 20% or on AC power."},
            {R::Offline,"Network","Windows reports no internet access for three consecutive samples after a connection."},
            {R::Online,"Network","Windows reports restored internet access for three consecutive samples."},
            {R::Moving,"Disk","System disk activity reaches 85% for five consecutive samples."},
            {R::FullDisk,"Disk","Less than 5% free space remains on the Windows volume."},
            {R::Cooling,"GPU","GPU temperature is at least 82°C for five consecutive one-second samples."},
            {R::Letter,"Keyboard","Pause for 3–5 seconds after four merged typing pulses in two seconds. The live toy cycles through C, A and T, not your text."}};
        static_assert(std::size(events)==R::Count);
        unsigned seen=0;
        for(auto [kind,tag,trigger]:events){
            if(seen&(1u<<kind))throw std::runtime_error("duplicate reaction");
            seen|=1u<<kind;
            auto info=R::scenes[kind];
            std::string cue=trigger;
            if(info.cooldown){
                bool minutes=info.cooldown%60000==0;
                cue+=" Cooldown: "+std::to_string(info.cooldown/(minutes?60000:1000))+(minutes?" min.":" s.");
            }
            clip("Special reactions",ascii(info.name),tag,cue,info.duration,fixture(),[=](Scene& s,Cat&,unsigned t){
                s.reaction=R::frame(kind,t);
            },Compare);
        }
    }
    void moods(){
        constexpr const char* titles[]={"Alert","Curious","Focus","Hot","Proud","Drowsy","Asleep","Welcome"};
        constexpr const char* cues[]={
            "The resting expression between interactions.","CPU or GPU reaches 15% for two consecutive samples.",
            "CPU or GPU reaches 40% for three samples. The desktop face is very close to Alert; compare the classic face.",
            "CPU or GPU reaches 85% for three samples, or RAM reaches 92% or VRAM 96% for eight. This does not measure heat.",
            "A brief smile after three easy samples following heavy activity.",
            "One idle minute under light load, or 15 seconds at night.","Three minutes away under light load. Look for the slow breathing and the little Z.",
            "Heart eyes for two seconds at launch or four seconds after at least three minutes away."};
        static_assert(std::size(titles)==C::Count && std::size(cues)==C::Count);
        C demo;demo.demo=1000;
        for(int i=0;i<C::Count;i++)clip("Expressions",titles[i],"Daily mood",cues[i],C::sceneMs,fixture(),
            [&](Scene& s,Cat&,unsigned t){s.face=demo.pose(demo.demo+i*C::sceneMs+t);},Compare,50);
    }
    void interaction(){
        clip("Input","Follow the Pointer","Eight directions","Move the pointer. The gaze centers about 0.6 seconds after movement stops.",4050,fixture(),
            [](Scene& s,Cat&,unsigned t){s.gesture=Interaction::example(t);},Compare);
        for(int mode:{0,2,Interaction::typedMode}){
            Interaction keys;keys.generator.seed(123);keys.setLetters(mode);
            clip("Input",!mode?"Typing Paws":mode==2?"Flying Letters":"Typed Here",mode?"Letter trail":"Keyboard",
                !mode?"Paws alternate with typing pulses. Flying letters are off.":mode==2?
                "Random glyphs follow typing rhythm. Random bursts uses the same motion for just the first three seconds of a 30-second window.":
                "Only the focused Settings field can show literal text. This example uses a scripted BYTECAT, never input from other apps.",
                3000,fixture(),[&](Scene& s,Cat&,unsigned t){
                    unsigned now=10000+t;
                    if(t%300==0 && t<2100){keys.tap(now);if(mode==Interaction::typedMode)keys.typed(U"BYTECAT"[t/300],now);}
                    s.gesture=keys.pose(now);
                },mode?Letters:Compare);
        }
        constexpr const char* hello[]={"Investigating Lean","Hesitant Paw","Heart Eyes","Double Hop"};
        for(unsigned n=0;n<4;n++)clip("Greetings",hello[n],ascii(natures[n]),"Click the desktop cat or give a high five from the tray. This isolates the greeting before the signature and ending.",
            1350,fixture(seeds[n]),[](Scene& s,Cat&,unsigned t){if(t<Moves::greeting)s.touch=t;});
        constexpr const char* endings[]={"Tail Flick","Slow Blink","Nuzzle","Soft Tail Flick","Wink","Small Nuzzle","Quiet Finish"};
        for(int i=0;i<7;i++)clip("High-five endings",endings[i],i<3?"Full gesture":i<6?"Soft gesture":"Rest",
            "A five-touch shuffle includes two favorites, one softer version, a different habit and a quiet finish. This preview skips the middle signature.",
            Moves::touchMs+375,fixture(),[i](Scene& s,Cat&,unsigned t){s.touch=t;s.ending=i;});
    }
    void quiet(){
        clip("Quiet gestures","Blink","At rest","An occasional quick blink between gestures.",1600,fixture(),
            [](Scene& s,Cat&,unsigned t){s.face.blink=t>=650 && t<790;},Mini,20);
        clip("Quiet gestures","Ear Twitch","At rest","Look at the tips of the ears during a quiet moment.",1800,fixture(),
            [](Scene& s,Cat&,unsigned t){s.face.twitch=t>=750 && t<1000;},Mini,50);
        constexpr const char* titles[]={"Tail Lift","Long Blink","Resting Nuzzle","Side Glance","Bashful Blink","Familiar Hearts","Little Bounce"};
        for(int i=0;i<7;i++){
            unsigned n=i<3?0:i-3;
            clip("Quiet gestures",titles[i],i<3?"Favorite habit":ascii(natures[n]),i<3?
                "A seed-selected habit on the one-second idle clock. It yields to activity and sleep.":i==5?
                "An affectionate cat may show heart eyes after a reunion and a shared coffee or song.":"A small temperament-specific movement while awake and undisturbed.",
                4000,fixture(seeds[n]),[i](Scene& s,Cat& c,unsigned t){
                    if(i<3)c.habit=i;
                    if(i==5){c.given=c.met;c.reunited=c.duet=1;}
                    // Select the existing idle phase without waiting for the real clock.
                    unsigned interval=17+(c.seed>>8)%15;
                    s.ambient=true;s.face.beat=(i<3?interval-1:4)+t/1000-c.seed;
                },Mini,1000);
        }
    }
    void memories(){
        clip("Memories","The Returning Gift","Four examples · Time cut","A first high five or return leaves a gift. On another day it sits between the ears. Four different cats show fish, clover, yarn and star; each cat keeps its own gift.",
            12000,fixture(),[](Scene& s,Cat& c,unsigned t){
                c=fixture(seeds[t/3000]);c.gift=t/3000;c.given=c.met;t%=3000;
                if(t<1350)s.touch=t;
                s.hat=t>=1500;
            });
        auto c=fixture(seeds[1]);c.given=c.met;c.reunited=c.duet=1;c.coffee=2;
        clip("Memories","A Familiar Paw","Shy · Reunion","After a reunion and a shared song or coffee, a shy cat hesitates for less time and offers a heart.",
            Moves::touchMs,c,[](Scene& s,Cat&,unsigned t){s.touch=t;});
        clip("Memories","Coffee for Two","Shared coffee","A later coffee break can bring a second cup.",R::scenes[R::Coffee].duration,c,
            [](Scene& s,Cat&,unsigned t){s.reaction=R::frame(R::Coffee,t);});
        clip("Memories","A Song Remembered","Window seat · Detail","After singing along, a small music memento remains in the scene. This cut shows it in all four rooms.",
            6000,c,[](Scene& s,Cat&,unsigned t){s.background=backdrop::Kind(t/1500);s.face.sky=C::Sunset;},Room,1500);
        clip("Memories","Anniversary","Calendar · Detail","On the anniversary of the first meeting, look for the heart, sparkles and cake. This is a scene detail, not a timed reaction.",
            3000,c,[](Scene& s,Cat&,unsigned t){s.anniversary=true;s.face.blink=t>=1250 && t<1400;},Mini,50);
    }
    void scenery(){
        constexpr auto cue="Dawn at 05:00, day at 08:00, sunset at 17:00 and night at 20:00. Local time, compressed here.";
        for(int i=0;i<backdrop::Count;i++)clip("Light & sky",ascii(backdrop::names[i]),"Window seat · Time cut",cue,
            6000,fixture(),[i](Scene& s,Cat&,unsigned t){s.background=backdrop::Kind(i);s.face.sky=C::Sky(t/1500);},Room,1500);
        record("Light & sky","Sky Clock","Monitor · Time cut",cue,6000,375,16,17);
        for(unsigned i=0;i<16;i++){
            unsigned tile[17*16]{};
            C::paint({C::Alert,C::Sky(i/4),i,false,false},2,[&](int x,int y,unsigned rgb){
                if(x<31 || x>=47 || y<0 || y>=17)throw std::runtime_error("sky bounds");
                tile[y*16+x-31]=rgb|0xff000000;
            });
            write(tile,16*17);
        }
    }
    void icons(){
        using S=Sprites;
        struct Icon {int kind,metric;const char* title;const char* cue;};
        constexpr Icon icons[]={
            {S::Cat,0,"Running Cat","The CPU and tray runner rest below 8% and speed up with load. Shown here at 75 ms per frame."},
            {S::Tank,1,"Liquid Gauge","Waves and bubbles follow memory use. The sample level rises and falls."},
            {S::Fan,2,"Fan","A four-frame fan speeds up with GPU activity. Shown here at 10% load."},
            {S::Bars,0,"Signal Bars","Four bars fill as the selected reading rises."},
            {S::Matrix,3,"Pixel Matrix","A six-by-six grid fills from the bottom up."},
            {S::Stack,3,"Memory Stack","Three layers fill in 24 steps as usage rises."},
            {S::Drive,4,"Drive Lights","Left for reads and right for writes. The demo alternates the two lights."},
            {S::Custom,0,"Processor Chip","The supplied CPU.pixel artwork fills from below."},
            {S::Custom,1,"Flask","The supplied RAM.pixel artwork fills from below."},
            {S::Custom,2,"Display","The supplied GPU.pixel artwork fills from below."}};
        S sprite;
        for(auto [kind,row,title,cue]:icons){
            sprite.kind[row]=kind;
            if(kind==S::Custom){
                std::ifstream file("assets/"+ascii(S::keys[row])+".pixel");
                std::string line;
                while(file>>line)sprite.image[row]+=line;
                if(sprite.image[row].size()!=256)throw std::runtime_error("invalid pixel file");
            }
            unsigned step=S::cadence(kind,kind==S::Fan?10.f:80.f,kind==S::Drive);
            if(!step)step=100;
            unsigned count=kind==S::Cat?32:kind==S::Fan?12:kind==S::Drive?12:48;
            record("Monitor icons",title,kind==S::Custom?"Custom sample":"Built-in",cue,step*count,step,24,20);
            for(unsigned k=0;k<count;k++){
                unsigned tile[24*20]{};
                float v=kind==S::Cat?80.f:kind==S::Fan?10.f:100.f*(1-std::abs(24-int(k))/24.f);
                sprite.paint(row,v,k,pixel::terminal.accent[row%4],[&](int x,int y,int w,int h,unsigned color){
                    for(int a=x+4;a<x+w+4;a++)for(int b=y+2;b<y+h+2;b++){
                        if(a<0 || a>=24 || b<0 || b>=20)throw std::runtime_error("icon bounds");
                        tile[b*24+a]=color|0xff000000;
                    }
                },pixel::terminal,1+k%3);
                write(tile,24*20);
            }
        }
    }
};
}
int main(){
    try{
        gallery::Export out;
        out.signatures();out.reactions();out.moods();out.interaction();out.quiet();out.memories();out.scenery();out.icons();
        out.index.close();out.pixels.close();
    }catch(const std::exception& err){fprintf(stderr,"Gallery: %s\n",err.what());return 1;}
    return 0;
}
