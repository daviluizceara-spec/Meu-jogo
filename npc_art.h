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
    } banks[8];
    int active=-1;
    const unsigned char *portrait=nullptr;
    bool gamepad=false;
    static int side(int i){return i<4?Tale::people[i].size:Economy::vendors[i-4].side;}
    static constexpr int coinSize=36, itemSize=64, propW=300, propH=210;
    static constexpr int coinOffset=16*itemSize*itemSize, propOffset=coinOffset+16*coinSize*coinSize;
    bool load(){
#ifdef PS4
        Data f("/app0/assets/lua-npc.bin");
#else
        Data f("assets/lua-npc.bin");
#endif
        char tag[4];
        if(!f.read(tag,4) || memcmp(tag,"NPC3",4)) return false;
        for(auto &b:banks) if(!b.read(f)) return false;
        for(int i=0;i<6;i++){
            int w=side(i);
            if(banks[i].size!=4*(w*w*6+218*218*3)) return false;
        }
        for(int i=6;i<8;++i){
            auto &shared=banks[i];
            if(!shared.expand())return false;
            free(shared.source);shared.source=nullptr;
        }
        return banks[6].size==88*88*4*8 && banks[7].size==4*(propOffset+2*propW*propH);
    }
    unsigned char *decodePortrait(int id) const {
        const auto &b=banks[id];
        auto *rgba=static_cast<unsigned char*>(malloc(b.size));
        if (rgba && stbi_zlib_decode_buffer(reinterpret_cast<char*>(rgba),b.size,b.source,b.packed)==b.size)
            return rgba;
        free(rgba);
        return nullptr;
    }
    static void blit(Ink ui,const unsigned *src,int x,int y,int w,int h,unsigned color=0xffffff,unsigned opacity=256,float sway=0,int feet=0){
        for(int j=y<0?-y:0;j<h && y+j<height;j++){
            const float t=feet ? limit((feet-j)/float(feet),0.f,1.f):0.f;
            // Leave the base and mask stable. The middle rows flex a few pixels at most.
            const float shift=sway*16*t*t*(1-t)*(1-t);
            const int offset=int(floorf(shift));
            const unsigned fraction=unsigned((shift-offset)*256);
            const int px=x+offset;
            for(int i=px<0?-px:0;i<w+int(fraction!=0) && px+i<width;i++){
                const auto *row=src+j*w;
                unsigned p=i<w?row[i]:0;
                if(fraction)p=blend2(p,i>0?row[i-1]:0,fraction);
                if(!p)continue;
                unsigned &d=ui.buf[(y+j)*width+px+i];
                p=color==0xffffff?p:Grading::modulate(p,color);
                d=Nascente::over(d,opacity==256?p:blend2(0,p,opacity));
            }
        }
    }
    void icon(Ink ui,int id,int x,int y,unsigned opacity=256) const {
        blit(ui,(unsigned*)banks[6].data+id*88*88,x-44,y-44,88,88,0xffffff,opacity);
    }
    void world(Ink ink,const Motion &m,const Journey *j,unsigned color=0xffffff) {
        if(m.site<0 || m.sanctum) return;
        Tale::Book idle;
        const auto &b=j?j->book:idle;
        const auto *extras=reinterpret_cast<const unsigned*>(banks[7].data);
        if(active>=0 && portrait){
            const bool seller=active>=4;
            const auto *v=seller?&Economy::vendors[active-4]:nullptr;
            const int ax=seller?v->x:Tale::anchors[active].x;
            const int ay=seller?v->y:Tale::anchors[active].y;
            const int x=ink.project(ax-ink.cx),y=ink.project(ay-ink.cy);
            if(seller){
                const int propX=ink.project(v->propX-ink.cx);
                if(propX+propW/2>0 && propX-propW/2<width)
                    blit(ink,extras+propOffset+(active-4)*propW*propH,propX-propW/2,y-206,propW,propH,color);
            }
            const int w=side(active),base=(w*430+224)/448;
            if(x+w/2>0 && x-w/2<width && y+16>0 && y-w<height){
                const bool talking=b.npc==active || (j && j->shop.seller==active);
                const int pose=talking ? (j && j->shop.confirm?4:2) :
                               b.gesture ? (b.clock<65?4:5) : 0;
                const float clock=talking?b.age/120.f:m.time;
                const float sway=(talking?2.6f:1.9f)*sinf(2*pi*(clock/(3.1f+.18f*active)+active*.17f));
                Nascente::lightPool(ink,x,y,w/3,11,0xff050811,185);
                const auto *src=reinterpret_cast<const unsigned*>(portrait)+pose*w*w;
                blit(ink,src,x-w/2,y-base,w,w,color,256,sway,base);
            }
        }
        if(!j) return;
        for(const auto &coin:j->coins){
            if(!coin.value)continue;
            const int x=ink.project(coin.x-ink.cx)-coinSize/2;
            const int y=ink.project(coin.y-ink.cy)-coinSize/2+int(3*sinf(coin.age*.11f));
            if(x+coinSize<=0||x>=width||y+coinSize<=0||y>=height)continue;
            const int f=(coin.age/5)%16;
            blit(ink,extras+coinOffset+f*coinSize*coinSize,x,y,coinSize,coinSize,color);
        }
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
    void shopOverlay(Ink ui,const Journey &j,bool reduced) const{
        using namespace Interface;
        Canvas u{ui.buf};
        const auto &shop=j.shop;
        const int seller=shop.seller;
        const char *name=seller>=4?Economy::vendors[seller-4].name:Tale::people[seller].name;
        const int y=492+(reduced?0:int(UiAnim::sample(7,0,j.book.age/13.0)));
        const int x=473,w=1000,h=484;
        const auto *extra=reinterpret_cast<const unsigned*>(banks[7].data);
        u.rect(x,y,w,h,night,242);
        u.corners(x-12,y-12,w+24,h+24);
        u.stamp(Filigree,960,y-29);
        if(active==seller && portrait){
            const int side=NpcArt::side(active);
            const auto *face=reinterpret_cast<const unsigned*>(portrait)+side*side*6+218*218;
            blit(ui,face,x-224,y+98,218,218);
        }
        u.center(Menu,y+56,name,ivory);
        const int count=Economy::offers(seller);
        if(seller>=4)u.wrap(Small,x+92,y+94,w-184,Economy::vendors[seller-4].hello,muted);
        const auto balance=std::to_string(j.journal.marks)+" Marcas";
        const int balanceX=x+w-60;
        blit(ui,extra,balanceX-u.measure(Label,balance)-itemSize-9,y+8,itemSize,itemSize);
        u.text(Label,balanceX,y+49,balance,bright,1);
        for(int k=0;k<count;++k){
            const int idx=Economy::offer(seller,k);
            const auto &item=Economy::items[idx];
            const int row=y+184+k*54;
            const bool focus=k==shop.row;
            if(focus)u.stamp(Pointer,x+49,row-7);
            blit(ui,extra+idx*itemSize*itemSize,x+70,row-42,itemSize,itemSize);
            u.text(Label,x+148,row,item.name,focus?bright:ivory);
            const bool owned=Economy::owned(j.journal,idx);
            const bool locked=(j.shopAccess()&item.required)!=item.required;
            const char *gate=(item.required&4)?"Requer corda":(item.required&2)?"Requer depósito e presilha":"Requer presilha";
            auto label=owned?Economy::equipped(j.journal,idx)?"Equipada":"Adquirido":
                        locked?gate:nullptr;
            u.text(Label,x+w-62,row,label?std::string(label):std::to_string(item.price),muted,1);
        }
        const int item=Economy::offer(seller,shop.row);
        u.wrap(Body,x+75,y+335,w-150,Economy::items[item].description,ivory);
        const char *help=gamepad?"Direcional · Escolher    Cruz · Confirmar    Círculo · Voltar":
                                  "Setas · Escolher    Enter · Confirmar    Esc · Voltar";
        const char *equip=Economy::equipped(j.journal,item)?"Guardar relíquia":"Equipar relíquia";
        if(shop.confirm)
            u.center(Label,y+415,"Confirmar compra por "+std::to_string(Economy::items[item].price)+" Marcas?",bright);
        else if(shop.status)
            u.center(Label,y+415,shop.status,bright);
        else if(Economy::owned(j.journal,item)&&Economy::items[item].relic)
            u.center(Small,y+415,std::string(equip)+" · "+std::to_string(Economy::slots(j.journal))+"/2 encaixes",bright);
        u.center(Small,y+455,help,muted);
    }
    void overlay(Ink ui,const Journey &j,const Motion &m,const Combat &c,bool reduced=false)const{
        using namespace Interface;
        Canvas u{ui.buf};
        auto &b=j.book;
        if(m.site<0||m.sanctum||j.fade||c.lab.open)return;
        if(b.market){shopOverlay(ui,j,reduced);return;}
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
            if(n && !rows && Economy::offers(b.npc))
                u.text(Small,x+60,y+height-30,gamepad?"Cima · Ofertas":"Seta cima · Ofertas",bright);
            u.text(Small,x+w-59,y+height-30,
                   b.failure?"Falha ao salvar. Confirme para tentar novamente.":help,muted,1,a);
            return;
        }
        int k=j.encounter(c,m);
        const auto target=k<0?j.specialNear(c,m):Special::None;
        if(k>=0){
            bool person=Tale::anchors[k].goal<0;
            u.hint(960,960,gamepad?"Cima":"E",person?"Conversar":"Examinar");
        }else if(j.vendorNear(c,m)>=0){
            u.hint(960,960,gamepad?"Cima":"E","Conversar");
        }else if(target!=Special::None){
            const char *label=target==Special::Pilgrim?"Conversar":target==Special::Winch?"Operar guincho":
                              target==Special::Diary||target==Special::Inscription?"Ler":"Examinar";
            u.hint(960,960,gamepad?"Cima":"E",label);
        }
        if(j.uses(Economy::Lens) && k<0 && target==Special::None && !j.toast){
            const auto &l=Ruins::level(m.site);
            for(int i=0;i<l.n;++i){
                const auto &p=l.points[i];
                if((p.kind==Ruins::Secret || (p.kind==Ruins::Exit && !p.visible(j.flags,&j.journal.events))) &&
                   hypotf(m.x-p.x,m.y-p.y)<370){
                    u.center(Small,909,"A lente percebe uma cavidade próxima",muted);
                    break;
                }
            }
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
