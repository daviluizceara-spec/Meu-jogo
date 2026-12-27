#pragma once
#include "story.h"
#include "nascente.h"
#include "spring_stream.h"

struct NpcArt {
    struct Bank {
        int size=0, packed=0;
        char *source=nullptr;
        unsigned char *data=nullptr;
        ~Bank(){free(source);free(data);}
        bool read(Data &f) {
            if(!f.read(&size,4) || !f.read(&packed,4) || size<1 || size>3000000 ||
               packed<1 || packed>3000000) return false;
            source=(char*)malloc(packed);
            return source && f.read(source,packed);
        }
        void release(){free(data);data=nullptr;}
        bool expand(){
            if(data) return true;
            data=(unsigned char*)malloc(size);
            if(data && stbi_zlib_decode_buffer((char*)data,size,source,packed)==size) return true;
            release();return false;
        }
    } banks[5];
    int active=-1;
    struct Glyph { int x,y,w,h,step; const unsigned char *mask; };
    Glyph glyph[3][197];
    static constexpr unsigned gold=0xffebc98d, white=0xfff9f2df, mist=0xffb3d8d7;
    bool load(){
#ifdef PS4
        Data f("/app0/assets/npc.bin");
#else
        Data f("assets/npc.bin");
#endif
        char tag[4];
        if(!f.read(tag,4) || memcmp(tag,"NPC1",4)) return false;
        for(auto &b:banks) if(!b.read(f)) return false;
        for(int i=0;i<4;i++){
            int w=Tale::people[i].size;
            if(banks[i].size!=4*(w*w*6+288*288*3)) return false;
        }
        auto &shared=banks[4];
        if(!shared.expand()) return false;
        free(shared.source);shared.source=nullptr;
        int pos=88*88*4*8;
        for(auto &font:glyph) for(auto &g:font){
            if(pos+5>shared.size) return false;
            auto p=shared.data+pos;
            g={int(int8_t(p[0])),int(int8_t(p[1])),p[2],p[3],p[4],p+5};
            pos+=5+g.w*g.h;
        }
        return pos==shared.size && select(Ruins::Spring);
    }
    bool select(int site){
        int id=Tale::resident(site);
        if(id==active) return true;
        if(active>=0) banks[active].release();
        active=-1;
        if(id>=0 && !banks[id].expand()) return false;
        active=id;
        return true;
    }
    const Glyph &next(const char *&s,int font) const {
        unsigned c=(unsigned char)*s++;
        if(c>=192){
            int n=c>=224?2:1;
            c&=n==2?15:31;
            while(n-- && *s) c=c*64+(*s++&63);
        }
        int index=c>=32 && c<=126?int(c)-32:c>=160 && c<=255?int(c)-65:31;
        const unsigned extra[]={8230,8212,8211,8217,8220,8221};
        for(int i=0;i<6;i++) if(extra[i]==c) index=191+i;
        return glyph[font][index];
    }
    int measure(const char *s,int font=0) const {
        int w=0;
        while(*s) w+=next(s,font).step;
        return w;
    }
    // Runtime UTF-8 typesetting using the same serif family as the opening.
    int text(Ink ui,int x,int y,const char *s,unsigned color,int font=0,int wrap=0) const {
        int start=x,rows=1;
        while(*s){
            if(wrap && *s==' '){
                const char *word=s;
                int length=next(word,font).step;
                while(*word && *word!=' ') length+=next(word,font).step;
                if(x+length>start+wrap){x=start;y+=47;++s;++rows;continue;}
            }
            auto &g=next(s,font);
            for(int v=0;v<g.h;v++) for(int u=0;u<g.w;u++)
                ui.screenPixel(x+g.x+u,y+g.y+v,color,g.mask[v*g.w+u]);
            x+=g.step;
        }
        return rows;
    }
    static void blit(Ink ui,const unsigned *src,int x,int y,int w,int h){
        for(int j=y<0?-y:0;j<h && y+j<height;j++){
            for(int i=x<0?-x:0;i<w && x+i<width;i++){
                unsigned &d=ui.buf[(y+j)*width+x+i];
                d=Nascente::over(d,src[j*w+i]);
            }
        }
    }
    void icon(Ink ui,int id,int x,int y) const {
        blit(ui,(unsigned*)banks[4].data+id*88*88,x-44,y-44,88,88);
    }
    void world(Ink ink,const Motion &m,const Journey *j) {
        if(!select(m.site) || m.site<0 || m.sanctum) return;
        Tale::Book idle;
        const auto &b=j?j->book:idle;
        if(active>=0){
            auto &a=Tale::anchors[active];
            int x=ink.project(a.x-ink.cx),y=ink.project(a.y-ink.cy);
            int w=Tale::people[active].size;
            using S=ruins_npc::State;
            auto pose=ruins_npc::sample(b.npc==active?S::Talk:b.gesture?S::Interact:S::Idle,
                                         uint64_t(b.clock)*1000/120);
            Nascente::lightPool(ink,x,y,w/3,11,0xff050811,197);
            auto src=(unsigned*)banks[active].data+pose.frame*w*w;
            blit(ink,src,x-w/2,y-(w*430+224)/448,w,w);
        }
        if(!j) return;
        for(auto &a:Tale::anchors){
            if(a.site!=m.site || a.goal<0) continue;
            auto &goal=Tale::people[a.person].goals[a.goal];
            if(j->journal.current.story()&goal.bit) continue;
            int x=ink.project(a.x-ink.cx),y=ink.project(a.y-ink.cy)-57+int(4*sinf(m.time*2+a.x));
            Nascente::lightPool(ink,x,y,85,85,0xff9ffbea,55);
            icon(ink,goal.icon,x,y);
        }
    }
    static void panel(Ink ui,int x,int y,int w,int h) {
        for(int j=0;j<h;j++){
            unsigned shade=blend2(0xff172333,0xff0b0d19,j*255/h);
            auto row=ui.buf+(y+j)*width+x;
            for(int i=0;i<w;i++) row[i]=blend2(row[i],shade,239);
        }
        for(int v:{y+4,y+h-5}) {
            ui.line(x+8,v,x+w-9,v,0xc49660,182);
            for(int d:{1,-1}){
                int u=d>0?x+12:x+w-13;
                ui.diamond(u,v,6,6,gold);
                ui.line(u+d*12,v+(v==y+4?5:-5),u+d*67,v+(v==y+4?5:-5),gold,177);
            }
        }
    }
    void overlay(Ink ui,const Journey &j,const Motion &m,const Combat &c) const {
        auto &b=j.book;
        if(m.site<0 || m.sanctum || j.fade || c.lab.open) return;
        int y=(m.y-m.camY)*2/3>710?132:668;
        unsigned bits=j.journal.current.story();
        if(b.record>=0){
            auto &p=Tale::people[b.record];
            panel(ui,320,204,1280,672);
            text(ui,400,275,"Diário de viagem",gold,2);
            char num[24];snprintf(num,sizeof num,"%d   /   4",b.record+1);
            text(ui,1410,272,num,mist);
            ui.line(400,304,1510,304,gold,117);
            text(ui,400,365,p.title,white,1);
            text(ui,400,409,p.name,mist);
            bool complete=bits&p.completed;
            if(!(bits&p.accepted))
                text(ui,400,520,"Pedido ainda não aceito.",mist,1);
            else for(int i=0;i<p.count;i++){
                auto &g=p.goals[i];
                bool found=bits&g.bit;
                ui.diamond(415,475+58*i,9,12,found?gold:0x596880);
                text(ui,451,484+58*i,g.text,found?gold:white);
            }
            if(complete){
                icon(ui,p.icon,443,670);
                text(ui,510,684,p.reward,gold,1);
                if(b.record==3)
                    text(ui,400,755,"No alto do Abismo, a saída à direita leva direto à Vigília.",mist);
            }
#ifdef PS4
            text(ui,400,830,"Cima / baixo   ·   Folhear                    R2   ·   Voltar",mist);
#else
            text(ui,400,830,"Cima / baixo   ·   Folhear                    Tab / R2   ·   Voltar",mist);
#endif
            return;
        }
        if(b.npc>=0 && b.npc==active){
            auto &p=Tale::people[active];
            auto &n=b.line();
            panel(ui,156,y,1608,376);
            Nascente::lightPool(ui,350,y+189,188,176,0xff9ba5ba,39);
            auto portrait=(unsigned*)banks[active].data+6*p.size*p.size+288*288*n.portrait;
            blit(ui,portrait,205,y+43,288,288);
            ui.line(516,y+46,516,y+323,gold,110);
            ui.diamond(516,y+185,6,12,gold);
            text(ui,570,y+66,p.name,gold,2);
            char num[24];snprintf(num,sizeof num,"%d   /   %d",b.page+1,n.pages);
            text(ui,1601,y+59,num,mist);
            text(ui,570,y+125,n.line[b.page],white,1,1120);
            if(b.last()){
                for(int i=0;i<n.count;i++){
                    int v=y+220+41*i;
                    bool selected=i==b.cursor;
                    if(selected){
                        ui.diamond(583,v-9,8,10,gold);
                        ui.line(597,v-9,608,v-9,gold,200);
                    }
                    text(ui,623,v,n.choices[i].text,selected?gold:mist);
                }
            } else text(ui,570,y+287,"Continuar…",gold);
            ui.line(569,y+318,1690,y+318,gold,75);
            text(ui,570,y+352,b.failure?"Falha ao salvar. Confirme para tentar novamente.":
#ifdef PS4
                 "Cruz   ·   Confirmar          Círculo   ·   Sair          R2   ·   Diário",mist);
#else
                 "E / Cruz   ·   Confirmar      Esc / Círculo   ·   Sair      Tab / R2   ·   Diário",mist);
#endif
            return;
        }
        int k=j.encounter(c,m);
        if(k>=0){
            auto &a=Tale::anchors[k];
#ifdef PS4
            const char *label=a.goal<0?"Cima   ·   Conversar":"Cima   ·   Examinar";
#else
            const char *label=a.goal<0?"E / Cima   ·   Conversar":"E / Cima   ·   Examinar";
#endif
            int w=measure(label);
            panel(ui,930-w/2,913,w+60,64);
            text(ui,960-w/2,954,label,gold);
        }
        if(b.notice>0 && !j.toast){
            const char *label=b.failure?"Falha ao salvar. Tente novamente.":"Missão aceita";
            if(!b.failure && b.item>=0){
                static const char *names[]={"Registro perdido","Semente antiga","Marca de corrente","Registro do Arquivo"};
                label=b.item<4?Tale::people[b.item].reward:names[b.item-4];
            }
            int w=measure(label);
            panel(ui,890-w/2,42,w+140,102);
            if(b.item>=0 && !b.failure) icon(ui,b.item,943-w/2,93);
            text(ui,(b.item>=0 && !b.failure?987:960)-w/2,102,label,gold);
        }
    }
};
