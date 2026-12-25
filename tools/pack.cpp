#include <SDL2/SDL.h>
#include "../preview.h"
#include "../third_party/lz4hc.h"
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cassert>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "../third_party/stb_image.h"
using namespace std;
int main(int argc,char**argv){
    assert(argc==2);
    int x0=627,y0=627,x1=0,y1=0;
    vector<SDL_Surface*> imgs;
    for(int k=0;k<150;k++){
        char path[256];snprintf(path,sizeof(path),"%s/idle_%02d.png",argv[1],k);
        int w,h,n;auto pixels=stbi_load(path,&w,&h,&n,4);
        assert(pixels&&w==1254&&h==1254);
        auto img=halfSize(pixels,w,h);stbi_image_free(pixels);
        imgs.push_back(img);
        for(int y=0;y<627;y++)for(int x=0;x<627;x++)
            if(((Uint32*)img->pixels)[y*627+x]>>24){
                x0=min(x0,x);x1=max(x1,x);y0=min(y0,y);y1=max(y1,y);
            }
    }
    int w=x1-x0+1,h=y1-y0+1,len=w*h*4;
    printf("crop %d %d %d %d\n",x0,y0,w,h);
    for(int count:{30,60,150}){
        char file[80];sprintf(file,"assets/%d.bin",count);
        FILE* f=fopen(file,"wb");assert(f);
        unsigned header[]={0x314c4449,unsigned(count),unsigned(x0),unsigned(y0),unsigned(w),unsigned(h)};
        fwrite(header,4,6,f);
        vector<unsigned char> prev(len),raw(len),delta(len);
        vector<char> packed(LZ4_compressBound(len));
        for(int i=0;i<count;++i){
            auto img=imgs[(i*150+count/2)/count];
            for(int y=0;y<h;y++)memcpy(&raw[y*w*4],(char*)img->pixels+(y+y0)*img->pitch+x0*4,w*4);
            for(int j=0;j<len;j++)delta[j]=raw[j]-(i%15?prev[j]:0);
            int bytes=LZ4_compress_HC((char*)delta.data(),packed.data(),len,packed.size(),6);
            assert(bytes>0);
            fwrite(&bytes,4,1,f);fwrite(packed.data(),1,bytes,f);
            prev.swap(raw);
        }
        assert(!fclose(f));
    }
    for(auto img:imgs)SDL_FreeSurface(img);
}
