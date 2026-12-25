#define SDL_MAIN_HANDLED
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "../third_party/stb_image.h"
#include "../preview.h"
#include <cstdlib>
#define TEST_IDLE
#include "../idle.cpp"
#include <cassert>
#include <algorithm>
int main(){
 SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO)==0);
 Viewer v;
 v.screen=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGB888);
 Animation a[3];int counts[]={30,60,150};
 auto ms=[](){return SDL_GetPerformanceCounter()*1000.0/SDL_GetPerformanceFrequency();};
 for(int j=0;j<3;j++){
  double times[7];
  for(int n=0;n<7;n++){
   Animation b;b.count=counts[j];double t=ms();assert(b.load());times[n]=ms()-t;
  }
  auto& b=a[j];b.count=counts[j];assert(b.load());
  std::sort(times,times+7);
  printf("%d frames disk=%d buffers=%d load=%.3f ms\n",b.count,b.length,b.length+8*b.w*b.h,times[3]);
  double t=ms();
  for(int i=0;i<450;i++) assert(b.decode(b.at(i)));
  printf("decode per tick %.3f ms\n",(ms()-t)/450);
 }
 for(int k=0;k<150;k++){
  char path[100];
  for(int j=0;j<3;j++){
   auto& b=a[j];int idx=b.at(k);assert(b.decode(idx));
   SDL_Rect r=b.dest;
   auto s=v.screen;
   SDL_FillRect(s,nullptr,SDL_MapRGB(s->format,95,105,117));
   assert(SDL_BlitSurface(b.image,nullptr,s,&r)==0);
   snprintf(path,sizeof(path),"assets/idle/idle_%02d.png",(idx*150+b.count/2)/b.count);
   int w,h,c; auto pixels=stbi_load(path,&w,&h,&c,4);assert(pixels && w==1254 && h==1254);
   auto ref=halfSize(pixels,w,h);stbi_image_free(pixels);assert(ref);
   auto copy=SDL_CreateRGBSurfaceWithFormat(0,1920,1080,32,SDL_PIXELFORMAT_RGB888);assert(copy);
   SDL_FillRect(copy,nullptr,SDL_MapRGB(copy->format,95,105,117));
   SDL_Rect original={(1920-627)/2,(1080-627)/2,627,627};
   assert(SDL_SetSurfaceBlendMode(ref,SDL_BLENDMODE_BLEND)==0);
   assert(SDL_BlitSurface(ref,nullptr,copy,&original)==0);
   auto p=(Uint32*)s->pixels;auto q=(Uint32*)copy->pixels;
   for(int i=0;i<1920*1080;i++)if((p[i]^q[i])&0xffffff){printf("Mismatch %d %d %d %x %x\n",k,j,i,p[i],q[i]);return 1;}
   SDL_FreeSurface(copy);SDL_FreeSurface(ref);
  }
 }
 SDL_FreeSurface(v.screen);
 printf("450 RGB checks passed\n");
}
