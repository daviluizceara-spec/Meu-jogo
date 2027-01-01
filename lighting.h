#pragma once
#include "profiling.h"
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
#include <emmintrin.h>
#endif
#include <algorithm>
#include <string>
#include "light_config.h"
#include "grading.h"
namespace Light {
inline float smooth(float v){ v=limit(v,0,1); return v*v*(3-2*v); }
inline float hash(unsigned seed){
    seed=(seed^(seed>>16))*0x7feb352du;
    seed=(seed^(seed>>15))*0x846ca68bu;
    return (seed>>9)*(2.f/8388608.f)-1.f;
}
inline float noise(float t,unsigned seed){
    int n=int(floorf(t));
    return mix(hash(n+seed),hash(n+1+seed),smooth(t-n));
}
struct RGB {
    float b,g,r;
    RGB &operator+=(RGB v){b+=v.b;g+=v.g;r+=v.r;return *this;}
    RGB operator+(RGB v) const{return {b+v.b,g+v.g,r+v.r};}
    RGB operator*(float f) const{return {b*f,g*f,r*f};}
};
inline RGB rgb(unsigned c){return RGB{float(c&255),float((c>>8)&255),float((c>>16)&255)}*(1.f/255);}
struct Cell {float shade=0,contact=0,shaft=0,solid=0;};
// A directional penumbra below ledges, with a shorter contact band around solid geometry.
// Stored in world coordinates so moving the camera does not move the shadows.
struct Shadows {
    int w=0,h=0,step=0;
    std::vector<Cell> field;
    Cell at(int x,int y)const{
        return unsigned(x)<unsigned(w)&&unsigned(y)<unsigned(h)?field[y*w+x]:Cell{};
    }
    void cast(int x,int y,int rw,int rh,float blur,bool platform){
        float reach=platform?108:158;
        int top=std::max(0,(y-int(blur)-96)/step);
        int bottom=std::min(h,(y+rh+int(reach+blur)+96)/step+1);
        int left=std::max(0,(x-int(blur)-160)/step);
        int right=std::min(w,(x+rw+int(blur)+100)/step+1);
        for(int j=top;j<bottom;j++)for(int i=left;i<right;i++){
            auto &cell=field[j*w+i];
            float u=i*step-x,v=j*step-y;
            float dx=fmaxf(0,fmaxf(-u,u-rw)),dy=fmaxf(0,fmaxf(-v,v-rh));
            float dist=sqrtf(dx*dx+dy*dy);
            cell.solid=fmaxf(cell.solid,(platform?.72f:1.f)*(1-smooth(dist/(blur*.57f))));
            cell.contact=fmaxf(cell.contact,(platform?.49f:.86f)*(1-smooth(dist/81)));
            float offset=limit(v*.36f,0,61);
            float edge=fminf(u+offset,rw-u-offset);
            float pen=blur*(.45f+.55f*smooth(v/reach));
            float a=smooth(.5f+edge/(2*pen))*smooth(v/pen)*(1-smooth((v-rh)/reach));
            cell.shade=fmaxf(cell.shade,a);
        }
    }
    // Trace on the coarse geometry field, never on the 1080p framebuffer.
    // Bilinear visibility and a feathered blocker edge suppress grid shimmer.
    float occluded(float x,float y,float dx,float dy)const{
        float obstruction=0;
        for(int k=1;k<=6;k++){
            float fx=(x+dx*k/7.f)/step,fy=(y+dy*k/7.f)/step;
            int i=int(floorf(fx)),j=int(floorf(fy));
            float a=mix(at(i,j).solid,at(i+1,j).solid,fx-i);
            float b=mix(at(i,j+1).solid,at(i+1,j+1).solid,fx-i);
            obstruction=fmaxf(obstruction,mix(a,b,fy-j));
        }
        return obstruction;
    }
    void build(const Config &cfg,int site,int stride){
        step=stride;
        auto &l=Ruins::level(site);
        w=l.w/step+2; h=l.h/step+2;
        if(size_t(w)*h>1500000){w=h=0;field.clear();return;}
        field.assign(w*h,Cell{});
        for(int i=0;i<l.count;i++){
            auto &a=l.blocks[i];
            cast(a.x,a.y,a.w,a.h,cfg.softness,a.ledge);
        }
        for(auto &a:cfg.objects)if(site==a.site)cast(a.x,a.y,a.w,a.h,cfg.softness,false);
        for(auto &b:cfg.beams)if(b.site==site){
            for(int j=0;j<h;j++){
                float t=float(j*step-b.y)/b.length;
                if(t<=0||t>=1)continue;
                float center=b.x+b.drift*t,r=b.r*(.35f+t);
                for(int i=std::max(0,int((center-r)/step));i<w&&i*step<center+r;i++){
                    float dx=(i*step-center)/r;
                    float stripes=.79f+.21f*noise((i*step-center)/49,113);
                    auto &sample=field[j*w+i];
                    const float shade=cfg.shadow>0?occluded(b.x,b.y,i*step-b.x,j*step-b.y):0;
                    const float through=(1-.7f*shade*cfg.shadow)*(1-.85f*sample.solid);
                    sample.shaft+=b.power*smooth(t*6)*(1-smooth(t))*smooth(1-dx*dx)*stripes*through;
                }
            }
        }
    }
};
struct Atmosphere {
    static RGB haze(const Config &c,Cell cell,RGB air){
        float beam=c.rays*cell.shaft*(1-cell.shade*c.shadow);
        float darkness=cell.shade*c.shadow*9+cell.contact*c.ao*6;
        return RGB{.78f,.94f,1}*(-darkness)+(RGB{.55f,.55f,.55f}+air*.45f)*(beam*63);
    }
};
struct Reflection {
    static void draw(const Config &c,Ink view,int site,float time){
        if(c.quality<2||c.reflection<=0)return;
        for(auto &a:c.pools)if(a.site==site){
            int x=view.project(a.x-view.cx),y=view.project(a.y-view.cy);
            int r=view.project(a.r),d=view.project(a.depth);
            if(y<=0||y>=height||x+r<0||x-r>=width||!d||!r)continue;
            for(int i=0;i<d&&i+y<height;i++){
                float t=float(i)/d;
                int src=y-1-int(i*1.6f);
                if(src<0)break;
                float sway=sinf(time*2.4f+i*.56f)+.57f*sinf(i*1.26f-time*3);
                int offset=int((2+6*t)*sway);
                float strength=256*c.reflection*a.opacity*(1-smooth(t))*(.8f+.14f*sway);
                for(int k=std::max(0,x-r);k<std::min(width,x+r);k++){
                    if(unsigned(k+offset)>=width)continue;
                    float u=float(k-x)/r;
                    auto &out=view.buf[(y+i)*width+k];
                    out=blend2(out,view.buf[src*width+k+offset],int(strength*smooth(1-u*u)));
                }
            }
        }
    }
};
// BGRA premultiplied colour. Never modify coverage.
inline unsigned tint(unsigned p,unsigned c){
    return (p&0xff000000u)|((p&255)*((c&255)+1)>>8)|
           (((p>>8&255)*((c>>8&255)+1))&0xff00)|
           ((((p>>16&255)*((c>>16&255)+1))&0xff00)<<8);
}
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
inline __m128i gains(unsigned c){
    return _mm_set_epi16(256,(c>>16&255)+1,(c>>8&255)+1,(c&255)+1,256,(c>>16&255)+1,(c>>8&255)+1,(c&255)+1);
}
inline __m128i grade(__m128i p,__m128i gain,__m128i bias){
    auto z=_mm_setzero_si128();
    auto lo=_mm_srli_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(p,z),gain),8);
    auto hi=_mm_srli_epi16(_mm_mullo_epi16(_mm_unpackhi_epi8(p,z),gain),8);
    return _mm_packus_epi16(_mm_add_epi16(lo,bias),_mm_add_epi16(hi,bias));
}
#endif
inline void backdrop(unsigned *out,const unsigned *src,unsigned color,int lift=0){
    if(color==0xffffff&&!lift){memcpy(out,src,width*4);return;}
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
    auto scale=gains(color);
    auto bias=_mm_set_epi16(0,lift,lift,lift,0,lift,lift,lift);
    for(int i=0;i<width;i+=4){
        auto v=_mm_loadu_si128((const __m128i*)(src+i));
        _mm_storeu_si128((__m128i*)(out+i),grade(v,scale,bias));
    }
#else
    for(int i=0;i<width;i++){
        auto c=tint(src[i],color);
        auto channel=[&](int shift){return unsigned(std::min(255,int(c>>shift&255)+lift))<<shift;};
        out[i]=(c&0xff000000u)|channel(0)|channel(8)|channel(16);
    }
#endif
}
struct System {
    Config cfg;
    Shadows cache;
    int last=-1,cell=0,cols=0,rows=0,visible=0;
    float time=0,fade=1;
    Ink view{};
    Palette pal;
    std::vector<RGB> grid;
    std::vector<RGB> baked;
    struct Bias {short b,g,r,a;};
    std::vector<Bias> lines;
    void init(){cfg.load();}
    void begin(Ink v,int site,float seconds,float visibility,int neighbor=-1,int weight=0){
        view=v;time=seconds;fade=visibility;visible=0;
        int size=cfg.quality==3?8:cfg.quality==2?12:20;
        pal=cfg.rooms[Ruins::profileOf(site)];
        if(last!=site||cell!=size){
            cell=size;last=site;
            cols=width/cell+1;rows=height/cell+1;
            grid.resize(cols*rows);lines.resize(rows*(width/4));
            cache.build(cfg,site,cell*3/2);
            bake();
        }
        if(neighbor>=0 && weight){
            const auto &other=cfg.rooms[Ruins::profileOf(neighbor)];
            pal={blend2(pal.far,other.far,weight),blend2(pal.ground,other.ground,weight),
                 blend2(pal.near,other.near,weight),blend2(pal.fog,other.fog,weight)};
        }
    }
    bool moving(const Point &p) const {
        return last==Ruins::Archive && p.x==1829 && p.y==1164;
    }
    float strength(const Point &p,float dx,float dy,float d2)const{
        float f=1-d2;
        float core=p.decay==2?f*f:powf(f,p.decay);
        float halo=fmaxf(0,1-9*d2);
        float bloom=cfg.quality>1?p.bloom*cfg.bloom*53*halo*halo:0;
        float trans=1;
        if(cfg.quality>1 && cfg.shadow>0 && d2>.02f)
            trans-=cfg.shadow*cache.occluded(p.x,p.y,dx,dy)*smooth(d2*12);
        return (core*43+bloom)*trans;
    }
    void bake(){
        baked.resize(cache.field.size());
        RGB air=rgb(pal.fog);
        for(size_t k=0;k<baked.size();k++) baked[k]=Atmosphere::haze(cfg,cache.field[k],air);
        // Static practicals share the geometry cache. Only moving sources trace
        // rays during a frame. All falloff and bloom stay at grid resolution.
        const int step=cache.step;
        for(const auto &p:cfg.lights)if(p.site==last && p.power>0 && !moving(p)){
            RGB color=rgb(p.color)*p.power;
            float inv=1.f/(p.r*p.r);
            int right=std::min(cache.w,(p.x+p.r)/step+1);
            int bottom=std::min(cache.h,(p.y+p.r)/step+1);
            for(int j=std::max(0,(p.y-p.r)/step);j<bottom;j++){
                float dy=j*step-p.y;
                for(int i=std::max(0,(p.x-p.r)/step);i<right;i++){
                    float dx=i*step-p.x,d2=(dx*dx+dy*dy)*inv;
                    if(d2<1) baked[j*cache.w+i]+=color*strength(p,dx,dy,d2);
                }
            }
        }
    }
    RGB still(int x,int y) const {
        return unsigned(x)<unsigned(cache.w)&&unsigned(y)<unsigned(cache.h)?baked[y*cache.w+x]:RGB{};
    }
    void point(const Point &p){
        float x=(p.x-view.cx)*view.zoom,y=(p.y-view.cy)*view.zoom,r=p.r*view.zoom;
        if(!p.power || x+r<0||y+r<0||x-r>width||y-r>height)return;
        visible++;
        unsigned seed=unsigned(p.x)*3037u+unsigned(p.y);
        float flutter=1+cfg.noise*(noise(time*3,seed)+.34f*noise(time*7,seed+53));
        RGB color=rgb(p.color)*(p.power*flutter*fade);
        int right=std::min(cols,int((x+r)/cell)+1);
        float inv=1/(r*r);
        for(int j=std::max(0,int((y-r)/cell));j<rows&&j*cell<=y+r;j++){
            float dy=j*cell-y;
            for(int i=std::max(0,int((x-r)/cell));i<right;i++){
                float dx=i*cell-x,d2=(dx*dx+dy*dy)*inv;
                if(d2>=1)continue;
                grid[j*cols+i]+=color*strength(p,dx/view.zoom,dy/view.zoom,d2);
            }
        }
    }
    void field(const Motion &m, const Point *encounter,const Ruins::WorldEvents *events){
        RGB fog=rgb(pal.fog);
        float gx=float(view.cx)/cache.step,gy=float(view.cy)/cache.step;
        float worldHeight=float(Ruins::level(last).h);
        int ix=int(floorf(gx)),iy=int(floorf(gy));
        float u=gx-ix,v=gy-iy;
        for(int j=0;j<rows;j++){
            float t=(view.cy+j*cache.step)/worldHeight;
            float air=1+.11f*noise(time*.43f+(j+gy)*.048f,25);
            RGB mist=fog*(cfg.mist*air*9*smooth(t*.9f+.1f));
            auto column=[&](int i){
                return still(ix+i,iy+j)*(1-v)+still(ix+i,iy+j+1)*v;
            };
            RGB a=column(0);
            for(int i=0;i<cols;i++){
                RGB b=column(i+1);
                grid[j*cols+i]=(a*(1-u)+b*u+mist)*fade;
                a=b;
            }
        }
        for(auto p:cfg.lights)if(p.site==last && p.power>0){
            if(moving(p)){
                p.x+=int(206*lampSwing(time));
                point(p);
            }else if(p.x+p.r>view.cx && p.y+p.r>view.cy &&
                     p.x-p.r<view.cx+width/view.zoom && p.y-p.r<view.cy+height/view.zoom){
                ++visible;
            }
        }
        // These sources follow the live LDtk anchors and disappear with their props.
        if(!m.sanctum){
            auto &level=Ruins::level(last);
            for(int i=0;i<level.n;i++){
                auto &p=level.points[i];
                if(p.kind==Ruins::Seat)
                    point({last,p.x,p.y-60,265,0x6fe0ca,.28f,2,0});
                if(last==Ruins::Spring)continue;
                if(p.kind==Ruins::Crystal && !(m.flags&Ruins::Glass))
                    point({last,p.x,p.y-134,298,0xd697ff,.63f,2,1});
                if(p.kind==Ruins::Resonator && !(m.flags&Ruins::Echo))
                    point({last,p.x,p.y-325,313,0xbf8bff,.55f,2,1});
                if(p.kind==Ruins::Exit && p.target>=0 && (!p.hidden||(m.flags&Ruins::Discovered)) &&
                   (p.side==Ruins::Left||p.side==Ruins::Right))
                    point({last,p.x,p.y-254,252,p.open(m.flags,events)?0x7cead8u:0xeb8955u,.41f,2,.6f});
            }
        }
        Point hero=cfg.bounce;
        hero.x=int(m.x)+view.cx-int(floorf(m.cam+.5f));
        hero.y=int(m.y)-104+view.cy-int(floorf(m.camY+.5f));
        point(hero);
        if (encounter)
            point(*encounter);
    }
    static void gradeOnly(unsigned *pixels,const Grading::Curve &curve){
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
        const auto factor=curve.factor();
        for(int i=0;i<width*height;i+=4){
            auto p=reinterpret_cast<__m128i*>(pixels+i);
            _mm_storeu_si128(p,curve.four(_mm_loadu_si128(p),factor));
        }
#else
        for(int i=0;i<width*height;i++)pixels[i]=curve.pixel(pixels[i]);
#endif
    }
    // Interpolate samples before expanding to the opaque world. One bias per
    // four display pixels, full-resolution original artwork and alpha.
    void apply(const Motion &m,const Grading::Curve *curve=nullptr, const Point *encounter=nullptr,const Ruins::WorldEvents *events=nullptr){
        TRAV_ZONE("Lighting and grading");
        field(m, encounter,events);
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
        const auto factor=curve?curve->factor():_mm_setzero_si128();
#endif
        constexpr int pitch=width/4;
        int span=cell/4;
        for(int j=0;j<rows;j++)for(int i=0;i<cols-1;i++){
            auto a=grid[j*cols+i],b=grid[j*cols+i+1];
            for(int k=0;k<span;k++){
                float t=(k+.5f)/span;
                RGB p=(a*(1-t)+b*t)*16;
                lines[j*pitch+i*span+k]={short(limit(p.b,-2048,4095)),short(limit(p.g,-2048,4095)),short(limit(p.r,-2048,4095)),0};
            }
        }
        for(int y=0;y<height;y++){
            unsigned *dst=view.buf+y*width;
            auto a=lines.data()+y/cell*pitch,b=a+pitch;
            int f=(y%cell)*256/cell;
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
            auto scale=gains(pal.ground);
            auto weight=_mm_set1_epi16(f*128);
            for(int i=0;i<pitch;i+=2){
                auto l=_mm_loadu_si128((const __m128i*)(a+i));
                auto h=_mm_loadu_si128((const __m128i*)(b+i));
                auto delta=_mm_mulhi_epi16(_mm_sub_epi16(h,l),weight);
                auto bias=_mm_srai_epi16(_mm_add_epi16(l,_mm_add_epi16(delta,delta)),4);
                auto out=(__m128i*)(dst+i*4);
                auto low=grade(_mm_loadu_si128(out),scale,_mm_unpacklo_epi64(bias,bias));
                auto high=grade(_mm_loadu_si128(out+1),scale,_mm_unpackhi_epi64(bias,bias));
                if(curve){
                    low=curve->four(low,factor);
                    high=curve->four(high,factor);
                }
                _mm_storeu_si128(out,low);
                _mm_storeu_si128(out+1,high);
            }
#else
            for(int i=0;i<width;i++){
                unsigned p=tint(dst[i],pal.ground);
                auto c=[&](int shift,int l,int h){
                    int bias=(l+2*(((h-l)*f)>>9))>>4;
                    return unsigned(limit(((p>>shift)&255)+float(bias),0,255))<<shift;
                };
                auto &l=a[i/4],&h=b[i/4];
                auto pLit=0xff000000|c(0,l.b,h.b)|c(8,l.g,h.g)|c(16,l.r,h.r);
                dst[i]=curve?curve->pixel(pLit):pLit;
            }
#endif
        }
    }
};
}
