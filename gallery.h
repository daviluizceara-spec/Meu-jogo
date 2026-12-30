#pragma once
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
#include <emmintrin.h>
#endif
#include "nascente.h"
#include "spring_stream.h"
#include "arte/regiao/animacao/ambiente_animacao.h"
#include <memory>

// RUI2 sprite entries stay shared. Panorama entries are indexed, then read
// by the room worker only when requested.
struct Gallery {
    static constexpr int tileCount=140;
    struct Tile {
        int w,h,ax,ay,size;
        size_t offset=0;
        unsigned *pixels = nullptr;
        ~Tile(){free(pixels);}
    } art[tileCount];
    struct Panorama {
        int w=0,h=0;
        unsigned *pixels=nullptr;
        ~Panorama(){stbi_image_free(pixels);}
        size_t bytes() const {return size_t(w)*h*4;}
    };
    const Panorama *panorama=nullptr;
    int active=-1;
    bool reducedGraphics=false;
    float wind=0,bellAngle=0;
    const Motion *walker=nullptr;
#ifdef REGION_AUDIT
    bool visible[tileCount] = {};
#endif
    static int skyId(int site) { int profile = Ruins::profileOf(site); return profile ? profile-1 : 33; }
    static const char *archive(){
#ifdef PS4
        return "/app0/assets/region.bin";
#else
        return "assets/region.bin";
#endif
    }
    bool readPanorama(int builtin,const char *external,Panorama &image) const {
        std::string path=archive();
        bool custom=*external;
        if (custom) {
#ifdef PS4
            path="/app0/assets/regions/";
#else
            path="assets/regions/";
#endif
            path+=external;
            path+=".jpg";
        }
        Data resource(path.c_str());
        const auto &record=art[builtin];
        size_t size=custom?resource.remaining():size_t(record.size);
        if (!size || size>4000000 || (!custom && !resource.skip(record.offset))) return false;
        std::vector<unsigned char> source(size);
        if (!resource.read(source.data(),size)) return false;
        int w,h,n;
        if (!stbi_info_from_memory(source.data(),int(size),&w,&h,&n) ||
            w<width || h<height || w>2600 || h>1600 ||
            (!custom && (w!=record.w || h!=record.h))) return false;
        auto data=stbi_load_from_memory(source.data(),int(size),&w,&h,&n,4);
        if (!data) return false;
        for (int i=0;i<w*h;i++) std::swap(data[4*i],data[4*i+2]);
        image.w=w; image.h=h;
        image.pixels=reinterpret_cast<unsigned*>(data);
        return true;
    }
    size_t sharedBytes() const {
        size_t bytes=0;
        for (const auto &t : art) if (t.pixels) bytes+=size_t(t.w)*t.h*4;
        return bytes;
    }
    bool load() {
        Data f(archive());
        size_t total=f.remaining(), offset=4;
        char tag[4];
        if (!f.read(tag,4) || memcmp(tag,"RUI2",4)) return false;
        for(int i=0;i<tileCount;i++){
            auto &t=art[i];
            int v[5];
            if(!f.read(v,sizeof v)) return false;
            offset+=sizeof v;
            t.w=v[0]; t.h=v[1]; t.ax=v[2]; t.ay=v[3]; t.size=v[4]; t.offset=offset;
            bool sky=i<9 || i==33;
            if(t.size<=0 || t.size>4000000 || t.w<1 || t.h<1 || t.w>2600 || t.h>1600 ||
               (sky && (t.w<width || t.h<height)) || (!sky && (t.w>540 || t.h>540))) return false;
            offset+=t.size;
            if(offset>total) return false;
            if(sky) {if(!f.skip(t.size)) return false; continue;}
            std::vector<char> packed(t.size);
            if(!f.read(packed.data(),packed.size())) return false;
            int expanded=t.w*t.h*4;
            t.pixels=(unsigned*)malloc(expanded);
            if(!t.pixels || stbi_zlib_decode_buffer((char*)t.pixels,expanded,packed.data(),t.size)!=expanded)
                return false;
        }
        return true;
    }

