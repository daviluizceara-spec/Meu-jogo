#define SDL_MAIN_HANDLED
#include "../ldtk.h"
#include "../sound.h"
#include <cassert>
#include <chrono>

using namespace Ruins;
namespace A = Audio;
static Sound s;
static Motion m;
static Combat c;
static Journey j;
static int16_t samples[1920];

static int peak(int count) {
    int p=0;
    for(int i=0;i<count*2;++i)
        p=std::max(p,abs(int(samples[i])));
    return p;
}
static void advanceAudio(int n){
    while(n-->0)
        s.mixFrames(samples,800);
}
static void tick(Input in={},Cut cut=Cut::None,bool use=false){
    j.step(c,m,in,cut,use);
    s.update(m,c,j);
    s.mixFrames(samples,400);
    c.sounds=0;
}
static void enter(int room,int x,int y,int flags=0){
    j.flags=flags;
    j.enter(c,m,room,x,y,true);
    j.fade=0;
    j.leaving=false;
    c.sounds=0;
    s.update(m,c,j);
}
static int voices(int key,A::Bus bus){
    int found=0;
    for(auto &v:s.mixer.voices)
        found+=v.active() && v.key==key && v.bus==bus;
    return found;
}
static void footsteps(){
    j.learned=Abilities::legacy;
    enter(Spring,288,1456);
    unsigned steps=s.mixer.started[A::Movement];
    for(int i=0;i<240;++i)
        tick();
    assert(steps==s.mixer.started[A::Movement]);
    for(auto cut:{Cut::Across,Cut::Up,Cut::Down}){
        for(int i=1;i<=120;++i){
            tick({},i==1?cut:Cut::None);
            if(i<4)
                assert(!voices(A::Slash,A::CombatFx));
            if(i==4)
                assert(voices(A::Slash,A::CombatFx)==1 && c.action.tick==4);
        }
    }
    auto surface=[&](int x,int y,A::Clip clip){
        enter(Spring,x,y);
        m.vx=410;
        m.feet[0].plantedX=x;
        m.feet[0].planted=true;
        s.update(m,c,j);
        assert(voices(clip,A::Movement)==1);
        auto n=s.mixer.started[A::Movement];
        s.update(m,c,j);
        assert(s.mixer.started[A::Movement]==n);
        m.feet[0].planted=false;
        s.update(m,c,j);
        m.grounded=false;
        m.feet[1].planted=true;
        s.update(m,c,j);
        assert(s.mixer.started[A::Movement]==n);
        m.grounded=true;
        ++m.landings;
        s.update(m,c,j);
        assert(voices(A::Land,A::Movement)==1 && voices(clip,A::Movement)==2);
        advanceAudio(60);
    };
    surface(624,1456,A::Limestone);
    surface(1024,1408,A::Wood);
    surface(1920,2784,A::Shale);
    enter(Canal,925,2336);
    assert(A::Environment::surface(m,m.x)==A::Shale);
    puts("No idle or airborne footfalls, three surfaces, one landing, three slashes at animation tick 4");
}
static void actions(){
    enter(Spring,624,1456);
    tick({},Cut::None,true);
    assert(j.wait && voices(A::Rest,A::Ambience)==1);
    enter(Spring,1024,1408);
    tick({},Cut::None,true);
    assert(!voices(A::Ferry,A::Ambience));
    enter(Spring,1024,1408,Ferry);
    tick({},Cut::None,true);
    assert(j.leaving && voices(A::Ferry,A::Ambience)==1);
    enter(Spring,3344,1664,Victory);
    tick({},Cut::None,true);
    assert(j.leaving && voices(A::Winch,A::Ambience)==1);
    enter(Spring,2576,480,Victory);
    tick({},Cut::None,true);
    assert((m.flags&Plume) && voices(A::Pickup,A::CombatFx)==1);

    // Optional voice page arrives without modifying the Portuguese narrative.
    assert(s.narration[0][0][0].read("audio/nascente/efeitos/coleta.wav"));
    auto portuguese=Tale::people[0].nodes[0].line[0];
    j.book.npc=0; j.book.node=0; j.book.page=0;
    s.update(m,c,j);
    assert(voices(100,A::Dialogue)==1);
    s.update(m,c,j);
    assert(voices(100,A::Dialogue)==1);
    advanceAudio(3);
    assert(s.mixer.duck<.58f && !strcmp(portuguese,Tale::people[0].nodes[0].line[0]));
    j.book.close();
    s.update(m,c,j);
    advanceAudio(140);
    assert(!voices(100,A::Dialogue) && s.mixer.duck>.99f);
    puts("Rest, ferry, lift, Lume, one narration trigger per page and combat-independent ducking");
}
static void space(){
    auto left=A::pan(-420,0,1400,false),right=A::pan(420,0,1400,false);
    auto blocked=A::pan(420,0,1400,true);
    assert(left.gain.left>left.gain.right && right.gain.right>right.gain.left);
    assert(blocked.gain.right<right.gain.right*.5f && blocked.tone<right.tone);
    assert(A::pan(1600,0,1400,false).gain.left==0);
    enter(Canal,2400,2070);
    assert(s.world.beds[A::Water].target.left<s.world.beds[A::Water].target.right);
    enter(Canal,3880,2320);
    assert(s.world.beds[A::Water].target.left>s.world.beds[A::Water].target.right);
    auto shallows=s.config.zone(0,Spring,1320,2050);
    auto cistern=s.config.zone(0,Spring,1930,2480);
    assert(cistern.wet>shallows.wet && cistern.damping<shallows.damping);

    A::Reverb echo;
    echo.current=echo.target={.26f,.58f,.23f};
    auto dry=echo.apply({12000,0});
    assert(dry.left==0);
    int taps=0;
    for(int i=0;i<9000;++i){
        auto x=echo.apply({});
        taps+=fabsf(x.left)+fabsf(x.right)>1.f;
    }
    assert(taps>50);
    for(int id=A::Cave;id<=A::Embers;++id){
        const auto &w=s.bank[id];
        assert(w.pcm);
        int delta=std::max(abs(int(w.pcm[w.frames-1].l)-w.pcm[w.lap].l),
                           abs(int(w.pcm[w.frames-1].r)-w.pcm[w.lap].r));
        printf("Loop %d seam %d/32768\n",id,delta);
        assert(delta<1024);
    }
    puts("Position, distance, occlusion, configurable reverb and four ambient seams");
}
static void music(){
    enter(Spring,288,1456);
    advanceAudio(180);
    auto &score=s.score;
    auto foreground=score.foreground;
    auto tag=score.lanes[foreground].current;
    int playhead=score.age;
    enter(Canal,3000,2336);
    advanceAudio(15);
    assert(score.foreground==foreground && score.lanes[foreground].current==tag && score.age>playhead);
    enter(Garden,1100,2300);
    advanceAudio(18);
    assert(score.lanes[0].gain>0 && score.lanes[1].gain>0);
    advanceAudio(142);
    assert(score.lanes[score.foreground].track()==A::Score::Roots);
    auto location=level(Shrine).find(Throne);
    j.enter(c,m,Shrine,location->x,location->y,true,true);
    c.boss.state=Guardian::Stalk;
    m.time=12;
    s.update(m,c,j);
    advanceAudio(150);
    auto normal=score.drive;
    c.boss.second=true;
    m.time+=.1f;
    s.update(m,c,j);
    advanceAudio(120);
    assert(score.lanes[score.foreground].track()==A::Score::Guardian && score.drive>normal+.25f);
    enter(Spring,288,1456);
    advanceAudio(160);
    assert(score.lanes[score.foreground].track()==A::Score::Spring);
    score.age=54*A::sampleRate;
    advanceAudio(112);
    assert(score.door==0);
    score.age=72*A::sampleRate-800;
    advanceAudio(120);
    assert(score.door>.99f);
    puts("Audio-clock continuity in one biome, crossfade across biomes, boss phases and intentional gap");
}
static void mixing(){
    A::Mixer mix;
    static int16_t loud[512];
    std::fill_n(loud,512,32500);
    for(int i=0;i<32;++i)
        mix.play(loud,512,i,A::Movement,1,{{1,1},1},1,255);
    mix.play(loud,512,41,A::CombatFx,9,{{1,1},1},1,255);
    assert(mix.replaced>0 && mix.started[A::CombatFx]==1);
    int maxOut=0;
    for(int i=0;i<450;++i){
        A::Stereo accum[A::Buses]{};
        auto out=mix.voicesSample(accum);
        maxOut=std::max(maxOut,int(A::Mixer::peak(out.left)));
    }
    assert(maxOut>24100 && maxOut<29100);
    s.volumes(0,100,100);
    advanceAudio(1);
    assert(s.mixer.master==0);
    advanceAudio(1);
    assert(peak(800)==0);
    s.volumes(100,100,100);
    s.setBus(A::Cinematic,0);
    s.film=&s;
    s.readFilm=[](void *,int16_t *out,int n){std::fill_n(out,n*2,500);};
    advanceAudio(1);
    assert(peak(800)==0);
    s.setBus(A::Cinematic,1);
    s.volumes(50,70,40);
    advanceAudio(1);
    assert(samples[0]==250);
    s.film=nullptr;
    s.volumes(100,100,100);
    unsigned bytes=0;
    for(auto &b:s.bank)
        bytes+=b.frames*sizeof(A::PcmFrame);
    printf("Clipping stress peak %d/32768; cached effects and beds %u bytes; Sound state %zu bytes\n",
           maxOut,bytes,sizeof(Sound));
}
static void timing(){
    using Clock=std::chrono::steady_clock;
    double times[600];
    for(int i=0;i<600;++i){
        s.trigger(Guardian::Impact|Vespera::Slice|Nacar::Pierce,100);
        auto begin=Clock::now();
        s.mixFrames(samples,512);
        times[i]=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    }
    std::sort(times,times+600);
    printf("Mixer 512 stereo frames: median %.3f ms, p95 %.3f ms on this host\n",times[300],times[570]);
}
static void realtime(){
    assert(SDL_Init(0)==0 && s.start());
    enter(Spring,288,1456);
    SDL_Delay(2800);
    s.lock();
    assert(s.score.lanes[s.score.foreground].gain>.95f);
    unsigned missing=0;
    for(auto &lane:s.score.lanes)
        missing+=lane.underruns;
    s.unlock();
    enter(Garden,2040,2128);
    SDL_Delay(2800);
    s.lock();
    assert(s.score.lanes[s.score.foreground].track()==A::Score::Roots);
    for(auto &lane:s.score.lanes)
        assert(lane.underruns==0);
    s.unlock();
    assert(!missing);
    puts("Live SDL streaming and crossfade on a worker: no underruns");
}
int main(int argc,char **){
    assert(world().load(nullptr) && s.load());
    if(argc>1){
        realtime();
        return 0;
    }
    footsteps();
    actions();
    space();
    music();
    mixing();
    timing();
}
