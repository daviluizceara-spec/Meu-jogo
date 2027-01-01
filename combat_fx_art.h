#pragma once
#include "lighting.h"
#include <vector>

namespace CombatFeedback {
struct Atlas {
    struct Image {
        uint16_t w=0,h=0;
        float x=0,y=0;
        uint8_t additive=0;
        std::vector<unsigned> pixels;
    };
    Image images[unsigned(Sprite::Count)];
    bool ready=false;

    bool load() {
        if (ready) return true;
#ifdef PS4
        Data file("/app0/assets/lua-combat.bin");
#else
        Data file("assets/lua-combat.bin");
#endif
        char tag[4];
        uint32_t count=0;
        if (!file.read(tag,4) || memcmp(tag,"C14V",4) || !file.read(&count,4) ||
            count!=unsigned(Sprite::Count)) return false;
        std::vector<char> packed;
        for (auto &image:images)
            if (!readImage(file,image,packed,256)) return false;
        return ready=file.remaining()==0;
    }
    static bool readImage(Data &file,Image &image,std::vector<char> &packed,unsigned maximum) {
        uint32_t size=0;
        if (!file.read(&image.w,2) || !file.read(&image.h,2) || !file.read(&image.x,4) ||
            !file.read(&image.y,4) || !file.read(&image.additive,1) || !file.read(&size,4) ||
            !image.w || !image.h || image.w>maximum || image.h>maximum ||
            !(fabsf(image.x)<=maximum) || !(fabsf(image.y)<=maximum) ||
            image.additive>1 || !size || size>maximum*maximum*4 || size>file.remaining()) return false;
        packed.resize(size);
        image.pixels.resize(unsigned(image.w)*image.h);
        const int bytes=int(image.pixels.size()*sizeof(unsigned));
        return file.read(packed.data(),size) && stbi_zlib_decode_buffer(
            reinterpret_cast<char *>(image.pixels.data()),bytes,packed.data(),int(size))==bytes;
    }
    static unsigned add(unsigned dest,unsigned src) {
        const unsigned r=std::min(255u,((dest>>16)&255)+((src>>16)&255));
        const unsigned g=std::min(255u,((dest>>8)&255)+((src>>8)&255));
        const unsigned b=std::min(255u,(dest&255)+(src&255));
        return 0xff000000|(r<<16)|(g<<8)|b;
    }
    void stamp(Ink ink,Sprite id,Point2 at,float scale,float angle,int face,int opacity) const {
        if (id!=Sprite::Count) paint(ink,images[unsigned(id)],at,scale,angle,face,opacity);
    }
    static void paint(Ink ink,const Image &s,Point2 at,float scale,float angle,int face,int opacity,unsigned tint=0xffffff) {
        if (opacity<3 || scale<=0 || s.pixels.empty()) return;
        float x=(at.x-ink.cx)*ink.zoom,y=(at.y-ink.cy)*ink.zoom;
        const float size=scale*ink.zoom;
        const float co=cosf(angle),si=sinf(angle);
        const float dx=(s.w*.5f-s.x)*size*face,dy=(s.h*.5f-s.y)*size;
        const float midX=x+dx*co-dy*si,midY=y+dx*si+dy*co;
        const float rx=(fabsf(s.w*co)+fabsf(s.h*si))*.5f*size;
        const float ry=(fabsf(s.w*si)+fabsf(s.h*co))*.5f*size;
        int l=std::max(0,int(floorf(midX-rx))),r=std::min(width,int(ceilf(midX+rx)));
        int t=std::max(0,int(floorf(midY-ry))),b=std::min(height,int(ceilf(midY+ry)));
        if (l>=r || t>=b) return;
        const float uStep=co*face/size,vStep=-si/size;
        for (int j=t;j<b;++j) {
            const float row=j+.5f-y;
            float u=s.x+(l+.5f-x)*uStep+row*si*face/size;
            float v=s.y+(l+.5f-x)*vStep+row*co/size;
            auto *dst=ink.buf+j*width+l;
            for (int i=l;i<r;++i,++dst,u+=uStep,v+=vStep) {
                if (u<0 || u>=s.w || v<0 || v>=s.h) continue;
                unsigned src=s.pixels[int(v)*s.w+int(u)];
                if ((src>>24)<3) continue;
                if (tint!=0xffffff) src=Grading::modulate(src,tint);
                if (opacity!=256) src=blend2(0,src,opacity);
                *dst=s.additive ? add(*dst,src) : Nascente::over(*dst,src);
            }
        }
    }

