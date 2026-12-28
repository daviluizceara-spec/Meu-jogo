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
    bool gamepad=false;
    bool load(){
#ifdef PS4
        Data f("/app0/assets/npc.bin");
#else
        Data f("assets/npc.bin");
#endif
        char tag[4];
        if(!f.read(tag,4) || memcmp(tag,"NPC2",4)) return false;
        for(auto &b:banks) if(!b.read(f)) return false;
        for(int i=0;i<4;i++){
            int w=Tale::people[i].size;
            if(banks[i].size!=4*(w*w*6+218*218*3)) return false;
        }
        auto &shared=banks[4];
        if(!shared.expand()) return false;
        free(shared.source);shared.source=nullptr;
        return shared.size==88*88*4*8 && select(Ruins::Spring);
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
    static void blit(Ink ui,const unsigned *src,int x,int y,int w,int h,unsigned color=0xffffff){
        for(int j=y<0?-y:0;j<h && y+j<height;j++){
            for(int i=x<0?-x:0;i<w && x+i<width;i++){
                unsigned &d=ui.buf[(y+j)*width+x+i];
                unsigned p=src[j*w+i];
                d=Nascente::over(d,color==0xffffff?p:Grading::modulate(p,color));
            }
        }
    }
    void icon(Ink ui,int id,int x,int y) const {
        blit(ui,(unsigned*)banks[4].data+id*88*88,x-44,y-44,88,88);
    }
    void world(Ink ink,const Motion &m,const Journey *j,unsigned color=0xffffff) {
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
            blit(ink,src,x-w/2,y-(w*430+224)/448,w,w,color);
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
    void diary(unsigned *dst,unsigned bits,int record)const{
        using namespace Interface;
        Canvas u{dst};
        Ink ink{dst,0,0,1};
        u.panel(204,118,1512,844);
        u.header(220,"Diário de viagem");
        u.icon(Book,612,171);
        u.rect(736,309,1,513,0x766447);
        for(int k=0;k<4;k++){
            auto &p=Tale::people[k];
            int y=366+k*112;
            bool known=bits&p.accepted;
            if(record==k){u.rect(265,y-46,438,92,0x273440);u.icon(Pointer,278,y-12);}
            u.text(Label,321,y,known?p.title:"—",k==record?bright:ivory);
            u.text(Small,321,y+32,bits&p.completed?"Concluída":known?"Em andamento":"Sem pedido",muted);
        }
        auto &p=Tale::people[record];
        bool accepted=bits&p.accepted;
        u.text(Menu,786,360,accepted?p.name:"Registros",bright);
        int count=0;
        for(int k=0;k<p.count;k++){
            auto &g=p.goals[k];
            bool found=bits&g.bit;
            if(!accepted&&!found)continue;
            int y=454+count++*83;
            if(found)icon(ink,g.icon,820,y-9);
            else u.icon(Pointer,800,y-18,false,false,112);
            u.wrap(Small,879,y,764,g.text,found?aqua:ivory);
        }
        if(!count) u.text(Body,785,491,"Nenhum registro nesta página.",muted);
        if(bits&p.completed){
            u.rect(788,687,840,1,0x766447);
            icon(ink,p.icon,833,750);
            u.text(Body,896,761,p.reward,bright);
            if(record==3)u.text(Small,788,826,"No alto do Abismo, a saída à direita leva direto à Vigília.",muted);
        }
        u.center(Small,898,gamepad?"Cima e baixo   ·   Folhear        Círculo   ·   Voltar":"Setas   ·   Folhear        Esc   ·   Voltar",muted);
    }
    void overlay(Ink ui,const Journey &j,const Motion &m,const Combat &c)const{
        using namespace Interface;
        Canvas u{ui.buf};
        auto &b=j.book;
        if(m.site<0||m.sanctum||j.fade||c.lab.open)return;
        unsigned bits=j.journal.current.story();
        if(b.record>=0){diary(ui.buf,bits,b.record);return;}
        if(b.npc>=0 && b.npc==active){
            auto &p=Tale::people[active];
            auto &n=b.line();
            int rows=b.last()?n.count:0;
            int y=760-rows*43;
            u.panel(100,y,1720,1020-y);
            auto portrait=(unsigned*)banks[active].data+6*p.size*p.size+218*218*n.portrait;
            blit(ui,portrait,122,y+16,218,218);
            u.text(Label,370,y+52,p.name,bright);
            char num[24];snprintf(num,sizeof num,"%d  /  %d",b.page+1,n.pages);
            u.text(Small,1746,y+52,num,muted,1);
            u.wrap(Body,370,y+111,1380,n.line[b.page]);
            for(int i=0;i<rows;i++){
                int base=y+208+43*i;
                if(i==b.cursor)u.icon(Pointer,370,base-21);
                u.text(Label,421,base,n.choices[i].text,i==b.cursor?bright:muted);
            }
            u.text(Small,1746,984,b.failure?"Falha ao salvar. Confirme para tentar novamente.":
             gamepad?"Cruz   ·   Continuar       Círculo   ·   Sair       R2   ·   Diário":
             "Enter   ·   Continuar       Esc   ·   Sair       Tab   ·   Diário",muted,1);
            return;
        }
        int k=j.encounter(c,m);
        if(k>=0){
            bool person=Tale::anchors[k].goal<0;
            const char* label=gamepad?(person?"Cima   ·   Conversar":"Cima   ·   Examinar"):
                (person?"E   ·   Conversar":"E   ·   Examinar");
            int w=u.measure(Label,label);
            u.rect(928-w/2,913,w+64,64,0x121b27,225);
            u.center(Label,954,label,bright);
        }
        if(b.notice>0 && !j.toast){
            const char *label=b.failure?"Falha ao salvar. Tente novamente.":"Missão aceita";
            bool pic=!b.failure&&b.item>=0;
            if(pic){
                static const char *names[]={"Registro perdido","Semente antiga","Marca de corrente","Registro do Arquivo"};
                label=b.item<4?Tale::people[b.item].reward:names[b.item-4];
            }
            int w=u.measure(Label,label);
            u.rect(890-w/2,54,w+140,99,0x121b27,236);
            if(pic)icon(ui,b.item,943-w/2,103);
            u.text(Label,(pic?987:960)-w/2,113,label,bright);
        }
    }
};
