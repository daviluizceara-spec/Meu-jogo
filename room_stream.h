#pragma once
#include "gallery.h"
#include "guardian_art.h"
#include "lua_art.h"
#include "npc_art.h"
#include <array>
#include <memory>
#include <new>

// One owner for the current scene, one unpublished candidate, and at most
// one previous panorama for a quick return. The worker never changes a view.
struct RoomStream {
    enum Status { Pending, Ready, Failed };
    struct Key {
        int sky=-1, npc=-1;
        std::array<char,97> external{};
        bool spring=false, boss=false, valid=false;
        int local=-1;
        bool sameSky(const Key &other) const {
            return external==other.external && (external[0] || sky==other.sky);
        }
        bool operator==(const Key &other) const {
            return valid==other.valid && sameSky(other) && npc==other.npc &&
                   spring==other.spring && boss==other.boss && local==other.local;
        }
    };
    struct Bundle {
        Key key;
        std::shared_ptr<Gallery::Panorama> sky;
        std::shared_ptr<unsigned char> portrait;
        std::shared_ptr<Nascente> spring;
        std::shared_ptr<GuardianArt> boss;
        std::shared_ptr<Gallery::LocalArt> local;
        size_t bytes(const NpcArt &npcs) const {
            return (sky?sky->bytes():0) + (portrait?size_t(npcs.banks[key.npc].size):0) +
                   (spring?spring->residentBytes():0) + (boss?boss->residentBytes():0) + (local?local->bytes():0);
        }
    };

    Gallery &gallery;
    NpcArt &npcs;
    const Nascente &props;
    Bundle resident;
    size_t budget=176u*1024*1024;
    unsigned jobs=0, panoramaReads=0;

    RoomStream(Gallery &g,NpcArt &n,const Nascente &p):gallery(g),npcs(n),props(p){}
    RoomStream(const RoomStream &)=delete;
    RoomStream &operator=(const RoomStream &)=delete;
    ~RoomStream(){join();}

    static Key keyFor(int site,bool duel){
        if(site==-1) return {-1,-1,{},false,duel,true};
        if(!Ruins::world().contains(site)) return {};
        Key key{Gallery::skyId(site),Economy::resident(site),{},site==Ruins::Spring && !Lua::panorama(site),site==Ruins::Shrine,true};
        if(Ruins::prologueRoom(site)>=0)key.sky=-1;
        key.local=Special::group(site);
        const std::string external=Lua::panorama(site)?Lua::panorama(site):Ruins::level(site).panorama;
        if(external.size()>=key.external.size()) return {};
        std::copy(external.begin(),external.end(),key.external.begin());
        return key;
    }
    bool showing(int site,bool duel) const {return resident.key.valid && resident.key==keyFor(site,duel);}

    Status request(int site,bool duel=false,bool synchronous=false){
        collect();
        const auto key=keyFor(site,duel);
        if(!key.valid) return Failed;
        if(resident.key==key) return Ready;
        if(loading){if(staged.key==key) discard=false;return Pending;}
        if(staged.key==key) return status;

        Bundle next;
        next.key=key;
        auto reuse=[&](const Bundle &from){
            if(key.sameSky(from.key) && from.sky) next.sky=from.sky;
            if(key.npc==from.key.npc && from.portrait) next.portrait=from.portrait;
            if(key.spring && from.spring) next.spring=from.spring;
            if(key.boss && from.boss) next.boss=from.boss;
            if(key.local==from.key.local) next.local=from.local;
        };
        reuse(resident);
        if(status==Ready) reuse(staged);
        if(key.sameSky(warmKey) && warmSky) next.sky=warmSky;
        // If the requested sky is reused, it is now owned by the candidate.
        // Otherwise evict it before allocating a different candidate.
        warmSky.reset();
        staged=std::move(next);
        status=Failed;
        if(workingBytes(staged)>budget) {
            staged={};
            staged.key=key;
            return Failed;
        }

        const bool needSky=key.sky>=0 && !staged.sky;
        const bool needsRead=needSky || (key.npc>=0 && !staged.portrait) ||
                             (key.spring && !staged.spring) || (key.boss && !staged.boss) ||
                             (key.local>=0 && !staged.local);
        if(!needsRead) return status=Ready;
        ++jobs;
        if(needSky) ++panoramaReads;
#ifdef SDL_MAJOR_VERSION
        if(!synchronous){
            SDL_AtomicSet(&finished,0);
            thread=SDL_CreateThread(work,"Room assets",this);
            if(thread){loading=true;return Pending;}
            staged={};
            staged.key=key;
            return Failed;
        }
#else
        (void)synchronous;
#endif
        loadCandidate();
        return status;
    }

