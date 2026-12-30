#pragma once
#include <string>
#include <utility>
#ifdef _WIN32
asm(".section .rdata,\"dr\"");
#else
asm(".section .rodata");
#endif
asm(".balign 16\ntravGradingConfig:\n.incbin \"grading.cfg\"\n.byte 0\n.text");
extern "C" const char travGradingConfig[];

namespace Grading {
struct Profile {
    float exposure=0, contrast=1, saturation=1, temperature=0, tint=0, gamma=1;
    unsigned shadows=0x808080, mids=0x808080, highlights=0x808080;
    unsigned distant=0xffffff, foreground=0xffffff, character=0xffffff;
    float haze=0, soften=0;
};
struct Settings {
    bool enabled=true;
    Profile rooms[Ruins::Count];
    bool parse(const char *text) {
        std::vector<std::pair<std::string,Profile>> profiles;
        while (*text) {
            size_t len=strcspn(text,"\n");
            if (len>=256) return false;
            char line[256]{};
            memcpy(line,text,len);
            text+=len;
            if (*text) ++text;
            const char *row=line+strspn(line," \t\r");
            if (*row=='#'||!*row) continue;
            char name[32];
            int index;
            Profile p;
            if (sscanf(row,"enabled %d",&index)==1) {
                if (index!=0&&index!=1) return false;
                enabled=index!=0;
            } else if (sscanf(row,"profile %31s %f %f %f %f %f %f %x %x %x %x %x %x %f %f",
                               name,&p.exposure,&p.contrast,&p.saturation,&p.temperature,&p.tint,&p.gamma,
                               &p.shadows,&p.mids,&p.highlights,&p.distant,&p.foreground,&p.character,
                               &p.haze,&p.soften)==15) {
                if (profiles.size()>=64||!valid(p)||find(profiles,name)!=profiles.end()) return false;
                profiles.emplace_back(name,p);
            } else if (sscanf(row,"room %d %31s",&index,name)==2) {
                auto found=find(profiles,name);
                if (unsigned(index)>=Ruins::Count||found==profiles.end()) return false;
                rooms[index]=found->second;
            } else return false;
        }
        return true;
    }
    void load() {
        if (!parse(travGradingConfig)) { *this=Settings{}; enabled=false; }
#ifdef _WIN32
        char *dir=SDL_GetBasePath();
        std::string file=std::string(dir?dir:"")+"grading.cfg";
        SDL_free(dir);
        if (auto f=SDL_RWFromFile(file.c_str(),"rb")) {
            auto size=SDL_RWsize(f);
            if (size>0&&size<=32768) {
                std::vector<char> contents(size+1);
                Settings alternative=*this;
                if (SDL_RWread(f,contents.data(),1,size)==size_t(size)&&alternative.parse(contents.data()))
                    *this=alternative;
            }
            SDL_RWclose(f);
        }
#elif defined(PS4)
        if (auto f=fopen("/data/Travessia-grading.cfg","rb")) {
            std::vector<char> contents(32769);
            auto size=fread(contents.data(),1,32768,f);
            contents[size]=0;
            Settings alternative=*this;
            if (size<32768&&!ferror(f)&&alternative.parse(contents.data())) *this=alternative;
            fclose(f);
        }
#endif
    }
private:
    using Profiles=std::vector<std::pair<std::string,Profile>>;
    static Profiles::const_iterator find(const Profiles &profiles,const char *name) {
        return std::find_if(profiles.begin(),profiles.end(),[&](const auto &entry){return entry.first==name;});
    }
    static bool range(float value,float lo,float hi){return value>=lo&&value<=hi;}
    static bool valid(const Profile &p) {
        return range(p.exposure,-1,1)&&range(p.contrast,.65f,1.4f)&&range(p.saturation,0,1.4f)&&
               range(p.temperature,-1,1)&&range(p.tint,-1,1)&&range(p.gamma,.65f,1.5f)&&
               range(p.haze,0,1)&&range(p.soften,0,1)&&
               (p.shadows|p.mids|p.highlights|p.distant|p.foreground|p.character)<=0xffffff;
    }
};

inline unsigned modulate(unsigned p,unsigned rgb) {
    return (p&0xff000000u)|((p&255)*((rgb&255)+1)>>8)|
           (((p>>8&255)*((rgb>>8&255)+1))&0xff00)|
           ((((p>>16&255)*((rgb>>16&255)+1))&0xff00)<<8);
}

struct Curve {
    using Entry=uint64_t;
    Entry bias[256]{};
    int saturation=128;
    unsigned distant=0xffffff,foreground=0xffffff,character=0xffffff;
    int lift=0,soften=0;

