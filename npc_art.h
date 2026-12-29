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
    struct DiaryRow { int x,y,w,h; };
    static DiaryRow diaryRow(int k) { return {265,322+k*112,438,94}; }
    void diary(unsigned *dst,unsigned bits,int record)const{
        using namespace Interface;
        Canvas u{dst};
        Ink ink{dst,0,0,1};
        u.panel(204,118,1512,844);
        u.text(Small,266,175,"JORNADA  /  REGISTROS",bronze);
        u.text(Heading,260,244,"Diário de viagem");
        u.rule(263,274,1394);
        u.rect(736,309,1,513,0x766447);
        for(int k=0;k<4;k++){
            auto &p=Tale::people[k];
            int y=366+k*112;
            bool known=bits&p.accepted;
            auto r=diaryRow(k);
            if(record==k)u.selection(r.x,r.y,r.w,r.h);
            u.text(Label,321,y,known?p.title:"Registro em branco",k==record?bright:ivory);
            u.text(Small,321,y+32,bits&p.completed?"Concluída":known?"Em andamento":"Sem pedido",muted);
        }
        auto &p=Tale::people[record];
        bool accepted=bits&p.accepted;
        u.text(Small,786,336,accepted?"PEDIDO REGISTRADO":"AINDA SEM PEDIDO",bronze);
        u.text(Menu,786,393,accepted?p.name:"Página em branco",bright);
        int count=0;
        for(int k=0;k<p.count;k++){
            auto &g=p.goals[k];
            bool found=bits&g.bit;
            if(!accepted&&!found)continue;
            int y=475+count++*87;
            if(found)icon(ink,g.icon,820,y-9);
            else u.icon(Pointer,800,y-18,false,false,112);
            u.wrap(Small,879,y,764,g.text,found?aqua:ivory);
        }
        if(!count) u.text(Body,785,514,"Converse com os habitantes para registrar um pedido.",muted);
        if(bits&p.completed){
            u.rect(788,687,840,1,0x766447);
            icon(ink,p.icon,833,750);
            u.text(Body,896,761,p.reward,bright);
            if(record==3)u.text(Small,788,826,"No alto do Abismo, a saída à direita leva direto à Vigília.",muted);
        }
        u.center(Small,898,gamepad?"Cima e baixo   ·   Folhear        Círculo   ·   Voltar":"Setas   ·   Folhear        Esc   ·   Voltar",muted);
    }
    void overlay(Ink ui,const Journey &j,const Motion &m,const Combat &c,bool reduced=false)const{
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
            y-=54;
            if(!reduced)y+=int(UiAnim::sample(7,0,b.age/13.0));
            u.panel(safeX,y,width-2*safeX,1008-y);
            u.rect(136,y+27,220,220,iron);
            auto portrait=(unsigned*)banks[active].data+6*p.size*p.size+218*218*n.portrait;
            blit(ui,portrait,137,y+28,218,218);
            u.rect(379,y+28,1,219,seam);
            u.text(Menu,415,y+65,p.name,bright);
            char num[24];snprintf(num,sizeof num,"%d de %d",b.page+1,n.pages);
            u.text(Small,1748,y+61,num,muted,1);
            u.rule(415,y+84,1332);
            int spoken=u.wrap(Body,415,y+139,1305,n.line[b.page]);
            int base=y+139+std::max(2,spoken)*43;
            for(int i=0;i<rows;i++){
                if(i==b.cursor)u.selection(413,base-27,1330,40);
                u.text(Label,453,base,n.choices[i].text,i==b.cursor?bright:muted);
                base+=43;
            }
            const char *help=b.last()&&rows
                ? (gamepad?"Direcional · Escolher   Cruz · Responder   Círculo · Sair":"Setas · Escolher   Enter · Responder   Esc · Sair")
                : (gamepad?"Cruz · Continuar   Círculo · Sair   R2 · Diário":"Enter · Continuar   Esc · Sair   Tab · Diário");
            u.text(Small,1748,979,b.failure?"Falha ao salvar. Confirme para tentar novamente.":help,muted,1);
            return;
        }
        int k=j.encounter(c,m);
        if(k>=0){
            bool person=Tale::anchors[k].goal<0;
            u.hint(960,960,gamepad?"Cima":"E",person?"Conversar":"Examinar");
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
            if(pic)icon(ui,b.item,876-w/2,91);
            u.banner(102,label,a);
        }
    }
};