    bool activate(int site,bool duel=false){
        collect();
        const auto key=keyFor(site,duel);
        if(!key.valid) return false;
        if(resident.key==key) return true;
        if(loading || status!=Ready || !(staged.key==key)) return false;
        if(resident.sky && resident.sky!=staged.sky){
            warmSky=resident.sky;
            warmKey=resident.key;
        }
        resident=std::move(staged);
        staged={};
        status=Failed;
        gallery.local=resident.local.get();
        gallery.panorama=resident.sky.get();
        gallery.active=resident.key.external[0]?-1:resident.key.sky;
        npcs.active=resident.key.npc;
        npcs.portrait=resident.portrait.get();
        return true;
    }

    // Blocking selection is used before the first frame and by offline tools.
    bool prime(int site,bool duel=false){
        join();
        return request(site,duel,true)==Ready && activate(site,duel);
    }
    void abandon(){
        collect();
        if(loading) discard=true;
        else {staged={};status=Failed;}
    }
    void join(){
#ifdef SDL_MAJOR_VERSION
        if(thread) {
            SDL_WaitThread(thread,nullptr);
            thread=nullptr;
        }
#endif
        if(loading) finishJob();
    }
    size_t residentBytes() const {return resident.bytes(npcs)+(warmSky?warmSky->bytes():0);}
    size_t panoramaBytes() const {
        return (resident.sky?resident.sky->bytes():0)+(warmSky?warmSky->bytes():0);
    }
    size_t stagedBytes() const {
        return !loading && status==Ready ? additionalBytes(staged) : 0;
    }
    bool inFlight() const {return loading;}

private:
    Bundle staged;
    Key warmKey;
    std::shared_ptr<Gallery::Panorama> warmSky;
    Status status=Failed;
    bool loading=false, discard=false;
#ifdef SDL_MAJOR_VERSION
    SDL_Thread *thread=nullptr;
    SDL_atomic_t finished{};
    static int SDLCALL work(void *self){
        auto &stream=*static_cast<RoomStream*>(self);
        stream.loadCandidate();
        SDL_AtomicSet(&stream.finished,1);
        return 0;
    }
#endif
    void collect(){
#ifdef SDL_MAJOR_VERSION
        if(loading && SDL_AtomicGet(&finished)) join();
#endif
    }
    void finishJob(){
        loading=false;
        if(discard){staged={};status=Failed;discard=false;}
    }
    size_t additionalBytes(const Bundle &next) const {
        return (next.sky && next.sky!=resident.sky ? next.sky->bytes() : 0) +
               (next.portrait && next.portrait!=resident.portrait?size_t(npcs.banks[next.key.npc].size):0) +
               (next.spring && next.spring!=resident.spring?next.spring->residentBytes():0) +
               (next.boss && next.boss!=resident.boss?next.boss->residentBytes():0) +
               (next.local && next.local!=resident.local?next.local->bytes():0);
    }
    size_t workingBytes(const Bundle &next) const {
        constexpr size_t MiB=1024u*1024;
        // Reserve output, the largest bounded decoder scratch space and the
        // Windows outer decompression / Nascente masonry construction.
        return residentBytes()+additionalBytes(next)+
            (next.key.sky>=0 && !next.sky?40*MiB:0)+
            (next.key.npc>=0 && !next.portrait?size_t(npcs.banks[next.key.npc].size):0)+
            (next.key.spring && !next.spring?112*MiB:0)+
            (next.key.boss && !next.boss?35*MiB:0)+
            (next.key.local>=0 && !next.local?16*MiB:0);
    }
    bool complete(Bundle &b) const {
        if(b.key.sky>=0 && !b.sky){
            b.sky=std::make_shared<Gallery::Panorama>();
            if(!gallery.readPanorama(b.key.sky,b.key.external.data(),*b.sky)) return false;
        }
        if(b.key.npc>=0 && !b.portrait){
            b.portrait=std::shared_ptr<unsigned char>(npcs.decodePortrait(b.key.npc),free);
            if(!b.portrait) return false;
        }
        if(b.key.spring && !b.spring){
            b.spring=std::make_shared<Nascente>();
            if(!b.spring->load(&props) || !b.spring->prepare(Ruins::level(Ruins::Spring))) return false;
        }
        if(b.key.boss && !b.boss){
            b.boss=std::make_shared<GuardianArt>();
            if(!b.boss->load()) return false;
        }
        if(b.key.local>=0 && !b.local){
            b.local=std::make_shared<Gallery::LocalArt>();
            if(!gallery.readLocal(b.key.local,*b.local)) return false;
        }
        return true;
    }
    void loadCandidate(){
        try {
            if(complete(staged)){status=Ready;return;}
        } catch(const std::bad_alloc &) {
            // Keep the currently presented room pinned on allocation failure.
        }
        staged.sky.reset(); staged.portrait.reset(); staged.spring.reset(); staged.boss.reset(); staged.local.reset();
        status=Failed;
    }
};
