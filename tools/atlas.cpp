#define TEST_IDLE
#include "../idle.cpp"
#include <cassert>
int main(){
 SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO)==0);
 auto window=SDL_CreateWindow("bench",0,0,1920,1080,SDL_WINDOW_HIDDEN);
 auto r=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
 if(!r){puts(SDL_GetError());return 1;}
 SDL_RendererInfo info;SDL_GetRendererInfo(r,&info);puts(info.name);
 Animation a;assert(a.load());
 auto finish=(void(*)())SDL_GL_GetProcAddress("glFinish");assert(finish);auto get=(const unsigned char*(*)(unsigned))SDL_GL_GetProcAddress("glGetString");printf("%s\n",get(0x1F01));
 auto ms=[](){return 1000.*SDL_GetPerformanceCounter()/SDL_GetPerformanceFrequency();};
 for(int mode=0;mode<2;++mode){
    SDL_Texture* tex[3]{};
    auto t=ms();
    for(int j=0;j<(mode?3:1);j++){
        tex[j]=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,mode?SDL_TEXTUREACCESS_STATIC:SDL_TEXTUREACCESS_STREAMING,a.w*(mode?8:1),a.h*(mode?6:1));
        assert(tex[j]);SDL_SetTextureBlendMode(tex[j],SDL_BLENDMODE_BLEND);
    }
    auto src=[&](int i){return SDL_Rect{i%8*a.w,i%48/8*a.h,a.w,a.h};};
    if(mode)for(int i=0;i<144;i++){
        auto rect=src(i);assert(a.decode(i));assert(!SDL_UpdateTexture(tex[i/48],&rect,a.image->pixels,a.image->pitch));
    }
    auto last=mode?SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,6*a.w,a.h):nullptr;
    if(mode){
        assert(last);SDL_SetTextureBlendMode(last,SDL_BLENDMODE_BLEND);
        for(int i=144;i<150;i++){auto rect=src(i);assert(a.decode(i));assert(!SDL_UpdateTexture(last,&rect,a.image->pixels,a.image->pitch));}
    }
    finish();printf("atlas=%d init=%.2f ",mode,ms()-t);t=ms();
    for(int i=0;i<150;i++){
        auto rect=src(i);
        if(!mode){assert(a.decode(i));assert(!SDL_UpdateTexture(tex[0],nullptr,a.image->pixels,a.image->pitch));}
        SDL_RenderClear(r);assert(!SDL_RenderCopy(r,mode?(i<144?tex[i/48]:last):tex[0],mode?&rect:nullptr,&a.dest));SDL_RenderPresent(r);finish();
    }
    printf("draw=%.3f ms\n",(ms()-t)/150);
    for(auto p:tex)if(p)SDL_DestroyTexture(p);
    if(last)SDL_DestroyTexture(last);
 }
 SDL_DestroyRenderer(r);SDL_DestroyWindow(window);
}
