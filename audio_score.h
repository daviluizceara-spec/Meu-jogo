#pragma once
#include <atomic>
#include <SDL2/SDL.h>
#include "data.h"
#include "motion.h"

namespace Audio {
struct Stereo {
    float left=0, right=0;
    Stereo operator+(Stereo b) const { return {left+b.left,right+b.right}; }
    Stereo operator*(float gain) const { return {left*gain,right*gain}; }
};
struct PcmFrame { int16_t l, r; };
constexpr int sampleRate = 48000;
constexpr int bedRate = 24000;

struct Score {
    enum Track { Spring, Rift, Roots, Echoes, Shrine, Guardian, GuardianCorrupt, Count, Silence };
    struct Section { int begin, end; };
    struct Reader {
        Data pcm{
#ifdef PS4
            "/app0/audio/runtime/score.pcm"
#else
            "audio/runtime/score.pcm"
#endif
        };
        Data battle{
#ifdef PS4
            "/app0/assets/forgotten-score.pcm"
#else
            "assets/forgotten-score.pcm"
#endif
        };
        bool bossReady=false;
        Section phrases[Count]{};
        static constexpr int musicBase=180000000, trackFrames=3033600;
        static constexpr size_t header=8+6*8;
        static bool readAt(Data &pcm,size_t offset, void *dest, size_t bytes) {
#ifdef PORTABLE
            if (offset > pcm.left || bytes > pcm.left-offset)
                return false;
            memcpy(dest, pcm.bytes+offset, bytes);
            return true;
#else
            return pcm.file && fseek(pcm.file,long(offset),SEEK_SET)==0 &&
                   fread(dest,1,bytes,pcm.file)==bytes;
#endif
        }
        bool load() {
            unsigned char index[header];
            if (!readAt(pcm,0,index,header) || memcmp(index,"TRSC\x01\x00\x06\x00",8))
                return false;
            for(int i=0;i<6;++i){
                unsigned first,end;
                memcpy(&first,index+8+i*8,4);
                memcpy(&end,index+12+i*8,4);
                if(first>=end || end-first<sampleRate*3 || end>sampleRate*3600u)
                    return false;
                PcmFrame last;
                if(!read(int(end-1),&last,1))
                    return false;
                phrases[i]={int(first),int(end)};
            }
            bossReady=battle.remaining()==2u*trackFrames*sizeof(PcmFrame);
            phrases[GuardianCorrupt]=phrases[Guardian];
            if(bossReady) {
                phrases[Guardian]={musicBase,musicBase+trackFrames};
                phrases[GuardianCorrupt]={musicBase+trackFrames,musicBase+2*trackFrames};
            }
            return true;
        }
        bool read(int frame, PcmFrame *dest, int n) {
            if(frame>=musicBase)return readAt(battle,size_t(frame-musicBase)*sizeof(PcmFrame),dest,size_t(n)*sizeof(PcmFrame));
            return readAt(pcm,header+size_t(frame)*sizeof(PcmFrame),dest,size_t(n)*sizeof(PcmFrame));
        }
    } source;
    static constexpr int seam = 19200, block = 512, capacity = 16;
    struct Lane {
        struct Chunk { unsigned tag; PcmFrame samples[block]; };
        Chunk queue[capacity]{};
        PcmFrame prefix[seam*2]{};
        std::atomic<unsigned> requested{Silence}, read{0}, written{0};
        unsigned decoded=Silence, current=Silence;
        int pos=0, first=0, end=0, offset=0;
        unsigned underruns=0;
        Stereo next{};
        float gain=0, target=0;

