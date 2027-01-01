#pragma once
#include "interativos.h"
#include "nascente.h"
#include <vector>

namespace Interactive {
struct Art {
    struct Frame {
        int w=0,h=0,left=0,top=0,sourceW=0,sourceH=0;
        std::vector<unsigned> pixels;
    };
    Frame frames[spriteCount];
    bool load(){
#ifdef PS4
        Data file("/app0/assets/lua-interactive.bin");
#else
        Data file("assets/lua-interactive.bin");
#endif
        char tag[4];
        if(!file.read(tag,4)||memcmp(tag,"INT8",4))return false;
        std::vector<char> packed;
        for(int index=0;index<spriteCount;index++){
            auto &f=frames[index];
            int h[7];
            if(!file.read(h,sizeof h)||h[0]<1||h[1]<1||h[0]>256||h[1]>256||
               abs(h[2])>512||abs(h[3])>512||h[4]<1||h[5]<1||h[4]>512||h[5]>512||
               h[6]<1||h[6]>512*1024)return false;
            f.w=h[0];f.h=h[1];f.left=h[2];f.top=h[3];f.sourceW=h[4];f.sourceH=h[5];
            packed.resize(h[6]);
            f.pixels.resize(f.w*f.h);
            int bytes=f.w*f.h*4;
            if(!file.read(packed.data(),packed.size())||
               stbi_zlib_decode_buffer(reinterpret_cast<char*>(f.pixels.data()),bytes,packed.data(),h[6])!=bytes)
                return false;
            const int limestone=profiles[archiveWall].art;
            if((index>=limestone&&index<limestone+3)||index>=spriteCount-3)
                for(auto &p:f.pixels)p=Light::tint(p,0x8a7969);
        }
        return true;
    }
    void paint(Ink ink,int id,float x,float y,float scale,float angle,bool mirror=false,int opacity=256)const{
        const auto &f=frames[id];
        if(f.pixels.empty()||scale<=0||opacity<=0)return;
        float px=(x-ink.cx)*ink.zoom,py=(y-ink.cy)*ink.zoom;
        float size=scale*ink.zoom,cosine=cosf(angle),sine=sinf(angle);
        float minX=width,maxX=0,minY=height,maxY=0;
        for(float u:{float(f.left),float(f.left+f.sourceW)})
            for(float v:{float(f.top),float(f.top+f.sourceH)}){
                float a=(mirror?-u:u)*size,b=v*size;
                float sx=px+a*cosine-b*sine,sy=py+a*sine+b*cosine;
                minX=fminf(minX,sx);maxX=fmaxf(maxX,sx);minY=fminf(minY,sy);maxY=fmaxf(maxY,sy);
            }
        int l=std::max(0,int(floorf(minX))),r=std::min(width,int(ceilf(maxX)));
        int top=std::max(0,int(floorf(minY))),bottom=std::min(height,int(ceilf(maxY)));
        if(l>=r||top>=bottom)return;
        float sx=(mirror?-1.f:1.f)*f.w/(f.sourceW*size),sy=f.h/(f.sourceH*size);
        float stepX=cosine*sx,stepY=-sine*sy;
        float tx=float(f.left)*f.w/f.sourceW,ty=float(f.top)*f.h/f.sourceH;
        for(int j=top;j<bottom;j++){
            float dx=l+.5f-px,dy=j+.5f-py;
            float u=dx*stepX+dy*sine*sx-tx,v=dx*stepY+dy*cosine*sy-ty;
            auto out=ink.buf+j*width+l;
            for(int i=l;i<r;i++,u+=stepX,v+=stepY,++out)
                if(u>=0&&u<f.w&&v>=0&&v<f.h){
                    unsigned p=f.pixels[int(v)*f.w+int(u)];
                    if(p>>24)*out=Nascente::over(*out,opacity==256?p:blend2(0,p,opacity));
                }
        }
    }
    void draw(Ink ink,const State &s)const{
        for(int i=0;i<s.count;i++){
            auto &p=s.props[i];const auto &f=p.profile();
            float impulse=0;
            if(p.recoil&&f.recoil>0){
                float t=1-p.recoil/float(f.recoil);
                impulse=sinf(pi*t)*(1-t)*p.direction;
            }
            bool mirror=f.plant&&p.state()==1&&p.bend<0;
            float tilt=f.plant?p.bend*.11f:f.solid?0:impulse*.11f;
            // Recoil the intact shape about its feet. Broken remnants always
            // lie on the same baseline and retain the scale of the intact pose.
            paint(ink,f.art+p.state(),p.x+(f.solid?0:impulse*8),p.y,p.scale,tilt,mirror);
        }
        for(int i=0;i<s.shardCount;i++){
            const auto &p=s.shards[i];
            int alpha=std::min(256,256*(p.life-p.age)/26);
            paint(ink,p.sprite,p.x,p.y,p.scale,p.angle,false,alpha);
        }
    }
};
}
