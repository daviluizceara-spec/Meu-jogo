#pragma once
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
#include <emmintrin.h>
#endif
#include "nascente.h"
#include "spring_stream.h"
#include "arte/regiao/animacao/ambiente_animacao.h"

// Compact premultiplied sprites are shared. Only the active panorama and an
// incoming panorama can be expanded. The JPEG source stays compressed.
struct Gallery {
    struct Tile {
        int w,h,ax,ay,size;
        unsigned *pixels = nullptr;
        unsigned char *jpeg = nullptr;
        ~Tile(){free(pixels); free(jpeg);}
    } art[126];
    bool reducedGraphics=false;
    float wind=0,bellAngle=0;
    const Motion *walker=nullptr;
    int active = -1, incoming = -1;
#ifdef SDL_MAJOR_VERSION
    SDL_Thread *loader = nullptr;
    SDL_atomic_t decoding{};
    static int SDLCALL loadNext(void *ptr){
        Gallery &g=*static_cast<Gallery*>(ptr);
        int result=decode(&g.art[g.incoming]);
        SDL_AtomicSet(&g.decoding,0);
        return result;
    }
#endif
#ifdef REGION_AUDIT
    bool visible[126] = {};
#endif
    static int skyId(int site) { int profile = Ruins::profileOf(site); return profile ? profile-1 : 33; }
    static int decode(void *ptr) {
        Tile &t = *static_cast<Tile*>(ptr);
        int w,h,n;
        auto data = stbi_load_from_memory(t.jpeg,t.size,&w,&h,&n,4);
        if (!data || w!=t.w || h!=t.h) { stbi_image_free(data); return 0; }
        for (int i=0;i<w*h;i++) {
            auto p=data+4*i;
            unsigned char r=p[0]; p[0]=p[2]; p[2]=r;
        }
        t.pixels=(unsigned*)data;
        return 1;
    }
    void join() {
#ifdef SDL_MAJOR_VERSION
        if (loader) SDL_WaitThread(loader,nullptr);
        loader=nullptr;
#endif
    }
    ~Gallery(){join();}
    void release(int id) {
        if (id>=0) {free(art[id].pixels); art[id].pixels=nullptr;}
    }
    void preload(int site) {
        if (!Ruins::world().contains(site)) return;
        int id=skyId(site);
        if (id==active || id==incoming) return;
#ifdef SDL_MAJOR_VERSION
        if(SDL_AtomicGet(&decoding))return; // never wait on a speculative request
#endif
        join();
        release(incoming);
        incoming=id;
#ifdef SDL_MAJOR_VERSION
        SDL_AtomicSet(&decoding,1);
        loader=SDL_CreateThread(loadNext,"Panorama",this);
        if (loader) return;
        SDL_AtomicSet(&decoding,0);
#endif
        decode(&art[id]);
    }
    bool ready(int site){
        preload(site);
#ifdef SDL_MAJOR_VERSION
        if(SDL_AtomicGet(&decoding))return false;
#endif
        return active==skyId(site)||incoming==skyId(site);
    }
    bool select(int site) {
        int id=skyId(site);
        if (active==id) return true;
        if (id!=incoming) {join(); release(incoming); incoming=id; decode(&art[id]);}
        join();
        incoming=active;
        if (!art[id].pixels) {incoming=-1;return false;}
        active=id;
        return true;
    }
    bool load() {
#ifdef PS4
        Data f("/app0/assets/region.bin");
#else
        Data f("assets/region.bin");
#endif
        char tag[4];
        if (!f.read(tag,4) || memcmp(tag,"RUI2",4)) return false;
        for(int i=0;i<126;i++){
            Tile &t=art[i];
            int v[5];
            if(!f.read(v,sizeof v)) return false;
            t.w=v[0]; t.h=v[1]; t.ax=v[2]; t.ay=v[3]; t.size=v[4];
            bool sky=i<9 || i==33;
            if(t.size<=0 || t.size>4000000 || t.w<1 || t.h<1 || t.w>2600 || t.h>1600 ||
               (sky && (t.w<width || t.h<height)) || (!sky && (t.w>540 || t.h>540))) return false;
            auto bytes=(unsigned char*)malloc(t.size);
            if (!bytes || !f.read(bytes,t.size)) { free(bytes); return false; }
            if(sky) {t.jpeg=bytes; continue;}
            int total=t.w*t.h*4;
            t.pixels=(unsigned*)malloc(total);
            bool ok=t.pixels && stbi_zlib_decode_buffer((char*)t.pixels,total,(char*)bytes,t.size)==total;
            free(bytes);
            if(!ok) return false;
        }
        return select(Ruins::world().start);
    }

    Ink view{};
    float seconds=0;
    int site=0;
    static int clamp(int x,int l,int r){return x<l?l:x>r?r:x;}
    int sx(int x,float speed=1) const { return view.project(x)-view.project(int(view.cx*speed)); }
    int sy(int y,float speed=1) const { return view.project(y)-view.project(int(view.cy*speed)); }
    unsigned tint=0xffffff;
    void background(unsigned color=0xffffff,int lift=0){
        auto &t=art[active];
        int x=clamp((t.w-width)/2+int((view.cx-(Ruins::level(site).w-2880)/2)*.12f),0,t.w-width);
        int y=clamp((t.h-height)/2+int((view.cy-(Ruins::level(site).h-1620)/2)*.12f),0,t.h-height);
        for(int j=0;j<height;j++) Light::backdrop(view.buf+j*width,t.pixels+(y+j)*t.w+x,color,lift);
#ifdef REGION_AUDIT
        visible[active]=true;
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
                if(tint!=0xffffff) p=Light::grade(p,Light::gains(tint),zero);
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
                if(tint!=0xffffff) p=Light::tint(p,tint);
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
    void structures(const Motion &m);
    void terrain(const Motion &m,int softening=0,bool scatter=false);
    std::vector<unsigned> softenedMaterial;
    int softSource=-1,softAmount=0;
    const unsigned *material(int id,int amount){
        const auto &tile=art[id];
        if(amount<=0)return tile.pixels;
        if(id!=softSource||amount!=softAmount){
            softSource=id; softAmount=amount;
            softenedMaterial.resize(tile.w*tile.h);
            for(int y=0;y<tile.h;y++)for(int x=0;x<tile.w;x++){
                auto a=tile.pixels[y*tile.w+(x+tile.w-1)%tile.w];
                auto b=tile.pixels[y*tile.w+(x+1)%tile.w];
                auto c=tile.pixels[((y+tile.h-1)%tile.h)*tile.w+x];
                auto d=tile.pixels[((y+1)%tile.h)*tile.w+x];
                int k=y*tile.w+x;
                softenedMaterial[k]=blend2(tile.pixels[k],blend2(blend2(a,b,128),blend2(c,d,128),128),amount);
            }
        }
        return softenedMaterial.data();
    }
    void compose(const Motion &m, const Ruins::WorldEvents *events=nullptr);
    void foreground(const Motion &m);
};
#include "relief.h"
#include "compositions.h"
