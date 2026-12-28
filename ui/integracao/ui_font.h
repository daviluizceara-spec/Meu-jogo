#pragma once
// TRF1 anti-aliased Latin font. C++14, no SDL_ttf/FreeType at runtime.
// Coordinates are at 1920x1080 logical pixels, relative to baseline.
// Target buffer: ARGB8888 opaque software framebuffer, stride in uint32_t.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
namespace trav_ui {
struct Glyph { uint32_t cp; uint16_t w,h; int16_t left,top; int32_t advance; uint32_t offset; };
inline uint32_t u32(const unsigned char *p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
inline uint16_t u16(const unsigned char *p){return uint16_t(p[0])|uint16_t(uint16_t(p[1])<<8);}
inline int32_t s32(const unsigned char *p){auto v=u32(p);return v<=0x7fffffffu?int32_t(v):int32_t(int64_t(v)-4294967296LL);}
inline int16_t s16(const unsigned char *p){auto v=u16(p);return v<=0x7fffu?int16_t(v):int16_t(int(v)-65536);}
inline uint32_t utf8(const char *&p,const char *end){
 if(p>=end)return 0;
 unsigned c=static_cast<unsigned char>(*p++);
 if(c<0x80)return c;
 unsigned n=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:0;
 if(!n||end-p<int(n))return 0xfffd;
 unsigned v=c&((1u<<(6-n))-1u);
 const char *q=p;
 for(unsigned i=0;i<n;++i){unsigned t=static_cast<unsigned char>(*q++);if((t&0xc0)!=0x80)return 0xfffd;v=(v<<6)|(t&63);}
 if((n==1&&v<0x80)||(n==2&&v<0x800)||(n==3&&v<0x10000)||v>0x10ffff||(v>=0xd800&&v<=0xdfff))return 0xfffd;
 p=q;return v;
}
class Font {
 std::vector<Glyph> glyphs;
 std::vector<unsigned char> alpha;
 public:
 int ascent=0,descent=0;
 bool load(const char *path){
  auto *f=std::fopen(path,"rb");if(!f)return false;
  struct File {
    std::FILE *handle;
    bool read(void *to,size_t n){return std::fread(to,1,n,handle)==n;}
  } file{f};
  bool ok=read(file) && std::fgetc(f)==EOF;
  std::fclose(f);return ok;
 }
 template<class Reader> bool read(Reader &file){
  unsigned char h[20]; if(!file.read(h,20)||h[0]!='T'||h[1]!='R'||h[2]!='F'||h[3]!='1')return false;
  uint32_t count=u32(h+4),bytes=u32(h+16);
  int a=s32(h+8),d=s32(h+12);
  if(count==0||count>4096||bytes>8*1024*1024||a<0||a>512||d<0||d>512)return false;
  std::vector<Glyph> gs;gs.reserve(count);
  for(uint32_t i=0;i<count;++i){
    unsigned char r[20];if(!file.read(r,20))return false;
    Glyph g{u32(r),u16(r+4),u16(r+6),s16(r+8),s16(r+10),s32(r+12),u32(r+16)};
    if(g.w>512||g.h>512||g.advance<0||g.advance>32768||g.offset>bytes||uint64_t(g.offset)+uint64_t(g.w)*g.h>bytes||(i&&g.cp<=gs.back().cp))return false;
    gs.push_back(g);
  }
  std::vector<unsigned char> pixels(bytes);
  if(!file.read(pixels.data(),bytes))return false;
  glyphs.swap(gs);alpha.swap(pixels);ascent=a;descent=d;
  return true;
 }
 const Glyph *find(uint32_t cp)const{
  auto findcp=[&](uint32_t c)->const Glyph*{auto i=std::lower_bound(glyphs.begin(),glyphs.end(),c,[](const Glyph &g,uint32_t v){return g.cp<v;});return i!=glyphs.end()&&i->cp==c?&*i:nullptr;};
  auto g=findcp(cp);return g?g:findcp('?');
 }
 int measure(const std::string &text,int tracking=0)const{
  int64_t pen=0,best=0;bool any=false;const char *p=text.data(),*end=p+text.size();
  while(p<end){uint32_t cp=utf8(p,end);if(cp=='\n'){best=std::max(best,pen);pen=0;any=false;continue;}if(auto g=find(cp)){if(any)pen+=64*tracking;pen+=g->advance;any=true;}}
  return int((std::max(best,pen)+63)/64);
 }
 void draw(uint32_t *dst,int w,int h,int stride,int x,int baseline,const std::string &text,uint32_t rgb,uint8_t opacity=255,int tracking=0)const{
  if(!dst||w<=0||h<=0||stride<w||!opacity)return;
  int64_t pen=int64_t(x)*64;int start=x;bool any=false;const char *p=text.data(),*end=p+text.size();
  int cr=(rgb>>16)&255,cg=(rgb>>8)&255,cb=rgb&255;
  while(p<end){
   uint32_t cp=utf8(p,end);if(cp=='\n'){baseline+=ascent+descent;pen=int64_t(start)*64;any=false;continue;}
   auto g=find(cp);if(!g)continue;if(any)pen+=64*tracking;any=true;
   int gx=int(pen/64)+g->left,gy=baseline+g->top;pen+=g->advance;
   int lx=std::max(0,-gx),rx=std::min(int(g->w),w-gx),ly=std::max(0,-gy),ry=std::min(int(g->h),h-gy);
   if(lx>=rx||ly>=ry)continue;
   for(int j=ly;j<ry;++j){auto s=alpha.data()+g->offset+size_t(j)*g->w;auto row=dst+size_t(gy+j)*stride;
    for(int i=lx;i<rx;++i){unsigned a=(unsigned(s[i])*opacity+127)/255;if(!a)continue;
     auto &d=row[gx+i];unsigned b=255-a;
     unsigned r=(cr*a+((d>>16)&255)*b+127)/255,gr=(cg*a+((d>>8)&255)*b+127)/255,bl=(cb*a+(d&255)*b+127)/255;
     d=0xff000000u|(r<<16)|(gr<<8)|bl;
    }
   }
  }
 }
};
}