    Ink view{};
    float seconds=0;
    int site=0;
    static int clamp(int x,int l,int r){return x<l?l:x>r?r:x;}
    int sx(int x,float speed=1) const { return view.project(x)-view.project(int(view.cx*speed)); }
    int sy(int y,float speed=1) const { return view.project(y)-view.project(int(view.cy*speed)); }
    unsigned tint=0xffffff;
    unsigned airColor=0xffffff;
    float depthFog=0;
    void background(unsigned color=0xffffff,int lift=0){
        const auto &t=*panorama;
        int x=clamp((t.w-width)/2+int((view.cx-(Ruins::level(site).w-2880)/2)*.12f),0,t.w-width);
        int y=clamp((t.h-height)/2+int((view.cy-(Ruins::level(site).h-1620)/2)*.12f),0,t.h-height);
        for(int j=0;j<height;j++) Light::backdrop(view.buf+j*width,t.pixels+(y+j)*t.w+x,color,lift);
#ifdef REGION_AUDIT
        if(active>=0) visible[active]=true;
#endif
    }
    // World-space widths, signed for reflection. Manifest anchors stay fixed
    // through animation. A hanging override registers a cutout by its top.
    void put(int id,int x,int y,int size,int opacity=256,float speed=1,int tall=0,bool hanging=false) {
        Tile &t=art[id];
        bool flip=size<0;
        int w=view.project(abs(size)), h=tall?view.project(tall):w*t.h/t.w;
        int X=sx(x,speed),Y=sy(y,speed);
        if(w<1 || h<1 || w>1920 || X+w<0 || X-w>width || Y+h<0 || Y-h>height) return;
        float bend=0;
        if((id>=94 && id<106) || id==14 || id==16 || id==45 || id==50 || id==62 || id==79 || id==91 ||
           id==17 || id==18 || id==67 || id==70 || id==72 || id==87) {
            using T=ambiente::Tipo;
            static const T types[]={T::Water,T::Water,T::Splash,T::Ripple,T::Mist,T::Light,T::Light,
                                    T::Flame,T::Flame,T::Dust,T::Leaf,T::Petals};
            auto pose=ambiente::avaliar(id>=94 ? types[id-94]:T::Sway,seconds,unsigned(x*17+y*3));
            X+=int(w*pose.dx); Y+=int(h*pose.dy);
            w=int(w*pose.sx); h=int(h*pose.sy);
            opacity=int(opacity*pose.alpha); bend=pose.graus*.0174533f;
        }
        if(walker && (id==17||id==18||id==20||id==67||id==70||id==71||id==87)){
            bend+=wind*.0018f;
            float influence=Motion::ease(1-fabsf(x-walker->x)/154)*Motion::ease(1-fabsf(y-walker->y)/138);
            bend-=influence*limit(walker->vx/1870,-.32f,.32f);
        }
        if(hanging){
            if(id==12)bend+=Light::lampSwing(seconds);
            if(id==11||id==40)bend+=bellAngle;
            if(id==16)bend=Interactive::vineSwing(seconds,x,walker);
        }
        if(w<=0 || h<=0 || opacity<=0 || w>2048) return;
        int top=hanging?4*h/t.h:t.ay*h/t.h;
        int left=X-(flip?t.w-t.ax:t.ax)*w/t.w, base=Y-top;
        if(left+w+32<=0 || left-32>=width || base+h<=0 || base>=height) return;
        int haze=int(fmaxf(0,1-speed)*depthFog*123);
        const unsigned pigment=haze && !reducedGraphics
            ? Grading::modulate(tint,blend2(0xffffff,airColor,haze)) : tint;
        if(reducedGraphics && haze) opacity=opacity*(256-haze)/256;
        int u[2048];
        int step=(t.w<<16)/w;
        for(int i=0;i<w;i++){
            int col=(step*i+step/2)>>16;
            u[i]=flip?t.w-1-col:col;
        }
        int dy=(t.h<<16)/h;
#ifdef REGION_AUDIT
        int covered=0;
#endif
        for(int j=base<0?-base:0;j<h && j+base<height;++j){
            int off=left+int(bend*(j-top));
            int l=off<0?-off:0,r=off+w>width?width-off:w;
            if(l>=r) continue;
            int row=(dy*j+dy/2)>>16;
            if(id==94 || id==95) row=clamp(row+int(2*sinf(row*.16f-seconds*8)),0,t.h-1);
            auto src=t.pixels+row*t.w;
            auto dst=view.buf+(j+base)*width+off+l;
            int i=l;
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
            // Four independent nearest samples, still in the original painter's order.
            const auto zero=_mm_setzero_si128(), gain=_mm_set1_epi16(opacity);
            const auto full=_mm_set1_epi16(256), alpha=_mm_set1_epi32(-16777216);
            const auto mask=_mm_set1_epi32(0x00ff00ff);
            for(;i+4<=r;i+=4,dst+=4) {
                unsigned a=src[u[i]], b=src[u[i+1]], c=src[u[i+2]], d=src[u[i+3]];
                unsigned any=a|b|c|d;
                if(!any) continue;
#ifdef REGION_AUDIT
                covered|=any>>24;
#endif
                auto p=_mm_set_epi32(d,c,b,a);
                if(pigment!=0xffffff) p=Light::grade(p,Light::gains(pigment),zero);
                if(opacity!=256) {
                    auto lo=_mm_mullo_epi16(_mm_unpacklo_epi8(p,zero),gain);
                    auto hi=_mm_mullo_epi16(_mm_unpackhi_epi8(p,zero),gain);
                    p=_mm_packus_epi16(_mm_srli_epi16(lo,8),_mm_srli_epi16(hi,8));
                }
                // Match over() exactly, including its 256 denominator and opaque target.
                auto al=_mm_srli_epi32(p,24);
                p=_mm_andnot_si128(_mm_cmpeq_epi32(al,zero),p);
                auto inv=_mm_sub_epi16(full,_mm_or_si128(al,_mm_slli_epi32(al,16)));
                auto dst4=_mm_loadu_si128((const __m128i*)dst);
                auto rb=_mm_srli_epi16(_mm_mullo_epi16(_mm_and_si128(dst4,mask),inv),8);
                auto g=_mm_and_si128(_mm_mullo_epi16(_mm_srli_epi16(dst4,8),inv),_mm_set1_epi32(0xff00));
                auto result=_mm_or_si128(alpha,_mm_add_epi32(p,_mm_or_si128(rb,g)));
                _mm_storeu_si128((__m128i*)dst,result);
            }
#endif
            for(;i<r;i++,dst++) {
                unsigned p=src[u[i]];
                if(pigment!=0xffffff) p=Light::tint(p,pigment);
                if(!p) continue;
#ifdef REGION_AUDIT
                covered|=p>>24;
#endif
                *dst=Nascente::over(*dst,opacity==256?p:blend2(0,p,opacity));
            }
        }
#ifdef REGION_AUDIT
        if(covered) visible[id]=true;
#endif
    }
    void lamp(int x,int y,int radius,unsigned color=0xffffb460) {
        if(reducedGraphics) return; // The lighting grid already draws the practical light.
        Nascente::lightPool(view,sx(x),sy(y),radius,radius,color,52+int(6*sinf(seconds*3+x)));
    }
    void relief(const Motion &m);
    void pilotCompose(bool foreground);
    void structures(const Motion &m);
    void terrain(const Motion &m,int softening=0,bool scatter=false);
    std::vector<unsigned> softenedMaterial;
    int softSource=-1,softAmount=0,paintProfile=-1;
    const unsigned *material(int id,int amount,int profile=-1){
        const auto &tile=art[id];
        if(amount<=0 && profile<0)return tile.pixels;
        if(id!=softSource||amount!=softAmount||profile!=paintProfile){
            softSource=id; softAmount=amount; paintProfile=profile;
            softenedMaterial.resize(tile.w*tile.h);
            // Recess broad painted masses so their repeating grain does not compete
            // with the ledges, rims or individually placed architectural pieces.
            unsigned wash=profile==Ruins::Canal?0xff10212e:profile==Ruins::Steps?0xff191829:0xff261723;
            int grain=profile==Ruins::Canal?117:profile==Ruins::Steps?154:184;
            for(int y=0;y<tile.h;y++)for(int x=0;x<tile.w;x++){
                auto a=tile.pixels[y*tile.w+(x+tile.w-1)%tile.w];
                auto b=tile.pixels[y*tile.w+(x+1)%tile.w];
                auto c=tile.pixels[((y+tile.h-1)%tile.h)*tile.w+x];
                auto d=tile.pixels[((y+1)%tile.h)*tile.w+x];
                int k=y*tile.w+x;
                auto paint=blend2(tile.pixels[k],blend2(blend2(a,b,128),blend2(c,d,128),128),amount);
                softenedMaterial[k]=profile<0?paint:blend2(wash,paint,grain);
            }
        }
        return softenedMaterial.data();
    }
    void compose(const Motion &m, const Ruins::WorldEvents *events=nullptr);
    void foreground(const Motion &m);
};
#include "relief.h"
#include "compositions.h"
