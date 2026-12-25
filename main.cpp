#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cycle.h"
#include "third_party/lz4.h"

struct Animation {
    int count=150, current=-1, w=0,h=0, length=0;
    SDL_Rect dest{};
    unsigned char* data=nullptr;
    unsigned char* delta=nullptr;
    SDL_Surface* image=nullptr;
    const char* blocks[150]{};
    int sizes[150]{};
    ~Animation(){SDL_FreeSurface(image);free(data);free(delta);}
    bool load(){
        char path[80];
#ifdef PS4
        const char* root="/app0/assets";
#else
        const char* root="assets";
#endif
        snprintf(path,sizeof(path),"%s/%d.bin",root,count);
        FILE* file=fopen(path,"rb");
        if(!file)return false;
        fseek(file,0,SEEK_END);
        long bytes=ftell(file);
        rewind(file);
        if(bytes<24||bytes>64*1024*1024){fclose(file);return false;}
        length=int(bytes);
        data=(unsigned char*)malloc(length);
        bool ok=data && fread(data,1,length,file)==(size_t)length;
        fclose(file);
        if(!ok)return false;
        unsigned meta[6];memcpy(meta,data,24);
        if(meta[0]!=0x314c4449||meta[1]!=unsigned(count)||meta[2]>627||meta[3]>627||
           !meta[4]||!meta[5]||meta[4]>627-meta[2]||meta[5]>627-meta[3]) return false;
        w=meta[4];h=meta[5];
        dest={(1920-627)/2+int(meta[2]),(1080-627)/2+int(meta[3]),w,h};
        int pos=24;
        for(int i=0;i<count;i++){
            if(pos>length-4)return false;
            memcpy(&sizes[i],data+pos,4);pos+=4;
            if(sizes[i]<1||sizes[i]>length-pos)return false;
            blocks[i]=(const char*)data+pos;pos+=sizes[i];
        }
        image=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        delta=(unsigned char*)malloc(w*h*4);
        return pos==length && image && image->pitch==w*4 && delta &&
            SDL_SetSurfaceBlendMode(image,SDL_BLENDMODE_BLEND)==0 && decode(0);
    }
    bool decode(int index){
        if(index==current)return true;
        int first=index-index%15;
        if(current>=first&&current<index)first=current+1;
        int bytes=w*h*4;
        auto pixels=(unsigned char*)image->pixels;
        for(int i=first;i<=index;i++){
            auto out=i%15?delta:pixels;
            if(LZ4_decompress_safe(blocks[i],(char*)out,sizes[i],bytes)!=bytes)return false;
            if(i%15)for(int j=0;j<bytes;++j)pixels[j]+=delta[j];
        }
        current=index;return true;
    }
    int at(Uint64 tick)const{return frameAt(tick)*count/frames;}
};

struct Viewer {
    Animation anim;
    SDL_Window* window=nullptr;
    SDL_Surface* screen=nullptr;
    SDL_Renderer* renderer=nullptr;
    SDL_Texture* texture=nullptr;
    SDL_Joystick* pad=nullptr;
#ifdef PS4
    bool show=true;
#else
    bool show=false;
#endif
    ~Viewer(){
        if(pad)SDL_JoystickClose(pad);
        if(texture)SDL_DestroyTexture(texture);
        if(renderer)SDL_DestroyRenderer(renderer);
        if(window)SDL_DestroyWindow(window);
    }
    void rect(SDL_Rect box,Uint8 c){
        if(renderer){SDL_SetRenderDrawColor(renderer,c,c,c,255);SDL_RenderFillRect(renderer,&box);}
        else SDL_FillRect(screen,&box,SDL_MapRGB(screen->format,c,c,c));
    }
    void fps(int value){
        // 3 by 5 bitmap digits followed by FPS.
        const unsigned glyph[]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695,31204,31716,31183};
        int digits[]={value/100%10,value/10%10,value%10,10,11,12};
        rect({48,48,120,36},16);
        for(int i=0;i<6;i++)for(int j=0;j<15;j++)
            if((i||digits[i]) && (glyph[digits[i]]&(1u<<(14-j))))
                rect({56+16*i+4*(j%3)+(i>2?10:0),56+4*(j/3),4,4},245);
    }
    bool run(){
        if(!anim.load()){fprintf(stderr,"Falha ao carregar assets/%d.bin\n",anim.count);return false;}
        window=SDL_CreateWindow("Idle",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1920,1080,0);
        if(!window)return false;
#ifndef PS4
        renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
        if(renderer){
            texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,anim.w,anim.h);
            if(!texture||SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)<0){
                SDL_DestroyRenderer(renderer);texture=nullptr;renderer=nullptr;
            }
        }
#else
        if(SDL_InitSubSystem(SDL_INIT_JOYSTICK)==0 && SDL_NumJoysticks()>0)pad=SDL_JoystickOpen(0);
#endif
        if(!renderer && !(screen=SDL_GetWindowSurface(window)))return false;
        auto freq=SDL_GetPerformanceFrequency();
        if(!freq)return false;
        Uint64 start=SDL_GetPerformanceCounter(),since=start,next=0;
        int shown=0,rate=0,uploaded=-1;
        for(;;){
            SDL_Event e;
            while(SDL_PollEvent(&e)){
                if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE))return true;
                if((e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_F3)||e.type==SDL_JOYBUTTONDOWN)show=!show;
                if(e.type==SDL_RENDER_DEVICE_RESET)uploaded=-1;
            }
            auto now=SDL_GetPerformanceCounter();
            auto tick=(now-start)*displaysPerSecond/freq;
            if(tick<next){SDL_Delay(1);continue;}
            next=tick+1;
            if(now-since>=freq){rate=int(shown*double(freq)/(now-since)+.5);since=now;shown=0;}
            if(!anim.decode(anim.at(tick)))return false;
            if(renderer){
                if(uploaded!=anim.current && SDL_UpdateTexture(texture,nullptr,anim.image->pixels,anim.image->pitch)<0)return false;
                uploaded=anim.current;
                SDL_SetRenderDrawColor(renderer,95,105,117,255);
                if(SDL_RenderClear(renderer)<0||SDL_RenderCopy(renderer,texture,nullptr,&anim.dest)<0)return false;
            }else{
                SDL_Rect dest=anim.dest;
                if(SDL_FillRect(screen,nullptr,SDL_MapRGB(screen->format,95,105,117))<0||
                   SDL_BlitSurface(anim.image,nullptr,screen,&dest)<0)return false;
            }
            if(show)fps(rate);
            if(renderer)SDL_RenderPresent(renderer);
            else if(SDL_UpdateWindowSurface(window)<0)return false;
            shown++;
        }
    }
};
#ifndef TEST_IDLE
int main(int argc,char**argv){
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO))return 1;
    int result=1;
    {
        Viewer viewer;
#ifndef PS4
        for(int i=1;i<argc;++i){
            if(!strcmp(argv[i],"30"))viewer.anim.count=30;
            if(!strcmp(argv[i],"60"))viewer.anim.count=60;
            if(!strcmp(argv[i],"--fps"))viewer.show=true;
        }
#endif
        if(viewer.run())result=0;
        else fprintf(stderr,"%s\n",SDL_GetError());
    }
    SDL_Quit();return result;
}
#endif