        void select(int id) {
            current = ((current + 16) & ~15u) | unsigned(id);
            offset = 0;
            next={};
            read.store(written.load(std::memory_order_acquire),std::memory_order_release);
            requested.store(current,std::memory_order_release);
        }
        int track() const { return current & 15; }
        bool fill(Reader &data) {
            unsigned write=written.load(std::memory_order_relaxed);
            if (write-read.load(std::memory_order_acquire)>=capacity)
                return false;
            unsigned tag=requested.load(std::memory_order_acquire);
            int id=tag & 15u;
            if (id>=Count)
                return false;
            const int loopSeam=id>=Guardian && data.bossReady?2*seam:seam;
            if (tag!=decoded) {
                auto range=data.phrases[id];
                first=range.begin;
                pos=first;
                end=range.end;
                if (!data.read(first,prefix,loopSeam))
                    return false;
                decoded=tag;
            }
            auto &chunk=queue[write % capacity];
            chunk.tag=tag;
            for (int i=0; i<block;) {
                int n=end-pos;
                if (n>block-i)
                    n=block-i;
                auto dst=chunk.samples+i;
                if (!data.read(pos,dst,n))
                    return false;
                for (int k=0;k<n;++k) {
                    int blend=pos+k-(end-loopSeam);
                    if (blend<0)
                        continue;
                    float t=float(blend)/loopSeam;
                    dst[k].l=int16_t(mix(dst[k].l,prefix[blend].l,t));
                    dst[k].r=int16_t(mix(dst[k].r,prefix[blend].r,t));
                }
                i+=n;
                pos+=n;
                if(pos==end)
                    pos=first+loopSeam;
            }
            written.store(write+1,std::memory_order_release);
            return true;
        }
        bool take(PcmFrame &sample) {
            unsigned seek=read.load(std::memory_order_relaxed);
            unsigned endOfQueue=written.load(std::memory_order_acquire);
            while (seek!=endOfQueue) {
                const auto &chunk=queue[seek%capacity];
                if (chunk.tag==current) {
                    sample=chunk.samples[offset++];
                    if (offset<block)
                        return true;
                    offset=0;
                    read.store(seek+1,std::memory_order_release);
                    return true;
                }
                offset=0;
                read.store(++seek,std::memory_order_release);
            }
            return false;
        }
        Stereo audio() {
            if (track()==Silence)
                return {};
            PcmFrame pcm;
            if (take(pcm))
                next={float(pcm.l),float(pcm.r)};
            else {
                ++underruns;
                next=next*.992f;
            }
            return next;
        }
    } lanes[2];
    int foreground=0, age=0, scheduled=Silence;
    float drive=0, targetDrive=0, body=0, targetBody=0, air=0, targetAir=0, door=0;
    Stereo low{};
    std::atomic<bool> stop{false};
    SDL_Thread *thread=nullptr;
    bool realtime=false;
    ~Score() {
        if (thread) {
            stop.store(true,std::memory_order_release);
            SDL_WaitThread(thread,nullptr);
        }
    }
    static int SDLCALL worker(void *arg) {
        auto &self=*static_cast<Score *>(arg);
        while(!self.stop.load(std::memory_order_acquire)){
            bool filled=self.lanes[0].fill(self.source);
            filled|=self.lanes[1].fill(self.source);
            if(!filled)
                SDL_Delay(6);
        }
        return 0;
    }
    bool available() {
        return source.load();
    }
    bool start() {
        realtime=true;
        thread=SDL_CreateThread(worker,"Score streaming",this);
        return thread;
    }
    void prime() {
        if (!realtime)
            for (auto &lane: lanes)
                while (lane.fill(source)) {}
    }
    void set(int id, float intensity, float bass, float treble) {
        scheduled=id;
        targetDrive=intensity;
        targetBody=bass;
        targetAir=treble;
    }
    Stereo render() {
        auto &active=lanes[foreground];
        auto &incoming=lanes[foreground^1];
        // Finish the previous fade before reusing that lane during fast traversal.
        if (scheduled!=active.track() && incoming.gain <= .002f) {
            incoming.select(scheduled);
            incoming.target=scheduled==Silence?0:1;
            active.target=0;
            foreground^=1;
            age=0;
        }
        Stereo signal;
        for(auto &lane:lanes){
            if(lane.target>0 && lane.gain==0 &&
               lane.read.load(std::memory_order_relaxed)==lane.written.load(std::memory_order_acquire))
                continue;
            lane.gain=approach(lane.gain,lane.target,1.f/(sampleRate*1.85f));
            if(lane.gain>0)
                signal=signal+lane.audio()*lane.gain;
            else if(lane.target==0 && lane.track()!=Silence && &lane!=&lanes[foreground])
                lane.select(Silence);
        }
        drive+=.000037f*(targetDrive-drive);
        body+=.000032f*(targetBody-body);
        air+=.000027f*(targetAir-air);
        bool explore=scheduled<Guardian;
        // Intentional gaps use audio-clock time and never reset at a room boundary.
        if(++age>=sampleRate*(explore?72:74))
            age=explore?0:sampleRate*10;
        float phrase=explore && age>=sampleRate*54 ? .0f : 1.f;
        door=approach(door,phrase,1.f/(sampleRate*1.6f));
        // Complementary bands keep the original performance in phase as the
        // low bed and the brighter layer change independently.
        low=low+(signal+low*(-1))*.043f;
        Stereo high=signal+low*(-1);
        return (low*(body+.46f*drive)+high*(air+.41f*drive))*(.30f*door);
    }
};
}
