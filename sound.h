#pragma once
#include "audio_world.h"
#include "vivo_sites.h"
#include <string>
#include <vector>

struct Sound {
    Audio::Config config;
    Audio::Mixer mixer;
    Audio::Score score;
    Audio::Environment world;
    Audio::Wave bank[Audio::Clips], narration[4][11][2];
    std::vector<int16_t> combatBank[unsigned(CombatFeedback::Clip::Count)];
    bool combatClips=false,bossClips=false;
    Audio::Wave bossWater, habitat[5], runningWater;
    Audio::Environment::Bed habitatBed[5];
    int habitatNow=-1, habitatOut=-1;

    void livingAmbience(const Motion &m) {
        int next=m.sanctum?-1:Vivo::profile(m.site);
        if(next!=habitatNow) {
            if(habitatOut>=0 && habitatOut!=next) habitatBed[habitatOut].gain={};
            habitatOut=habitatNow;
            habitatNow=next;
        }
        if(habitatOut>=0) habitatBed[habitatOut].target={};
        if(habitatNow<0) return;
        auto gain=.69f*localVolume;
        habitatBed[habitatNow].target={gain,gain};
        for(auto &bed:world.beds) bed.target={};
        unsigned count=0;
        const auto *water=Vivo::waterSources(m.site,count);
        for(unsigned i=0;i<count;++i) {
            const auto &p=water[i];
            const float dx=p.x-m.x;
            const float y=limit(m.y-110,float(p.lip),float(p.basin));
            auto where=Audio::pan(dx,y-(m.y-110),1100,!m.clearLine(m.x,m.y-110,p.x,y));
            auto &target=world.beds[Audio::Water].target;
            target=target+where.gain*(.32f*localVolume);
        }
        auto &target=world.beds[Audio::Water].target;
        target={std::min(.62f,target.left),std::min(.62f,target.right)};
    }
    std::vector<int16_t> bossBank[Forgotten::Sounds];
    static constexpr int length=17280;
    int16_t clips[21][length]{};
    SDL_AudioDeviceID device=0;
    void *film=nullptr;
    void (*readFilm)(void *,int16_t *,int)=nullptr;
    float regionGain=1, localVolume=1, general=1, music=1, effects=1;
    float listenerX=0, listenerY=0;
    int site=-2, falls=0, lastWall=0, flags=0, energy=0, bell=0;
    int speaker=-1, node=0, page=0, lastDiscovery=0, lastNotice=0;
    bool arena=false, feet[2]{}, rested=false, leaving=false, dashing=false;
    float wallClock=-100, lastLume=-100, sceneryAt=0;
    unsigned interactiveCue=0;
    bool ready=false;

    ~Sound(){if(device) SDL_CloseAudioDevice(device);}
    void lock(){if(device) SDL_LockAudioDevice(device);}
    void unlock(){if(device) SDL_UnlockAudioDevice(device);}
    static int16_t bakeSample(float value) { return int16_t(limit(value,-28400,28400)); }