    void draw(Ink ink,const Motion &m,const Combat &c,int quality,const Light::Config &lights,bool behind) const {
        if (!ready || !quality) return;
        const auto &feed=c.feedback;
        if (behind && c.charging && c.chargeTicks>=27 && c.action.kind==Cut::None) {
            float glow=Motion::ease((c.chargeTicks-27)/34.f);
            stamp(ink,definition(Cue::ability_charge).image[0],{m.x,m.y-117},.89f+.2f*glow,
                  .18f*sinf(m.time*5.f),m.face,int(58+65*glow));
        }
        for (unsigned i=feed.first();i<feed.written;++i) {
            const auto &e=feed.get(i);
            const auto &fx=definition(e.cue);
            if (!fx.ticks || feed.clock-e.tick>=unsigned(fx.ticks)) continue;
            float u=float(feed.clock-e.tick)/fx.ticks;
            float tail=1-Motion::ease(u);
            if (e.cue<=Cue::attack_charged_release) {
                if (behind) continue;
                // The painted glint accents the start of the swing. The Ink
                // trail follows the actual positions of the blade's live edge.
                const float angle=e.angle*e.face;
                const bool weight=e.cue==Cue::attack_active_heavy || e.cue==Cue::attack_charged_release;
                stamp(ink,fx.image[e.option],e.at,(weight?1.35f:1.13f)*(.87f+.38f*u),angle,
                      e.face,int((weight?186:158)*tail*tail));
            } else if (e.cue==Cue::dash_start || e.cue==Cue::dodge_start) {
                if (behind) stamp(ink,fx.image[0],{e.at.x-e.face*u*56,e.at.y},1.35f+.36f*u,0,e.face,int(146*tail));
            } else if (e.cue==Cue::footstep_marker || e.cue==Cue::land_confirmed) {
                if (!behind || (quality==1 && e.cue==Cue::footstep_marker && e.strength<.62f)) continue;
                bool wet=false;
                if (m.site>=0 && !m.sanctum)
                    for (const auto &pool:lights.pools)
                        if (pool.site==m.site && fabsf(e.at.x-pool.x)<pool.r && fabsf(e.at.y-pool.y)<76) {
                            wet=true;break;
                        }
                if (!wet)
                    stamp(ink,fx.image[e.cue==Cue::land_confirmed && quality>1 && e.strength>.86f],
                          {e.at.x-e.face*u*24,e.at.y-u*12},(.49f+e.strength*.62f)*(.8f+.56f*u),0,
                          e.face,int(155*tail*e.strength));
            } else if (!behind) {
                const bool hit=e.cue==Cue::confirmed_hit;
                const bool ground=e.cue==Cue::confirmed_ground_hit;
                const int sprite=hit && e.strength>.8f;
                stamp(ink,fx.image[sprite],e.at,(.64f+.42f*u)*e.strength,
                      hit ? e.angle+pi*.5f : 0,1,int(219*tail));
                if (ground && quality>1)
                    stamp(ink,fx.image[2],{e.at.x,e.at.y-3},.91f+.48f*u,0,e.face,int(160*tail));
                if (hit && e.material==Material::wood) {
                    stamp(ink,Sprite::dust_small,e.at,.44f+.49f*u,0,e.face,int(110*tail));
                } else if ((ground || hit) && e.strength>.48f) {
                    const int fragments=quality==1?2:4;
                    for (int j=0;j<fragments;++j) {
                        float f=j*1.37f, a=ground ? -pi*.5f : e.angle;
                        const float direction=a+(j-1.5f)*.59f, travel=u*(33+f*16)*e.strength;
                        Point2 p{e.at.x+cosf(direction)*travel,e.at.y+sinf(direction)*travel+26*u*u};
                        stamp(ink,Sprite(unsigned(Sprite::chip_01)+(i+j)%4),p,.35f+.09f*j,
                              (j%2?1:-1)*(f+u*2),1,int(174*tail));
                    }
                }
            }
        }
    }
};
}
