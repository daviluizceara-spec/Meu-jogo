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
    const unsigned char *portrait=nullptr;
    bool gamepad=false;
    bool load(){
#ifdef PS4
        Data f("/app0/assets/lua-npc.bin");
#else
        Data f("assets/lua-npc.bin");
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
        return shared.size==88*88*4*8;
    }
    unsigned char *decodePortrait(int id) const {
        const auto &b=banks[id];
        auto *rgba=static_cast<unsigned char*>(malloc(b.size));
        if (rgba && stbi_zlib_decode_buffer(reinterpret_cast<char*>(rgba),b.size,b.source,b.packed)==b.size)
            return rgba;
        free(rgba);
        return nullptr;
    }
    static void blit(Ink ui,const unsigned *src,int x,int y,int w,int h,unsigned color=0xffffff,unsigned opacity=256){
        for(int j=y<0?-y:0;j<h && y+j<height;j++){
            for(int i=x<0?-x:0;i<w && x+i<width;i++){
                unsigned &d=ui.buf[(y+j)*width+x+i];
                unsigned p=src[j*w+i];
                p=color==0xffffff?p:Grading::modulate(p,color);
                d=Nascente::over(d,opacity==256?p:blend2(0,p,opacity));
            }
        }
    }
    void icon(Ink ui,int id,int x,int y,unsigned opacity=256) const {
        blit(ui,(unsigned*)banks[4].data+id*88*88,x-44,y-44,88,88,0xffffff,opacity);
    }
    void world(Ink ink,const Motion &m,const Journey *j,unsigned color=0xffffff) {
        if(m.site<0 || m.sanctum) return;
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
            auto src=reinterpret_cast<const unsigned*>(portrait)+pose.frame*w*w;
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
    void diary(unsigned *dst,unsigned bits,int record,bool category=false,int alpha=255)const{
        using namespace Interface;
        kit().paintBackground(dst,1);
        Canvas u{dst};
        u.pageHeading("Diário",alpha);
        u.rect(780,278,1,535,seam,158);
        if(category){
            const char *labels[]={"Em andamento","Concluídas","Registros"};
            for(int k=0;k<3;++k){
                int y=349+99*k;
                if(k==record)u.stamp(Pointer,301,y-9,alpha);
                u.text(Body,349,y,labels[k],k==record?bright:muted,0,alpha);
            }
            u.stamp(Book,1300,346,alpha);
            u.text(Menu,1300,449,record==2?"Registros da Jornada":labels[record],ivory,2,alpha);
            int y=544;
            for(const auto &person:Tale::people){
                bool accepted=bits&person.accepted, complete=bits&person.completed;
                bool found=false;
                for(int k=0;k<person.count;++k)found|=bits&person.goals[k].bit;
                if((!accepted && (record!=2||!found)) || (record==0&&complete) || (record==1&&!complete))continue;
                u.text(Label,900,y,person.title,ivory,0,alpha);
                if(record!=2){
                    if(complete)u.text(Small,1320,y,person.reward,muted,0,alpha);
                    else for(int q=0;q<person.count;++q){
                        const auto &g=person.goals[q];
                        if(bits&g.bit)continue;
                        u.wrap(Small,900,y+36,735,g.text,muted);
                        break;
                    }
                }else u.text(Small,1320,y,person.name,muted,0,alpha);
                y+=85;
            }
            if(y==544)u.text(Small,1300,560,"As descobertas serão exibidas aqui.",muted,2,alpha);
        }else{
            const auto &p=Tale::people[record];
            bool accepted=bits&p.accepted;
            for(int k=0;k<4;++k){
                int y=341+99*k;
                if(k==record)u.stamp(Pointer,301,y-10,alpha);
                u.text(Body,349,y,bits&Tale::people[k].accepted?Tale::people[k].title:"Registro em branco",
                       record==k?bright:muted,0,alpha);
            }
            u.stamp(Book,1300,346,alpha);
            u.text(Menu,1300,449,accepted?p.name:"Registros da Jornada",ivory,2,alpha);
            int y=548;
            for(int k=0;k<p.count;++k){
                auto &g=p.goals[k];
                bool found=bits&g.bit;
                if(!accepted&&!found)continue;
                u.stamp(found?Flower:Pointer,852,y-10,found?255:120);
                u.wrap(Small,911,y,710,g.text,found?aqua:muted);
                y+=80;
            }
            if(!accepted&&y==548)u.text(Small,1300,559,"Converse com os habitantes para registrar um pedido.",muted,2,alpha);
            if(bits&p.completed)u.text(Label,1300,831,p.reward,bright,2,alpha);
        }
        const char *navigation=category?(gamepad?"Cruz · Abrir registro    Círculo · Voltar":"Enter · Abrir registro    Esc · Voltar"):
                                         (gamepad?"Direcional · Folhear    Círculo · Voltar":"Setas · Folhear    Esc · Voltar");
        u.footer(navigation,alpha);
    }
    void overlay(Ink ui,const Journey &j,const Motion &m,const Combat &c,bool reduced=false)const{
        using namespace Interface;
        Canvas u{ui.buf};
        auto &b=j.book;
        if(m.site<0||m.sanctum||j.fade||c.lab.open)return;
        unsigned bits=j.journal.current.story();
        if(b.record>=0){diary(ui.buf,bits,b.record);return;}
        if(b.local || (b.npc>=0 && b.npc==active)){
            const auto *n=b.local?nullptr:&b.line();
            int rows=n && b.last()?n->count:0;
            const auto &box=UiV3::dialog;
            const int x=box[0],w=box[2],height=box[3]+rows*43;
            const int screenY=int((m.y-m.camY-138)*(2.f/3));
            const int y=(screenY>565?box[1]:1010-height)+
                        (reduced?0:int(UiAnim::sample(7,0,b.age/13.0)));
            const int a=reduced?255:int(255*UiAnim::reveal(b.age,14));
            u.rect(x,y,w,height,night,a*242/255);
            u.corners(x-12,y-12,w+24,height+24,a);
            u.stamp(Filigree,960,y-29,a);
            if (n && portrait) {
                const int side=Tale::people[active].size;
                auto face=reinterpret_cast<const unsigned*>(portrait)+side*side*6+218*218*n->portrait;
                blit(ui,face,x-222,y+(height-218)/2,218,218,0xffffff,a);
            }
            u.center(Menu,y+63,b.local?b.localTitle:Tale::people[active].name,ivory,a);
            int spoken=u.wrap(Body,x+85,y+123,w-170,b.local?b.local[b.page]:n->line[b.page],ivory);
            int first=y+126+std::max(2,spoken)*43;
            for(int k=0;k<rows;++k){
                if(k==b.cursor)u.stamp(Pointer,x+88,first-10);
                u.text(Label,x+123,first,n->choices[k].text,k==b.cursor?bright:muted);
                first+=43;
            }
            const char *help=rows?(gamepad?"Direcional · Escolher    Cruz · Responder":"Setas · Escolher    Enter · Responder"):
                                   (gamepad?"Cruz · Continuar":"Enter · Continuar");
            u.text(Small,x+w-59,y+height-30,
                   b.failure?"Falha ao salvar. Confirme para tentar novamente.":help,muted,1,a);
            return;
        }
        int k=j.encounter(c,m);
        const auto target=k<0?j.specialNear(c,m):Special::None;
        if(k>=0){
            bool person=Tale::anchors[k].goal<0;
            u.hint(960,960,gamepad?"Cima":"E",person?"Conversar":"Examinar");
        }else if(target!=Special::None){
            const char *label=target==Special::Pilgrim?"Conversar":target==Special::Winch?"Operar guincho":
                              target==Special::Diary||target==Special::Inscription?"Ler":"Examinar";
            u.hint(960,960,gamepad?"Cima":"E",label);
        }
        if(b.notice>0 && !j.toast){
            const char *label=b.failure?"Falha ao salvar. Tente novamente.":"Missão aceita";
            bool pic=!b.failure&&b.item>=0;
            if(pic){
                static const char *names[]={"Registro perdido","Semente antiga","Marca de corrente","Registro do Arquivo"};
                label=b.item<4?Tale::people[b.item].reward:names[b.item-4];
            }
            int w=u.measure(Label,label);
            int a=int(255*UiAnim::envelope(b.notice,300,28,34,reduced));
            u.dy=reduced?0:int((255-a)*.04f);
            if(pic)icon(ui,b.item,876-w/2,91+u.dy,a);
            u.banner(102,label,a);
        }
    }
};
