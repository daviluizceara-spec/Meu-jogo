#pragma once
#include "actor.h"
#include "spring_stream.h"
#include "ui/integracao/ui_font.h"
#include "ui/integracao/hud_layout.h"
#include "ui/v3/integracao/layout.h"

namespace Interface {
enum Face { Title, Heading, Menu, Body, Small, Label };
enum Image {
    Feather,
    Drop,
    Crest,
    Pointer,
    Seal,
    Chart,
    Book,
    Key,
    Divider,
    Corner,
    Terminal,
    Focus,
    Emblem,
    Filigree, Wordmark, Medallion, Portrait, EmptyFeather, EmptyLume, BossRail,
    Bench, Passage, Sword, Ring, DashArt, Flower, Crystal, Leaf, ArtCount
};
constexpr unsigned night=0x080a14, slate=0x151928, iron=0x242637, bronze=0xd7c5b5, seam=0x766c69;
constexpr unsigned ivory=0xf0e6d9, muted=0xb0a9a9, gold=bronze, bright=0xfff2df, aqua=0x9ec6ea, garnet=0xa92e4d;
constexpr int safeX=UiV3::safe[0],safeY=UiV3::safe[1];
struct Kit {
    struct Sprite {
        int w = 0, h = 0;
        std::vector<unsigned> pixels;
    };
    Sprite art[ArtCount];
    trav_ui::Font font[6];
    std::vector<unsigned> background[2];
#ifdef PS4
    static constexpr int backgroundStep=2;
#else
    static constexpr int backgroundStep=1;
#endif
    void paintBackground(unsigned *dst,int index) const {
        const auto &cached=background[index];
        if(cached.empty()){
            std::fill_n(dst,width*height,0xff080a14);
        }else if(backgroundStep==1){
            memcpy(dst,cached.data(),width*height*sizeof(unsigned));
        }else paintHalf(dst,cached);
    }
    void paintTitle(unsigned *dst) const {paintBackground(dst,0);}
    static void paintHalf(unsigned *dst,const std::vector<unsigned> &source) {
        for(int y=0;y<height;y+=2){
            const auto *src=source.data()+y*width/4;
            auto *line=dst+y*width;
            for(int x=0;x<width;x+=2)line[x]=line[x+1]=src[x/2];
            memcpy(line+width,line,width*sizeof(unsigned));
        }
    }
    static void captureHalf(const unsigned *src,std::vector<unsigned> &target){
        target.resize(width*height/4);
        for(int y=0;y<height;y+=2)
            for(int x=0;x<width;x+=2)target[y*width/4+x/2]=src[y*width+x];
    }
    bool ready = false;
    bool load() {
        if (ready)
            return true;
#ifdef PS4
        SpringStream f("/app0/assets/interface.zbin");
#else
        Data f("assets/interface.bin");
#endif
        char tag[4];
        if (!f.read(tag, 4) || memcmp(tag, "TUI3", 4))
            return false;
        for (auto &a : art) {
            if (!f.read(&a.w, 4) || !f.read(&a.h, 4) || a.w <= 0 || a.w > 1100 || a.h <= 0 || a.h > 256)
                return false;
            a.pixels.resize(a.w * a.h);
            if (!f.read(a.pixels.data(), a.pixels.size() * 4))
                return false;
        }
        for(auto &cached:background){
            int n,w,h,c;
            if(!f.read(&n,4)||n<=0||n>4000000)
                return false;
            std::vector<unsigned char> jpeg(n);
            if(!f.read(jpeg.data(),n))
                return false;
            auto p=stbi_load_from_memory(jpeg.data(),n,&w,&h,&c,4);
            constexpr int pitch=width/backgroundStep, rows=height/backgroundStep;
            if(!p||w!=pitch||h!=rows){stbi_image_free(p);return false;}
            cached.resize(pitch*rows);
            for(int k=0;k<pitch*rows;++k){
                auto q=p+4*k;
                cached[k]=0xff000000|(q[0]<<16)|(q[1]<<8)|q[2];
            }
            stbi_image_free(p);
        }
        for (auto &face : font)
            if (!face.read(f))
                return false;
        return ready = true;
    }
};
inline Kit &kit() {
    static Kit data;
    return data;
}
struct Canvas {
    unsigned *dst;
    int dx=0,dy=0;
    int measure(int face, const std::string &s) const { return kit().font[face].measure(s); }
    void text(int face, int x, int y, const std::string &s, unsigned color = ivory, int align = 0,
              int opacity = 255) const {
        if (align)
            x -= measure(face, s) / align;
        kit().font[face].draw(dst, width, height, width, x+dx, y+dy, s, color, opacity);
    }
    void center(int face, int y, const std::string &s, unsigned color = ivory, int opacity = 255) const {
        text(face, 960, y, s, color, 2, opacity);
    }
    void rect(int x, int y, int w, int h, unsigned color, int opacity = 256) const {
        x+=dx;y+=dy;
        const int start=std::max(0,x),end=std::min(width,x+w);
        if(start>=end||opacity<=0) return;
        if(opacity>=256){
            for(int j=std::max(0,y);j<std::min(height,y+h);j++)
                std::fill_n(dst+j*width+start,end-start,color|0xff000000);
            return;
        }
        for (int j = std::max(0, y); j < std::min(height, y + h); j++)
            for (int i = start; i < end; i++) {
                auto &d = dst[j * width + i];
                d = blend2(d, color | 0xff000000, opacity);
            }
    }
    void icon(int id, int x, int y, bool flip = false, bool invert = false, int opacity = 256,
              int fill = 256,int echo=0,unsigned glow=0,int accent=0) const {
        if(opacity<=0)return;
        x+=dx;y+=dy;
        auto &a = kit().art[id];
        for (int j = 0; j < a.h; j++) {
            if (unsigned(y + j) >= height)
                continue;
            auto row = a.pixels.data() + (invert ? a.h - 1 - j : j) * a.w;
            for (int i = 0; i < a.w; i++) {
                if (unsigned(x + i) >= width)
                    continue;
                unsigned p = row[flip ? a.w - 1 - i : i], alpha = p >> 24;
                if (!alpha)
                    continue;
                if (fill < 256) {
                    unsigned grey = blend2(0, 0xff766879, alpha + 1);
                    if(echo>0)grey=blend2(grey,blend2(0,0xffd39568,alpha+1),echo);
                    p = blend2(grey, p, fill);
                }
                if(accent>0) p=blend2(p,blend2(0,0xff000000|glow,alpha+1),accent);
                auto &d = dst[(y + j) * width + x + i];
                p = blend2(0, p, opacity);
                d = 0xff000000 | ((p & 0xffffff) + (blend2(d, 0, p >> 24) & 0xffffff));
            }
        }
    }
    void stamp(int id,int cx,int cy,int opacity=255,bool flip=false,bool invert=false) const {
        const auto &sprite=kit().art[id];
        icon(id,cx-sprite.w/2,cy-sprite.h/2,flip,invert,opacity);
    }
    void inBox(int id,const int *box,int opacity=255,bool flip=false) const {
        stamp(id,box[0]+box[2]/2,box[1]+box[3]/2,opacity,flip);
    }
    void corners(int x,int y,int w,int h,int opacity=210) const {
        const auto &corner=kit().art[Corner];
        for(int side:{0,1})
            for(int bottom:{0,1})
                icon(Corner,x+side*(w-corner.w),y+bottom*(h-corner.h),side,bottom,opacity);
    }
    void pageHeading(const char *name,int alpha=255) const {
        center(Heading,128,name,ivory,alpha);
        stamp(Divider,960,201,alpha);
    }
    void footer(const char *help,int alpha=255) const {
        stamp(Filigree,960,954,alpha);
        center(Small,1012,help,muted,alpha);
    }
    void focus(int center,int y,int half,int opacity=255) const {
        stamp(Pointer,center-half,y,opacity);
        stamp(Pointer,center+half,y,opacity,true);
    }
    void jewel(int x,int y,int r,unsigned color,int opacity=256) const {
        for(int i=-r;i<=r;i++){
            int span=r-abs(i);
            rect(x-span,y+i,span*2+1,1,color,opacity);
        }
    }
    void rule(int x,int y,int w,int opacity=256) const {
        rect(x,y,w,1,seam,opacity);
        if(w>40){
            jewel(x+w/2,y,4,bronze,opacity);
            jewel(x+w/2,y,1,ivory,opacity);
        }
    }
    void selection(int x,int y,int w,int h,int intensity=255) const {
        stamp(Pointer,x+18,y+h/2,intensity);
        rect(x+42,y+h-4,w-54,1,bronze,std::max(20,intensity/3));
    }
    void banner(int baseline,const std::string &s,int opacity=255) const {
        center(Menu,baseline,s,bright,opacity);
        stamp(Filigree,960,baseline+49,opacity);
    }
    void hint(int centerX,int baseline,const char *key,const char *message) const {
        int keyW=key?measure(Small,key)+30:0;
        int messageW=measure(Label,message);
        int left=centerX-(keyW+messageW+44)/2;
        rect(left,baseline-37,keyW+messageW+44,55,night,242);
        rect(left,baseline+17,keyW+messageW+44,1,seam);
        if(key){
            rect(left+9,baseline-29,keyW-6,37,iron);
            text(Small,left+5+keyW/2,baseline-3,key,aqua,2);
        }
        text(Label,left+22+keyW,baseline,message,ivory);
    }
    void panel(int x, int y, int w, int h) const {
        rect(x-4,y+5,w+8,h+3,night,178);
        rect(x,y,w,h,night,249);
        rect(x+6,y+6,w-12,2,bronze,149);
        for (int side : {0, 1}) {
            rect(x + 5, y + 5 + side * (h - 11), w - 10, 1, seam);
            rect(x + 5 + side * (w - 11), y + 5, 1, h - 10, seam);
            for (int bottom : {0, 1})
                icon(Corner, x + 6 + side * (w - 66), y + 6 + bottom * (h - 66), side, bottom);
        }
    }
    void header(int baseline, const char *s) const {
        center(Heading, baseline, s);
        rule(717,baseline+19,486);
    }
    int wrap(int face, int x, int y, int limit, const std::string &s, unsigned color = ivory) const {
        int rows = 0;
        std::string line;
        for (size_t start = 0; start < s.size();) {
            size_t end = s.find(' ', start);
            auto word = s.substr(start, end - start);
            if (!line.empty() && measure(face, line + " " + word) > limit) {
                text(face, x, y + 43 * rows++, line, color);
                line.clear();
            }
            if (!line.empty())
                line += ' ';
            line += word;
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
        text(face, x, y + 43 * rows, line, color);
        return rows + 1;
    }
};
} // namespace Interface