    static float channel(unsigned rgb,int at) {
        return float((rgb>>(at*8))&255);
    }
    static Entry pack(int x,int y,int z){
        return uint16_t(x)|uint64_t(uint16_t(y))<<16|uint64_t(uint16_t(z))<<32;
    }
    static int value(Entry entry,int at){
        int v=(entry>>(16*at))&65535;
        return v<32768?v:v-65536;
    }
    void build(const Profile &p) {
        saturation=int(p.saturation*128+.5f);
        distant=p.distant; foreground=p.foreground; character=p.character;
        lift=int(12*p.haze+.5f);
        soften=int(160*p.soften+.5f);
        float exposure=exp2f(p.exposure);
        for (int level=0;level<256;++level) {
            float t=level/255.f;
            float shadow=(1-t)*(1-t);
            float mid=4*t*(1-t);
            float high=t*t;
            float toe=limit(t*9,0,1);
            float y=powf(t,1/p.gamma)*exposure;
            y=(y-.42f)*p.contrast+.42f;
            // Keep the toe dark and ease bright ivory into the shoulder.
            float lift=255*y-level;
            if(lift>0&&t>.76f) lift*=sqrtf((1-t)/.24f);
            y=level+lift*toe;
            int out[3];
            for(int c=0;c<3;c++){
                float color=(channel(p.shadows,c)-128)*shadow+
                            (channel(p.mids,c)-128)*mid+
                            (channel(p.highlights,c)-128)*high;
                float balance=(c-1)*p.temperature*13+(c==1?-1.f:.45f)*p.tint*13;
                out[c]=int(roundf(y-level*saturation/128.f+(color+balance)*toe));
            }
            bias[level]=pack(out[0],out[1],out[2]);
        }
    }
    static int luma(unsigned pixel) {
        return ((pixel&255)+2*(pixel>>8&255)+(pixel>>16&255)+2)>>2;
    }
    unsigned pixel(unsigned p) const {
        auto entry=bias[luma(p)];
        unsigned result=p&0xff000000u;
        for(int c=0;c<3;c++){
            int v=int((p>>(c*8))&255)*saturation/128+value(entry,c);
            result|=unsigned(std::max(0,std::min(255,v)))<<(c*8);
        }
        return result;
    }
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
    __m128i four(__m128i p,__m128i factor) const {
        const auto zero=_mm_setzero_si128();
        const auto lumaWeights=_mm_set_epi16(0,1,2,1,0,1,2,1);
        // Combine B+2G and R for each pixel. The spare fourth lane is alpha.
        auto lookup=[&](__m128i v){
            auto sum=_mm_madd_epi16(v,lumaWeights);
            sum=_mm_add_epi32(sum,_mm_srli_epi64(sum,32));
            sum=_mm_srli_epi32(_mm_add_epi32(sum,_mm_set1_epi32(2)),2);
            auto a=bias[_mm_cvtsi128_si32(sum)];
            auto b=bias[_mm_cvtsi128_si32(_mm_srli_si128(sum,8))];
            return _mm_set_epi64x(b,a);
        };
        auto lo=_mm_unpacklo_epi8(p,zero),hi=_mm_unpackhi_epi8(p,zero);
        return _mm_packus_epi16(_mm_add_epi16(_mm_srli_epi16(_mm_mullo_epi16(lo,factor),7),lookup(lo)),
                              _mm_add_epi16(_mm_srli_epi16(_mm_mullo_epi16(hi,factor),7),lookup(hi)));
    }
    __m128i factor() const {
        return _mm_set_epi16(128,saturation,saturation,saturation,128,saturation,saturation,saturation);
    }
#endif
};
struct State {
    Settings settings;
    Curve rooms[Ruins::Count], active;
    int previous=-1, current=-1, weight=-1, tintedFrom=-1;
    void init(){
        settings.load();
        for(int i=0;i<Ruins::Count;i++)rooms[i].build(settings.rooms[i]);
    }
    const Curve *select(int site,int fade,int duration,bool leaving,int neighbor=-1,int amount=0){
        if(!settings.enabled||site<0) { previous=current=-1; return nullptr; }
        if(current!=site){
            previous=current;
            current=site;
            weight=-1;
        }
        const auto &next=rooms[Ruins::profileOf(site)];
        if(!fade) previous=-1;
        int from=neighbor>=0?neighbor:previous;
        int u=neighbor>=0?256-amount:256-int(256*Motion::ease(float(fade)/duration));
        if(from<0 || u>=256 || (neighbor<0 && leaving) ||
           Ruins::profileOf(from)==Ruins::profileOf(site)) return &next;
        int profile=Ruins::profileOf(from);
        if(u!=weight || tintedFrom!=profile){
            weight=u;
            tintedFrom=profile;
            const auto &old=rooms[profile];
            auto lerp=[&](int a,int b) {return (a*(256-u)+b*u)/256;};
            active.saturation=lerp(old.saturation,next.saturation);
            active.distant=blend2(old.distant,next.distant,u)&0xffffff;
            active.foreground=blend2(old.foreground,next.foreground,u)&0xffffff;
            active.character=blend2(old.character,next.character,u)&0xffffff;
            active.lift=lerp(old.lift,next.lift);

            for(int k=0;k<256;k++){
                int v[3];
                for(int g=0;g<3;g++)v[g]=lerp(Curve::value(old.bias[k],g),Curve::value(next.bias[k],g));
                active.bias[k]=Curve::pack(v[0],v[1],v[2]);
            }
        }
        return &active;
    }
};
}