    bool load() {
        if(ready)
            return true;
#ifdef PS4
        config.read("/app0/audio.cfg");
        mixer.cap=12;
#elif defined(_WIN32)
        auto dir=SDL_GetBasePath();
        std::string settings=std::string(dir?dir:"")+"audio.cfg";
        SDL_free(dir);
        config.read(settings.c_str());
#else
        config.read("audio.cfg");
#endif
        constexpr const char *name[]={
            "audio/runtime/caverna.wav","audio/runtime/agua.wav","audio/runtime/vento.wav",
            "audio/runtime/brasas.wav","audio/nascente/efeitos/passo_calcario.wav",
            "audio/nascente/efeitos/passo_xisto_molhado.wav","audio/nascente/efeitos/passo_madeira.wav",
            "audio/nascente/efeitos/aterrissagem.wav","audio/nascente/efeitos/ataque_ar.wav",
            "audio/nascente/efeitos/impacto.wav","audio/nascente/efeitos/inimigo_pedra.wav",
            "audio/nascente/efeitos/inimigo_voador.wav","audio/nascente/efeitos/descanso.wav",
            "audio/nascente/efeitos/balsa.wav","audio/nascente/efeitos/guincho.wav",
            "audio/nascente/efeitos/coleta.wav","audio/runtime/manto.wav","audio/runtime/gota.wav"
        };
        static_assert(sizeof name/sizeof *name==Audio::Clips,"effect manifest");
        for(int i=0;i<Audio::Clips;++i)
            if(!bank[i].read(name[i]) && i!=Audio::Wind && i!=Audio::Embers && i!=Audio::Cloth && i!=Audio::Drip)
                return false;
        for(int i=Audio::Cave;i<=Audio::Embers;++i)
            if(bank[i].pcm)
                bank[i].splice(i==Audio::Water?110:320);
        constexpr const char *names[]={"assets/vivo/nascente.wav","assets/vivo/xisto.wav",
            "assets/vivo/arquivo.wav","assets/vivo/jardim.wav","assets/vivo/santuario.wav"};
        for(int i=0;i<5;++i) if(!habitat[i].read(names[i])) return false;
        if(!runningWater.read("assets/vivo/agua.wav")) return false;
        loadNarration();
        combatClips=loadCombatClips();
        bossClips=loadBossClips();
        if(bossWater.read("assets/forgotten-water.wav"))bossWater.splice(265);
        ready=score.available();
        refreshVolumes();
        for(int i=0;i<Audio::Buses;++i)
            mixer.gain[i]=mixer.target[i];
        for(int i=0;i<2;++i) {
#ifdef PS4
            const char *path=i?"/app0/audio/impact.pcm":"/app0/audio/whoosh.pcm";
#else
            const char *path=i?"audio/impact.pcm":"audio/whoosh.pcm";
#endif
            Data f(path);
            if(!f.read(clips[i],sizeof clips[i]))
                return ready=false;
        }
        // Render the moth once, outside the real-time callback. Filtered air, wing
        // pulses and inharmonic chitin resonances have separate envelopes.
        unsigned seed = 91;
        float air = 0, low = 0;
        for (int i = 0; i < length; i++) {
            float u = float(i) / length, t = i / 48000.f;
            seed = seed * 1664525u + 1013904223u;
            float noise = (seed >> 16) / 32768.f - 1;
            air += .36f * (noise - air);
            low += .044f * (noise - low);
            float wave = air - low, env = sinf(3.14159265f * u);
            float wing = .55f + .45f * cosf(160 * t + 82 * t * t);
            float ripple = .5f + .5f * cosf(102 * t + 4 * sinf(17 * t));
            float rasp = sinf(3960 * t + 1.7f * sinf(320 * t) + u * 17);
            clips[2][i] = bakeSample(env * ripple * (4400 * rasp + 10200 * wave + 2400 * sinf(5981 * t)));
            clips[3][i] = bakeSample(
                env * (18100 * low + 4400 * wing * sinf(t * (945 + 1800 * u)) + 5100 * wave * ripple));
            clips[4][i] =
                bakeSample(env * (15100 * wave + 17200 * low + 4800 * sinf(2090 * t - 750 * u * u) * wing));
            clips[5][i] =
                bakeSample((1 - u) * (1 - u) * (9100 * sinf(6225 * t) + 5300 * sinf(9693 * t) + 8800 * wave));
            clips[6][i] = bakeSample(
                env * (6100 * sinf(t * (2530 - 930 * u)) + 3200 * sinf(3571 * t) + 11500 * wave * wing));
            // Low chitin thump, flapping membrane and a shower of resonant scales.
            clips[7][i] = bakeSample((1 - u) * (1 - u) *
                                  (14400 * sinf(805 * t - 114 * u * u) + 11300 * low + 2700 * rasp));
            clips[8][i] = bakeSample(env * ripple * ripple * (19200 * wave + 9000 * low));
            // A rising breath and a glass resonance when the heal actually commits.
            clips[10][i] = bakeSample(env * (6100 * wave + 3000 * sinf(t * (1520 + 960 * u))));
            clips[11][i] =
                bakeSample(env * (5700 * sinf(4167 * t) + 3100 * sinf(6372 * t) + 2400 * sinf(9103 * t)));
            // Nacar: paired water clicks, a suction chirr, a pressurized jet and cracking glass.
            float click = 0;
            for (int j = 0; j < 3; ++j) {
                float life = u - j * .25f;
                if (life >= 0)
                    click += sinf((1480 + 310 * j) * life + 610 * life * life) * expf(-19 * life);
            }
            clips[12][i] = bakeSample(13800 * click);
            clips[13][i] =
                bakeSample(env * (5600 * sinf(t * (3150 + 2450 * u) + 3 * sinf(t * 53)) + 10400 * wave * u));
            clips[14][i] = bakeSample((1 - u) * (1 - u) * (21800 * wave + 6400 * sinf(t * (3650 - 1510 * u))));
            clips[15][i] = bakeSample(6100 * click +
                                   (1 - u) * (6400 * sinf(8342 * t) + 3800 * sinf(6172 * t) + 6900 * wave));
            // Five original non-musical transients: suspended bronze, scraped
            // steel, slab impact, splitting shell and falling masonry.
            float decay = expf(-3.7f * u), scrape = sinf(3720 * t + 3 * sinf(178 * t) + t * 2100 * u);
            clips[16][i] = bakeSample(decay * (8400 * sinf(1280 * t) + 6300 * sinf(2192 * t) +
                                            3900 * sinf(3441 * t) + 6200 * wave));
            clips[17][i] = bakeSample(env * (12800 * wave + 2900 * scrape + 6800 * low));
            clips[18][i] = bakeSample(decay * (13700 * sinf(t * (770 - 355 * u)) + 13200 * wave + 14800 * low));
            clips[19][i] =
                bakeSample(env * (19700 * low + 10200 * wave + 4900 * sinf(1990 * t + 1.7f * sinf(83 * t))));
            clips[20][i] =
                bakeSample(env * (24000 * low + 12400 * wave * wing + 4500 * sinf(890 * t - 220 * t * u)));
            float shards = 0;
            for (int j = 0; j < 6; j++) {
                float life = u - j * .117f;
                if (life >= 0)
                    shards += sinf((2351 + 997 * j + 83 * j * j) * life) * expf(-life * 9);
            }
            clips[9][i] = bakeSample((1 - u) * (7200 * shards + 8700 * wave));
        }
        return ready;
    }
    bool loadBossClips() {
#ifdef PS4
        Data data("/app0/assets/forgotten-sfx.bin");
#else
        Data data("assets/forgotten-sfx.bin");
#endif
        char magic[4];
        uint32_t count=0;
        if(!data.read(magic,4)||memcmp(magic,"G17A",4)||!data.read(&count,4)||count!=Forgotten::Sounds)return false;
        for(auto &clip:bossBank){
            uint32_t n=0;
            if(!data.read(&n,4)||!n||n>144000||n*2>data.remaining())return false;
            clip.resize(n);
            if(!data.read(clip.data(),n*2))return false;
        }
        return data.remaining()==0;
    }
    void bossCue(int event,const Motion &m,const Guardian &b,float gain) {
        using namespace Forgotten;
        SoundId id=snd_sino;
        if(event==26&&(b.state==Guardian::Fall||b.state==Guardian::Gone))id=snd_cristal;
        if(event==27)id=snd_aviso_polearm;
        if(event==28){
            constexpr SoundId impacts[]={snd_corte_arco,snd_corte_arco,snd_impacto_pedra,snd_raizes,snd_projetil,snd_golpe_area};
            id=impacts[b.move];
        }
        if(event==29)id=snd_raizes;
        if(event==30)id=snd_colapso;
        const auto &pcm=bossBank[id];
        auto where=location(nullptr,b.x,b.y-170,2440);
        if(event==26||event>=29)where={{.9f,.9f},1};
        mixer.play(pcm.data(),int(pcm.size()),470+id,Audio::CombatFx,config.priority[Audio::CombatFx]+3,where,.71f*gain,256);
    }
    bool loadCombatClips() {
#ifdef PS4
        Data file("/app0/assets/combat-sfx.bin");
#else
        Data file("assets/combat-sfx.bin");
#endif
        char tag[4];
        uint32_t n=0;
        if (!file.read(tag,4) || memcmp(tag,"C14A",4) || !file.read(&n,4) ||
            n!=unsigned(CombatFeedback::Clip::Count)) return false;
        for (auto &clip:combatBank) {
            uint32_t frames=0;
            if (!file.read(&frames,4) || !frames || frames>72000 ||
                frames*sizeof(int16_t)>file.remaining()) return false;
            clip.resize(frames);
            if (!file.read(clip.data(),frames*sizeof(int16_t))) return false;
        }
        return file.remaining()==0;
    }
    void loadNarration() {
#ifdef PS4
        Data manifest("/app0/audio/runtime/vozes.txt");
#else
        Data manifest("audio/runtime/vozes.txt");
#endif
        char line[96];
        int offset=0;
        char ch;
        while(manifest.read(&ch,1)){
            if(ch!='\n'){
                if(offset+1>=sizeof line)
                    return;
                line[offset++]=ch;
                continue;
            }
            line[offset]=0;
            offset=0;
            int p,k;
            char key[48]{};
            if(sscanf(line,"%d %47s %d",&p,key,&k)!=3 || p<0 || p>=4 || k<1 || k>2)
                continue;
            for(int n=0;n<11;++n){
                const auto &line=Tale::people[p].nodes[n];
                if(strcmp(line.key,key) || k>line.pages)
                    continue;
                char path[160];
                snprintf(path,sizeof path,"audio/vozes/%d_%s_%d.wav",p,key,k);
                narration[p][n][k-1].read(path);
            }
        }
    }
    void refreshVolumes(){
        for(int i=0;i<Audio::Buses;++i){
            float volume=i==Audio::Music?music:
                         i==Audio::Cinematic || i==Audio::Dialogue?1:effects;
            if(i==Audio::Music)
                volume*=localVolume;
            mixer.target[i]=config.buses[i]*volume;
        }
        mixer.masterTarget=general;
    }
    void volumes(int all,int scoreLevel,int sfx){
        lock();
        auto gain=[](int percent){return limit(percent*.01f,0,1);};
        general=gain(all);
        music=gain(scoreLevel);
        effects=gain(sfx);
        refreshVolumes();
        unlock();
    }
    void setBus(Audio::Bus bus,float linear) {
        lock();
        config.buses[bus]=limit(linear,0,1.35f);
        refreshVolumes();
        unlock();
    }
    Audio::Spatial location(const Motion *m,float x,float y,float reach) const{
        bool blocked=m && fabsf(x-listenerX)>134 && !m->clearLine(listenerX,listenerY,x,y);
        return Audio::pan(x-listenerX,y-listenerY,reach,blocked);
    }
    void play(Audio::Clip clip,Audio::Bus bus,float gain=1,float tone=1,int ms=0,
              Audio::Spatial where={{1,1},1},int priority=0) {
        const float worldGain=bus==Audio::Ui || bus==Audio::Dialogue?1:localVolume;
        mixer.play(bank[clip],clip,bus,config.priority[bus]+priority,where,gain*worldGain,tone,ms);
    }
    enum class MenuCue { Focus, Confirm, Close, Open };
    void menuCue(MenuCue cue) {
        lock();
        const bool tap=cue==MenuCue::Focus||cue==MenuCue::Close;
        const float pitch=cue==MenuCue::Focus?1.08f:cue==MenuCue::Close?.82f:cue==MenuCue::Open?1.04f:.92f;
        play(tap?Audio::Wood:Audio::Pickup,Audio::Ui,tap?.21f:.29f,pitch,tap?102:175);
        unlock();
    }
    void interfaceCue(bool confirm,bool) {
        lock();
        play(confirm?Audio::Pickup:Audio::Wood,Audio::Ui,confirm?.30f:.25f,confirm?.88f:1.02f,confirm?158:105);
        unlock();
    }
    void foot(const Motion &m,float at,float force,bool landing) {
        auto clip=Audio::Environment::surface(m,at);
        auto where=location(nullptr,at,m.y,1200);
        float variation=mixer.random();
        play(clip,Audio::Movement,(landing?.48f:.66f)*force,.89f+.19f*variation,clip==Audio::Limestone?240:210,where);
        if(landing)
            play(Audio::Land,Audio::Movement,.72f*force,.92f+.09f*variation,400,where,1);
    }
    void characters(const Journey &j) {
        const auto &b=j.book;
        int p=b.npc;
        if(p==speaker && b.node==node && b.page==page)
            return;
        for(auto &v:mixer.voices)
            if(v.bus==Audio::Dialogue && v.active())
                v.end=std::min(v.end,v.frame+(v.stereo?v.stereo->rate:Audio::sampleRate)/50);
        speaker=p;
        node=b.node;
        page=b.page;
        if(p>=0 && p<4 && node>=0 && node<11 && page>=0 && page<2){
            constexpr float pigment[]={.95f,.86f,1, .91f};
            mixer.play(narration[p][node][page],100+p,Audio::Dialogue,config.priority[Audio::Dialogue],
                       {{1,1},pigment[p]},.92f);
        }
    }
    void controls(const Motion &m, const Combat &c, const Journey &j) {
        using namespace Audio;
        bool entry=site!=m.site || arena!=m.sanctum || falls>m.landings;
        if(entry){
            site=m.site;arena=m.sanctum;
            falls=m.landings;energy=c.life.energy;flags=m.flags;bell=0;
            rested=leaving=dashing=false;
            feet[0]=m.feet[0].planted;feet[1]=m.feet[1].planted;
            wallClock=lastLume=-100;
            sceneryAt=m.time+7.8f+8*mixer.random();
            lastWall=0;interactiveCue=0;
        }
        bool landed=m.landings>falls;
        falls=m.landings;
        if(!combatClips && landed && !j.fade)
            foot(m,m.x,limit(.53f+.78f*m.force,0,1),true);
        for(int i=0;i<2;++i){
            auto &f=m.feet[i];
            if(!combatClips && !landed && !j.fade && !m.stun && !m.burst && m.grounded &&
               f.planted && !feet[i] && fabsf(m.vx)>55)
                foot(m,f.plantedX,limit(fabsf(m.vx)/610,.40f,1),false);
            feet[i]=f.planted;
        }
        if(!combatClips && m.burst && !dashing)
            play(Cloth,Movement,.71f,m.airDash?1.23f:1.07f,500,{{.91f,1},1},1);
        dashing=m.burst!=0;
        if(m.wall && (m.wall!=lastWall || m.time-wallClock>.43f) && m.vy>70) {
            play(Environment::surface(m,m.x),Movement,.33f,.76f+.15f*mixer.random(),148,
                 location(nullptr,m.x+m.wall*110,m.y-104,950));
            wallClock=m.time;
        }
        if(!m.wall && lastWall && m.kickAge>27)
            play(Cloth,Movement,.59f,1.08f,410);
        lastWall=m.wall;

        bool released=(m.flags&Ruins::Plume) && !(flags&Ruins::Plume);
        if(j.wait && !rested)
            play(Rest,Ambience,.64f,1,0,{{1,1},1},1);
        if(released || (c.life.energy>energy && m.time-lastLume>.37f && !j.wait && !entry)){
            play(Pickup,Audio::CombatFx,released?.58f:.23f,released?1.f:1.13f,released?0:360);
            lastLume=m.time;
        }
        if(j.leaving && !leaving){
            auto p=j.near(m);
            if(p){
                if(p->kind==Ruins::Dock)
                    play(Ferry,Ambience,.71f,1,0,location(&m,p->x,p->y-60,1570),2);
                if(p->kind==Ruins::Lift || p->kind==Ruins::Balcony)
                    play(Winch,Ambience,.73f,1,0,location(&m,p->x,p->y-60,1510),2);
            }
        }
        if(j.bellKick>bell){
            const auto p=Ruins::level(Ruins::Bell).find(Ruins::Chimes);
            auto where=p?location(&m,p->x,p->y-120,1960):Audio::Spatial{{1,1},1};
            mixer.play(clips[16],length,166,Ambience,config.priority[Ambience]+4,where,.45f,119);
        }
        if(m.site>=0 && !j.fade && !m.sanctum && m.time>=sceneryAt){
            sceneryAt=m.time+7+12*mixer.random();
            auto &water=world.beds[Water].target;
            if(water.left+water.right>.16f){
                int side=water.left>water.right?-1:1;
                auto where=location(&m,m.x+side*(246+230*mixer.random()),m.y-168,1150);
                play(Drip,Ambience,.43f,.91f+.15f*mixer.random(),0,where);
            }else if(m.site==Ruins::Archive || m.site==Ruins::Vigil){
                // Heard through distant stone, separate from the interactable bell.
                int side=m.site==Ruins::Archive?-1:1;
                auto distant=Audio::pan(side*650,-190,2150,true);
                mixer.play(clips[16],length,166,Ambience,config.priority[Ambience],distant,.26f*localVolume,95);
                sceneryAt+=12;
            }
        }
        const auto &e=j.interactives.event;
        if(e.valid && e.sequence!=interactiveCue){
            interactiveCue=e.sequence;
            const auto &f=Interactive::profiles[e.type];
            auto clip=f.plant?Cloth:e.type==0?Hit:e.type==1||e.type==Interactive::gardenWall?Wood:Stone;
            if (!combatClips || f.plant || e.breaking)
                play(clip,Audio::CombatFx,e.breaking?.68f:.22f, .89f+.16f*mixer.random(),e.breaking?477:156,
                     location(&m,e.x,e.y,1900),e.breaking?2:0);
        }
        if(!e.valid)
            interactiveCue=0;
        rested=j.wait!=0;leaving=j.leaving;flags=m.flags;energy=c.life.energy;bell=j.bellKick;
        if(j.discovery>lastDiscovery || (j.book.notice>lastNotice && !j.book.failure)){
            play(Audio::Pickup,Audio::Ui,.24f,1.06f,400);
        }
        lastDiscovery=j.discovery;
        lastNotice=j.book.notice;
        characters(j);
    }
    unsigned feedback(const Motion &m,const Combat &c) {
        if (!combatClips) return c.sounds;
        using namespace Audio;
        using ::CombatFeedback::Cue;
        using ::CombatFeedback::Material;
        const auto &feed=c.feedback;
        for (unsigned i=std::max(feed.heard,feed.first());i<feed.written;++i) {
            const auto &e=feed.get(i);
            if (feed.clock-e.tick>22) continue;
            const bool step=e.cue==Cue::footstep_marker, land=e.cue==Cue::land_confirmed;
            const bool movement=step || land || e.cue==Cue::dash_start || e.cue==Cue::dodge_start;
            auto where=location(movement ? nullptr : &m,e.at.x,e.at.y,movement ? 1200 : 1740);
            auto material=e.material;
            const Bus bus=movement ? Movement : Audio::CombatFx;
            float gain=.62f*e.strength;
            int pitch=256,priority=2;
            if (step || land) {
                const auto floor=Environment::surface(m,e.at.x);
                bool earth=m.site>=0 && m.site==Ruins::Garden;
                if (floor==Wood && !earth) {
                    foot(m,e.at.x,e.strength,land);
                    continue;
                }
                material=earth ? Material::earth : Material::stone;
                gain=(earth ? (land?.42f:.50f) : (land?.79f:.77f))*e.strength;
                pitch=242+int(26*mixer.random());
                priority=land?1:0;
            } else if (e.cue==Cue::dash_start || e.cue==Cue::dodge_start) {
                gain=.84f; priority=1;
            } else if (e.cue==Cue::player_hit_confirmed) {
                gain=.51f; priority=3;
            } else if (e.cue==Cue::ability_charge) {
                gain=.36f;
            } else if (e.cue==Cue::confirmed_ground_hit) {
                gain*=.82f;
            }
            auto id=::CombatFeedback::clip(e.cue,material);
            if (id==::CombatFeedback::Clip::Count) {
                if (e.cue==Cue::confirmed_hit)
                    play(e.option==Combat::Pearl ? Flying : Hit,Audio::CombatFx,.55f*e.strength,1,0,where,2);
                continue;
            }
            const auto &samples=combatBank[unsigned(id)];
            const int frames=int(samples.size());
            mixer.play(samples.data(),frames,220+int(id),bus,config.priority[bus]+priority,
                       where,gain*localVolume,pitch);
        }
        feed.heard=feed.written;
        // Enemy, heal and laboratory masks continue through the existing mixer.
        return c.sounds & ~(unsigned(63) | Combat::PerfectCue);
    }
    void practice(const Motion &m,const Combat &c) {
        if (!ready) return;
        lock();
        listenerX=m.x;listenerY=m.y-122;
        localVolume=limit(c.lab.volume*.01f,0,1);
        livingAmbience(m);
        if(m.site<0) world.beds[Audio::Water].target={};
        cues(feedback(m,c),localVolume,&m,&c);
        unlock();
    }
    void cues(unsigned mask,float scalar,const Motion *m=nullptr,const Combat *c=nullptr){
        if(!mask)
            return;
        using namespace Audio;
        struct Cue {
            int sample, pitch, gain;
        };
        static const Cue map[] = {{0, 256, 94},  {0, 309, 94},  {0, 214, 94},  {1, 256, 80},  {0, 182, 62},
                                  {1, 151, 62},  {0, 365, 62},  {2, 246, 68},  {3, 182, 65},  {4, 294, 77},
                                  {5, 273, 67},  {6, 121, 79},  {5, 351, 74},  {7, 224, 72},  {8, 238, 49},
                                  {9, 119, 72},  {3, 292, 78},  {2, 328, 89},  {10, 200, 68}, {11, 190, 83},
                                  {7, 106, 99},  {12, 236, 75}, {13, 244, 68}, {14, 347, 81}, {15, 350, 66},
                                  {15, 126, 83}, {16, 83, 81},  {17, 143, 70}, {18, 185, 83}, {19, 98, 82},
                                  {20, 75, 93}};
        if (mask & ::Combat::PerfectCue)
            play(Pickup,Audio::CombatFx,.34f,.79f,225,{},2);
        for(int i=0;i<31;++i){
            if(!(mask&(1<<i)))
                continue;
            if(i>=26&&bossClips&&m&&c&&m->sanctum) {
                bossCue(i,*m,c->boss,scalar);
                continue;
            }
            const auto &q=map[i];
            Point2 origin{listenerX,listenerY};
            if(c && i==3)
                origin=c->point;
            else if(c && i>=7 && i<=17)
                origin={c->foe.x,c->foe.y};
            else if(c && i>=21 && i<=25)
                origin={c->nacar.x,c->nacar.y};
            else if(c && i>=26)
                origin={c->boss.x,c->boss.y-170};
            auto p=location(m,origin.x,origin.y,i>=26?2400:1730);
            int important=(i==3 || i==5 || i==19 || i>=26)?2:0;
            if(i<=2 && m){
                auto pan=location(nullptr,m->x+113*m->face,m->y-160+(i==1?-95:i==2?113:0),1580);
                float pitch = i==0?1.f:i==1?1.17f:.88f;
                if (c && i==0 && c->action.kind != Cut::None) {
                    switch (c->action.style()) {
                    case Attacks::Return: pitch=1.13f; break;
                    case Attacks::Finish: pitch=.89f; break;
                    case Attacks::AirReturn: pitch=1.21f; break;
                    case Attacks::Charged: pitch=.74f; break;
                    case Attacks::Counter: pitch=1.32f; break;
                    default: break;
                    }
                }
                play(Slash,Audio::CombatFx,.77f,pitch,420,pan,1);
            }else if(i==3 && c && m){
                Clip impact=c->material==::Combat::Pearl?Flying:c->material==::Combat::Armour?Stone:Hit;
                play(impact,Audio::CombatFx,.72f,c->material==::Combat::Shell?.89f:1.03f,490,p,2);
            }else if(i==4 && m){
                if(!m->burst)
                    play(Cloth,Movement,.56f,1.24f,380);
            }else if(i==6 && m){
                // Landing and footsteps use planted-foot events as their source.
                continue;
            }else{
                mixer.play(clips[q.sample],length,40+i,Audio::CombatFx,config.priority[Audio::CombatFx]+important,
                           p,scalar*q.gain*.01f,q.pitch);
            }
        }
    }
    void trigger(unsigned mask,int volume){
        lock();
        cues(mask,limit(volume*.01f,0,1));
        unlock();
    }
    void update(const Motion &m,const Combat &c,const Journey &j) {
        if(!ready)
            return;
        lock();
        localVolume=limit(c.lab.volume*.01f,0,1);
        refreshVolumes();
        listenerX=m.x;listenerY=m.y-122;
        world.update(m,c,j,score,mixer,config);
        livingAmbience(m);
        controls(m,c,j);
        cues(feedback(m,c),localVolume,&m,&c);
        unlock();
    }
    void mixFrames(int16_t *out,int count){
        if(film && readFilm){
            readFilm(film,out,count);
            float strength=general*config.buses[Audio::Cinematic];
            if(strength!=1)
                for(int i=0;i<count*2;++i)
                    out[i]=strength<=1?int16_t(out[i]*strength):Audio::Mixer::peak(out[i]*strength);
            return;
        }
        if(!score.realtime)
            score.prime();
        for(int i=0;i<count;++i){
            Audio::Stereo buses[Audio::Buses]{};
            buses[Audio::Music]=score.render();
            for(int bed=Audio::Cave;bed<=Audio::Embers;++bed) {
                const auto &wave=bed!=Audio::Water?bank[bed]:arena&&bossWater.pcm?bossWater:
                                 habitatNow>=0?runningWater:bank[bed];
                buses[Audio::Ambience]=buses[Audio::Ambience]+world.beds[bed].render(wave);
            }
            for(int layer:{habitatNow,habitatOut}) if(layer>=0)
                buses[Audio::Ambience]=buses[Audio::Ambience]+habitatBed[layer].render(habitat[layer]);
            mixer.smooth();
            auto mixed=mixer.voicesSample(buses);
            regionGain=approach(regionGain,1,1.f/57600);
            float gain=regionGain*mixer.master;
            out[i*2]=Audio::Mixer::peak(mixed.left*gain);
            out[i*2+1]=Audio::Mixer::peak(mixed.right*gain);
        }
    }
    static void SDLCALL render(void *user,Uint8 *out,int len){
        static_cast<Sound *>(user)->mixFrames(reinterpret_cast<int16_t *>(out),len/4);
    }
    bool start(){
        if(!load() || SDL_InitSubSystem(SDL_INIT_AUDIO))
            return false;
        SDL_AudioSpec want{},got{};
        want.freq=Audio::sampleRate;
        want.format=AUDIO_S16SYS;
        want.channels=2;
        const char *driver=SDL_GetCurrentAudioDriver();
        want.samples=driver&&(!strcmp(driver,"disk")||!strcmp(driver,"dummy"))?960:512;
        want.callback=render;
        want.userdata=this;
        device=SDL_OpenAudioDevice(nullptr,0,&want,&got,0);
        if(device){
            if(!score.start())
                SDL_Log("Score worker unavailable. Effects and environment remain active.");
            SDL_PauseAudioDevice(device,0);
        }
        return device!=0;
    }
};
