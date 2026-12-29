#pragma once
#include "room.h"
#include "controls.h"
#include "sound.h"

struct Preferences {
    int gain[3] = {100, 100, 100};
    bool captions = true, reduceMotion = false;
    int effectMode = 0;
    void apply(Sound &sound) const { sound.volumes(gain[0], gain[1], gain[2]); }
    bool store(Journal &j, bool write) {
        if (!j.available)
            return false;
        Journal::Record r;
        r.format = 0x55493130;
        r.revision = 1;
        r.flags = gain[0] | (gain[1] << 8) | (gain[2] << 16) | (int(captions) << 24) | (int(reduceMotion) << 25) | (effectMode << 26);
        r.check = r.sum();
        if (!j.transfer(r, 2, write) || r.format != 0x55493130 || r.check != r.sum() || r.flags >> 26 > 2)
            return false;
        for (int i = 0; i < 3; i++)
            if (((r.flags >> (8 * i)) & 255) > 100)
                return false;
        for (int i = 0; i < 3; i++)
            gain[i] = (r.flags >> (8 * i)) & 255;
        captions = (r.flags >> 24) & 1;
        reduceMotion = (r.flags >> 25) & 1;
        effectMode = r.flags >> 26;
        return true;
    }
};

inline SDL_Rect menuViewport(int w, int h) {
    int viewW = w, viewH = h;
    if (int64_t(w) * 9 > int64_t(h) * 16) viewW = h * 16 / 9;
    else viewH = w * 9 / 16;
    return {(w - viewW) / 2, (h - viewH) / 2, viewW, viewH};
}
#ifndef PS4
inline SDL_Point menuPoint(int x, int y, int windowW, int windowH, int surfaceW, int surfaceH) {
    if (windowW <= 0 || windowH <= 0 || x < 0 || y < 0 || x >= windowW || y >= windowH)
        return {-1,-1};
    const auto view = menuViewport(surfaceW,surfaceH);
    int px = int(int64_t(x) * surfaceW / windowW) - view.x;
    int py = int(int64_t(y) * surfaceH / windowH) - view.y;
    if (px < 0 || py < 0 || px >= view.w || py >= view.h) return {-1,-1};
    return {int(int64_t(px) * width / view.w),int(int64_t(py) * height / view.h)};
}
#endif

struct Menus {
    enum Page { Home, Pause, SettingsPage, Guide, Credits, Confirm, Map, Diary, Relics, Load };
    enum Action { Stay, Resume, LoadSaved, New, Replay, Quit, Display };
    Page page, root;
    int row = 0, previous = 0;
    int zoom = 0, panX = 0, panY = 0;
#ifndef PS4
    bool mouseMode = false;
    int pressedRow = -1, volumeDrag = -1;
    bool mapDragging = false;
    SDL_Point mapStart{};
    int mapStartX = 0, mapStartY = 0;
#endif
    static constexpr int sliderX = 1082, sliderLength = 237;
    UiAnim::Track<2> panelMotion;
    UiAnim::Track<1> focusMotion;
    UiAnim::Track<3> mapMotion;
    void enterVisuals(bool reduced){
        panelMotion.set(reduced?UiAnim::Track<2>::Value{0,1}:UiAnim::Track<2>::Value{8,.80f});
        if(!reduced)panelMotion.to({0,1},page==Home?210:145);
        focusMotion.set({1});
        mapMotion.set(mapTarget());
    }
    UiAnim::Track<3>::Value mapTarget()const{
        return {zoom==2?1.82f:zoom==1?1.32f:1.f,float(panX*90),float(panY*69)};
    }
    void retargetVisuals(Page from,int oldRow,bool reduced){
        if(from!=page)enterVisuals(reduced);
        if(!reduced&&from==page&&oldRow!=row){
            focusMotion.set({.43f});
            focusMotion.to({1},115);
        }
    }
    bool advanceVisuals(double ms,bool reduced){
        if(reduced){
            bool active=panelMotion.active()||focusMotion.active()||mapMotion.active();
            panelMotion.set({0,1});focusMotion.set({1});mapMotion.set(mapTarget());
            return active;
        }
        bool changed=panelMotion.advance(ms);
        changed=focusMotion.advance(ms)||changed;
        if(page==Map)changed=mapMotion.advance(ms)||changed;
        else mapMotion.cancel();
        return changed;
    }
    void retargetAtlas(bool reduced){
        if(reduced)mapMotion.set(mapTarget());
        else mapMotion.to(mapTarget(),160,UiAnim::Ease::InOut);
    }
    bool resumeAllowed, pad = false, failed = false, direct = false, edited = false;
#ifdef PS4
    static constexpr int homeRows=5;
#else
    static constexpr int homeRows=6;
#endif
#ifdef _WIN32
    static constexpr int motionRow=5;
#else
    static constexpr int motionRow=4;
#endif
    static constexpr int effectsRow=motionRow+1, guideRow=effectsRow+1, pauseSettings=3;
    static const char *roomName(int site){
        static const char *names[]={"Nascente","Átrio do Sino","Ponte","Abismo","Arquivo",
                                    "Canal","Jardim","Coro","Vigília","Santuário"};
        return unsigned(site)<Ruins::Count?names[site]:"Ruínas do Silêncio";
    }
    Abilities::Mask relicMask = 0;
    void listRelics(const Journal &journal) {
        relicMask = Abilities::resolve(Progression::earned(journal.current.region(),journal.current.powers()));
    }
    const Abilities::Definition *relic(int index) const {
        for (const auto &item : Abilities::catalog)
            if ((relicMask & item.power) && index-- == 0) return &item;
        return nullptr;
    }
    int relicCount() const {
        int n=0;
        for (auto item : Abilities::catalog) n += !!(relicMask & item.power);
        return n;
    }
    Menus(bool title, bool saved, bool map = false)
        : page(title ? Home
               : map ? Map
                     : Pause),
          root(title ? Home : Pause), resumeAllowed(saved), direct(map) {
        row = title && !saved ? 1 : 0;
        enterVisuals(true);
    }
    int count() const {
        switch (page) {
        case Home:
            return homeRows;
        case Pause:
            return 7;
        case SettingsPage:
            return guideRow + 2;
        case Confirm:
            return 2;
        case Diary:
            return 4;
        case Relics:
            return std::max(1,relicCount());
        default:
            return 1;
        }
    }
    SDL_Rect rowBox(int k) const {
        int offset = int(panelMotion.value[0]);
        switch (page) {
        case Home: return {112,407+73*k+int(panelMotion.value[0]*(.48f+.11f*k)),624,52};
        case Pause: return {715,299+77*k+offset,485,64};
        case Relics: return relicMask ? SDL_Rect{159,270+56*k+offset,647,52} : SDL_Rect{};
        case SettingsPage: return {434,260+66*k+offset,1052,52};
        case Load: return {427,708+offset,1066,52};
        case Confirm: return {440,604+79*k+offset,1040,52};
        case Diary: {
            auto r=NpcArt::diaryRow(k);
            return {r.x,r.y,r.w,r.h};
        }
        default: return {};
        }
    }
    void setGain(Preferences &prefs, Sound &sound, int which, int value) {
        value = std::max(0,std::min(100,value));
        if (prefs.gain[which] == value) return;
        edited = true;
        failed = false;
        prefs.gain[which] = value;
        prefs.apply(sound);
    }
#ifndef PS4
    bool point(const MenuPointer &p, SDL_Point where, SDL_Point down, SDL_Point up,
               Tale::Command &cmd, int &dx, Preferences &prefs, const Journal &journal, Sound &sound) {
        auto rowAt = [&](SDL_Point point) {
            for (int i = 0; i < count(); ++i) {
                auto r = rowBox(i);
                if (SDL_PointInRect(&point,&r) &&
                    !(page == Home && (i == 0 || i == 2) && !resumeAllowed) &&
                    !(page == Load && !journal.current.valid()))
                    return i;
            }
            return -1;
        };
        const int hit = rowAt(where);
        auto contains = [&](SDL_Rect r) { return SDL_PointInRect(p.release ? &up : &where,&r); };
        const int shift = int(panelMotion.value[0]);
        bool back = (page == Map && contains({1510,928,280,54})) ||
                    (page == Diary && contains({1110,865,585,65})) ||
                    (page == Relics && contains({1500,902,280,60})) ||
                    (page == Load && contains({1250,795+shift,270,60})) ||
                    (page == Guide && contains({1300,908+shift,286,62})) ||
                    (page == Credits && contains({1140,812+shift,280,62}));
        if (p.press) {
            pressedRow = rowAt(down);
            if (page == SettingsPage && pressedRow >= 0 && pressedRow < 3 &&
                down.x >= sliderX - 10 && down.x <= sliderX + sliderLength + 10)
                volumeDrag = pressedRow;
            else if (page == Map) {
                const SDL_Rect chart{154,289,1171,593};
                mapDragging = SDL_PointInRect(&down,&chart);
                mapStart = down;
                mapStartX = panX;
                mapStartY = panY;
            }
        }
        if (volumeDrag >= 0) {
            row = volumeDrag;
            const int x = p.release ? up.x : where.x;
            if (x >= 0) setGain(prefs,sound,row,((x-sliderX)*100+sliderLength/2)/sliderLength);
        } else if (hit >= 0) row = hit;
        if (mapDragging && where.x >= 0) {
            const int x = std::max(-3,std::min(3,mapStartX + int(lroundf((where.x-mapStart.x)/90.f))));
            const int y = std::max(-3,std::min(3,mapStartY + int(lroundf((where.y-mapStart.y)/69.f))));
            if (x != panX || y != panY) {
                if (!zoom) zoom = 1;
                panX = x;
                panY = y;
                retargetAtlas(prefs.reduceMotion);
            }
        }
        if (page == Map && p.wheel && contains({154,289,1171,593})) {
            zoom = std::max(0,std::min(2,zoom + (p.wheel > 0 ? 1 : -1)));
            panX = panY = 0;
            retargetAtlas(prefs.reduceMotion);
        }
        if (page == SettingsPage && hit >= 0 && hit < 3 && p.wheel)
            setGain(prefs,sound,hit,prefs.gain[hit]+p.wheel*5);
        if ((where.x >= 0 && p.back) || (back && p.release)) cmd.back = true;
        if (p.release) {
            const int selected = rowAt(up);
            if (volumeDrag < 0 && selected >= 0 && selected == pressedRow) {
                row = selected;
                cmd.confirm = true;
            }
            pressedRow = volumeDrag = -1;
            mapDragging = false;
        }
        if (cmd.back) dx = 0;
        return hit >= 0 || back || cmd.back || p.wheel || p.release || volumeDrag >= 0 || mapDragging;
    }
#endif
    void open(Page next, int choice = 0) {
#ifndef PS4
        pressedRow = volumeDrag = -1;
        mapDragging = false;
#endif
        previous = row;
        page = next;
        row = choice;
        failed = false;
    }
    Action input(Tale::Command cmd, int dx, bool pause, bool map, Preferences &prefs, Journal &journal,
                 Sound &sound) {
        if (cmd.cancel)
            return Stay;
        if (page == Pause && (map || cmd.log)) {
            open(map ? Map : Diary);
            return Stay;
        }
        if (cmd.back || pause || (page == Map && map) || (page == Diary && cmd.log)) {
            if (page == Pause || direct)
                return Resume;
            if (page == Home)
                return Stay;
            if (page == Guide)
                open(SettingsPage, guideRow);
            else if (page == SettingsPage) {
                if (edited && !prefs.store(journal, true) && !failed) {
                    failed = true;
                    return Stay;
                }
                edited = false;
                open(root, root == Home ? 3 : pauseSettings);
            } else
                open(root, previous);
            return Stay;
        }
        int dy = int(cmd.down) - int(cmd.up);
        if(page==Map){
            auto previousTarget=mapTarget();
            if(dx||dy){
                if(!zoom)zoom=1;
                panX=std::max(-3,std::min(3,panX+dx));
                panY=std::max(-3,std::min(3,panY+dy));
            }
            if(cmd.confirm){
                zoom=(zoom+1)%3;
                panX=panY=0;
            }
            if(mapTarget()!=previousTarget)retargetAtlas(prefs.reduceMotion);
            return Stay;
        }
        if (dy) {
            do {
                row = (row + count() + dy) % count();
            } while (page == Home && (row==0 || row==2) && !resumeAllowed);
            return Stay;
        }
        if (page == SettingsPage && row < 3 && dx) {
            setGain(prefs,sound,row,prefs.gain[row]+dx*5);
            return Stay;
        }
        if (!cmd.confirm && !(page == SettingsPage && row >= 3 && row < guideRow && dx))
            return Stay;
        switch (page) {
        case Home:
            if (row == 0)
                return resumeAllowed ? Resume : Stay;
            if (row == 1) {
                if (!resumeAllowed)
                    return New;
                open(Confirm);
            } else if (row == 2){
                if(resumeAllowed)open(Load);
            }else if (row == 3)
                open(SettingsPage);
            else if (row == 4)
                open(Credits);
            else
                return Quit;
            break;
        case Load:
            if(resumeAllowed&&journal.current.valid())
                return LoadSaved;
            break;
        case Confirm:
            if (!row)
                open(Home, 1);
            else if (journal.restart())
                return New;
            else
                failed = true;
            break;
        case Pause:
            if (!row)
                return Resume;
            if (row == 1)
                open(Map);
            if (row == 2)
                open(Diary);
            if (row == 3)
                open(SettingsPage);
            if (row == 4)
                return Replay;
            if (row == 5) {
                root = Home;
                resumeAllowed = journal.current.valid();
                open(Home,resumeAllowed?0:1);
            }
            if (row == 6 && page == Pause) {
                listRelics(journal);
                open(Relics);
            }
            break;
        case Relics: {
            const auto *item = relic(row);
            const auto &record = journal.current;
            if (item && item->charm >= 0) {
                failed = !journal.commit(record.rest,record.region(),record.story(),record.powers(),
                                         record.inactive() ^ (1u << item->charm));
            }
            break;
        }
        case SettingsPage:
            if (row == 3) {
                prefs.captions = !prefs.captions;
                edited = true;
                failed = false;
            } else if (row == motionRow) {
                prefs.reduceMotion=!prefs.reduceMotion;
                edited=true;
                failed=false;
            } else if (row == effectsRow) {
                prefs.effectMode=(prefs.effectMode+3+(dx?dx:1))%3;
                edited=true;
                failed=false;
            } else if (row == guideRow)
                open(Guide);
            else if (row == guideRow + 1) {
                Tale::Command back{};
                back.back = true;
                return input(back, 0, false, false, prefs, journal, sound);
#ifdef _WIN32
            } else if (row == 4)
                return Display;
#else
            }
#endif
            break;
        case Guide:
            open(SettingsPage, guideRow);
            break;
        case Credits:
            open(Home, 4);
            break;
        default:
            break;
        }
        return Stay;
    }

    void atlas(Interface::Canvas u, const Journey &j, const Motion &m,const char *back) const {
        using namespace Interface;
        using namespace Ruins;
        u.panel(96,76,1728,928);
        u.text(Small,152,145,"ATLAS  /  REGIÃO I",bronze);
        u.text(Heading,152,218,"Ruínas do Silêncio");
        u.rule(151,244,1617);
        constexpr int left=154,top=289,right=1325,bottom=882;
        u.rect(left,top,right-left,bottom-top,0x111924);
        for(int x=left+24;x<right;x+=40)
            for(int y=top+24;y<bottom;y+=40)u.rect(x,y,2,2,0x26313a);
        int x0=1000001,x1=-1000001,y0=x0,y1=x1,discovered=0;
        for(int i=0;i<Count;i++)if(j.visits&(1<<i)){
            auto &l=level(i);
            x0=std::min(x0,l.mapX); x1=std::max(x1,l.mapX+l.w);
            y0=std::min(y0,l.mapY); y1=std::max(y1,l.mapY+l.h);
            discovered++;
        }
        if(discovered){
            float fit=std::min((right-left-128.f)/(x1-x0),(bottom-top-118.f)/(y1-y0));
            float scale=fit*mapMotion.value[0];
            int ox=(left+right-int((x1-x0)*scale))/2-int(mapMotion.value[1]);
            int oy=(top+bottom-int((y1-y0)*scale))/2-int(mapMotion.value[2]);
            auto pos=[&](int i){
                auto &l=level(i);
                return SDL_Rect{ox+int((l.mapX-x0)*scale),oy+int((l.mapY-y0)*scale),
                                std::max(2,int(l.w*scale)),std::max(2,int(l.h*scale))};
            };
            auto paint=[&](int x,int y,int w,int h,unsigned color){
                int a=std::max(left,x),b=std::max(top,y);
                u.rect(a,b,std::min(right,x+w)-a,std::min(bottom,y+h)-b,color);
            };
            for(int i=0;i<Count;i++)if(j.visits&(1<<i)){
                auto a=pos(i);auto &l=level(i);
                unsigned tone=i==m.site?aqua:bronze;
                paint(a.x,a.y,a.w,a.h,tone);
                paint(a.x+2,a.y+2,a.w-4,a.h-4,i==m.site?0x25474c:slate);
                bool hidden=false;
                for(int k=0;k<l.n;k++)if(l.points[k].hidden&&!(j.flags&Discovered))hidden=true;
                if(!hidden)
                    for(int k=0;k<l.count;k++){
                        auto &b=l.blocks[k];
                        if(b.x<0||b.y<0||b.x>=l.w||b.y>=l.h)continue;
                        paint(a.x+int(b.x*scale),a.y+int(b.y*scale),
                              std::max(1,int(std::min(b.w,l.w-b.x)*scale)),
                              std::max(1,int(std::min(b.h,l.h-b.y)*scale)),b.ledge?0x648984:night);
                    }
                if(a.w>=30 && a.h>=28 && a.x+24<right && a.x>=left && a.y>=top && a.y+29<bottom)
                    u.text(Small,a.x+7,a.y+26,std::string(1,char('A'+i)),tone);
                if(i==j.checkpoint){
                    auto rest=l.find(Seat);
                    if(rest){
                        int x=a.x+int(rest->x*scale),y=a.y+int(rest->y*scale);
                        if(x>=left+9&&x<right-9&&y>=top+9&&y<bottom-9)u.jewel(x,y,7,bronze);
                    }
                }
                if(i==m.site){
                    int x=a.x+int(limit(m.x,0,l.w)*scale),y=a.y+int(limit(m.y-110,0,l.h)*scale);
                    if(x>=left+10&&x<right-10&&y>=top+10&&y<bottom-10){u.jewel(x,y,9,night);u.jewel(x,y,6,aqua);}
                }
            }
            for(int i=0;i<Count;i++)if(j.visits&(1<<i)){
                auto &l=level(i);auto a=pos(i);
                for(int k=0;k<l.n;k++){
                    auto &p=l.points[k];
                    if(p.kind!=Exit || !Crossing::available(p,j.flags,i,m.powers) || !(j.visits&(1<<p.target)) ||
                       (p.hidden&&!(j.flags&Discovered)))continue;
                    auto to=level(p.target).find(Exit,p.id);
                    if(to&&to->hidden&&!(j.flags&Discovered))continue;
                    int x=a.x+int(p.x*scale),y=a.y+int(p.y*scale);
                    if(p.side==Left||p.side==Right)paint((p.side==Left?a.x:a.x+a.w)-9,y-3,18,6,bright);
                    if(p.side==Top||p.side==Bottom)paint(x-3,(p.side==Top?a.y:a.y+a.h)-9,6,18,bright);
                }
            }
        }else u.text(Body,207,568,"As primeiras salas surgirão durante a jornada.",muted);
        u.text(Small,1376,318,"SALAS DESCOBERTAS",bronze);
        int line=367;
        for(int i=0;i<Ruins::Count;i++)if(j.visits&(1<<i)){
            u.text(Small,1376,line,std::string(1,char('A'+i))+"   "+roomName(i),i==m.site?aqua:ivory);
            line+=42;
        }
        u.rule(1376,806,350);
        u.jewel(1383,836,6,aqua);u.text(Small,1402,844,"Localização atual",muted);
        u.jewel(1383,875,6,bronze);u.text(Small,1402,883,"Último descanso",muted);
        u.rect(1376,907,14,3,bright);u.text(Small,1402,915,"Passagem aberta",muted);
        const char *view=zoom==2?"Zoom 180%":zoom==1?"Zoom 130%":"Visão geral";
        u.text(Small,154,926,view,aqua);
        const char *mapHelp = pad ? "Direcional · Mover     Cruz · Zoom" : "Setas · Mover     Enter · Zoom";
#ifndef PS4
        if (mouseMode) mapHelp = "Roda · Zoom     Arrastar · Mover";
#endif
        u.text(Small,154,968,mapHelp,muted);
        u.text(Small,1760,968,back,muted,1);
    }
    void draw(unsigned *dst, const Journey &j, const Motion &m, const NpcArt &npc, const Preferences &prefs,
              bool full) const {
        using namespace Interface;
        Canvas u{dst};
        const char *back = pad ? "Círculo · Voltar" : "Esc · Voltar";
        const char *help = pad ? "Direcional · Selecionar     Cruz · Confirmar"
                               : "Setas · Selecionar     Enter · Confirmar";
#ifndef PS4
        if (mouseMode) {
            back = "Botão direito · Voltar";
            help = "Mouse · Selecionar e confirmar";
        }
#endif
        auto frame=[&](int x,int y,int w,int h,const char *section,const char *title){
            u.panel(x,y,w,h);
            u.text(Small,x+48,y+65,section,bronze);
            u.text(Heading,x+46,y+132,title);
            u.rule(x+48,y+160,w-96);
        };
        auto option=[&](const char *label,int k,bool enabled=true){
            auto r=rowBox(k);
            const int baseline=r.y+40-u.dy;
            bool selected=row==k&&enabled;
            if(selected)u.selection(r.x,baseline-40,r.w,52,int(focusMotion.get()*255));
            int alpha=page==Home?int(150+105*panelMotion.value[1]):255;
            u.text(Body,r.x+47,baseline,label,selected?bright:enabled?ivory:0x83939e,0,alpha);
        };
        if (page == Home) {
            // Limit the title veil to the text column. Let the original art
            // keep the character, windows and light shafts visible on the TV.
            u.rect(0,0,823,height,night,120);
            for(int i=0;i<16;i++)u.rect(823+i*12,0,12,height,night,112-i*7);
            const int shift=int(panelMotion.value[0]);
            const int captionAlpha=int(255*panelMotion.value[1]);
            u.text(Small,115,171+shift,"RUÍNAS DO SILÊNCIO",bronze,0,captionAlpha);
            u.icon(Crest,112,214+shift,false,false,captionAlpha);
            u.text(Title,200,297+shift,"Travessia",ivory,0,captionAlpha);
            u.rule(112,342+shift,624,captionAlpha);
            const char *items[]={"Continuar","Novo jogo","Carregar jogo","Configurações","Créditos","Sair"};
            for(int k=0;k<homeRows;k++)
                option(items[k],k,((k!=0&&k!=2)||resumeAllowed));
            u.rule(112,923,624);
            u.text(Small,112,974,help,ivory);
            return;
        }
        if(page==Pause)u.rect(0,0,width,height,0x07101d,198);
        else u.rect(0,0,width,height,night,156);
        if(page==Map){
            atlas(u,j,m,back);
            return;
        }
        if(page==Diary){
            npc.diary(dst,j.journal.current.story(),row);
            return;
        }
        u.dy=int(panelMotion.value[0]);
        if(page==Pause){
            constexpr int x=582,y=142,w=756,h=800;
            constexpr unsigned oldIvory=0xefdfc0,oldBright=0xf9e3ad,oldMuted=0xbac4cf;
            u.rect(x,y,w,h,0x121b27,247);
            for(int edge:{0,1}){
                u.rect(x+5,y+5+edge*(h-11),w-10,1,0x766447);
                u.rect(x+5+edge*(w-11),y+5,1,h-10,0x766447);
                for(int bottom:{0,1})
                    u.icon(Corner,x+6+edge*(w-66),y+6+bottom*(h-66),edge,bottom);
            }
            u.center(Heading,251,"Pausa",oldIvory);
            u.icon(Divider,717,254);
            const char *items[]={"Continuar","Mapa","Diário","Opções","Rever abertura","Voltar ao título","Relíquias"};
            for(int k=0;k<count();k++){
                auto r=rowBox(k);
                int baseline=r.y+49-u.dy;
                if(row==k)u.icon(Focus,r.x,r.y-u.dy,false,false,151+int(105*focusMotion.get()));
                u.center(Body,baseline,items[k],row==k?oldBright:oldMuted);
            }
            u.center(Small,876,help,oldMuted);
        }else if(page==Relics){
            frame(110,90,1700,902,"JORNADA  /  RELÍQUIAS","Técnicas e amuletos");
            const auto active = Abilities::resolve(j.known(),j.journal.current.inactive());
            const int found = relicCount();
            if (found == 0)
                u.text(Body,159,335,"As descobertas nas Ruínas aparecem aqui.",muted);
            else {
                for (int i=0; i<found; ++i) {
                    const auto &item = *relic(i);
                    option(item.name,i);
                    u.jewel(770,296+i*56,5,active & item.power ? aqua : muted);
                }
                u.rect(846,280,1,580,seam);
                const auto &item = *relic(row);
                const char *kinds[] = {"MOVIMENTO","TÉCNICA DE LÂMINA","LUME","AMULETO","VITALIDADE"};
                u.text(Small,898,331,kinds[item.kind],bronze);
                u.text(Heading,892,445,item.name);
                u.rule(898,480,820);
                Scenery::abilityGlyph({dst,0,0,1},933,559+u.dy,item.power,242);
                u.wrap(Body,990,571,726,item.description,ivory);
                if (item.charm >= 0) {
                    u.text(Small,898,694,active & item.power ? "Equipado" : "Guardado",aqua);
                    u.text(Small,898,738,failed ? "Falha ao salvar" : help,muted);
                }
                u.text(Small,159,939,std::to_string(found)+(found==1?" descoberta":" descobertas"),muted);
            }
            u.text(Small,1761,939,back,muted,1);
        }else if(page==SettingsPage){
            frame(384,80,1152,918,"JORNADA  /  AJUSTES","Configurações");
            const char *items[]={"Volume geral","Música","Efeitos sonoros","Legendas",
#ifdef _WIN32
                 "Tela cheia",
#endif
                 "Movimento reduzido","Partículas","Controles","Voltar"};
            for(int k=0;k<count();k++){
                int y=300+k*66;
                option(items[k],k);
                unsigned color=k==row?bright:muted;
                if(k<3){
                    int start=sliderX, length=sliderLength;
                    int value=start+prefs.gain[k]*length/100;
                    u.rect(start,y-12,length,5,iron);
                    u.rect(start,y-12,value-start,5,aqua);
                    u.jewel(value,y-10,8,bronze);
                    u.text(Small,1445,y,std::to_string(prefs.gain[k])+"%",color,1);
                }else if(k==effectsRow){
                    const char *modes[]={"Padrão da plataforma","Reduzidas","Clássicas"};
                    u.text(Small,1445,y,modes[prefs.effectMode],color,1);
                }else if(k<=motionRow){
                    bool active=k==3?prefs.captions:k==motionRow?prefs.reduceMotion:full;
                    u.text(Small,1445,y,active?"Ativo":"Inativo",active?aqua:color,1);
                }
            }
            u.rule(434,885,1052);
            u.text(Small,434,937,failed?"Falha ao salvar ajustes. Volte para sair sem gravar.":
                            (row<3||row==effectsRow)?"Esquerda e direita · Ajustar":help,muted);
            if(!failed)u.text(Small,1485,937,back,muted,1);
        }else if(page==Load){
            frame(375,188,1170,704,"SALVAMENTOS","Carregar jogo");
            auto &record=j.journal.current;
            u.text(Small,427,435,"REGISTRO ATUAL",bronze);
            u.text(Heading,424,518,roomName(record.rest),ivory);
            int explored=0;
            for(unsigned i=record.rooms();i;i>>=1)explored+=i&1;
            u.text(Body,427,602,std::to_string(explored)+(explored==1?" sala registrada":" salas registradas"),muted);
            option("Carregar este registro",0,record.valid());
            u.text(Small,427,836,help,muted);
            u.text(Small,1492,836,back,muted,1);
        }else if(page==Confirm){
            frame(390,229,1140,622,"SALVAMENTOS","Iniciar nova jornada");
            u.wrap(Body,440,481,1035,"O progresso atual será substituído. O jogo guarda uma cópia do último salvamento válido.");
            option("Cancelar",0);
            option("Iniciar novo jogo",1);
            if(failed)u.text(Small,440,798,"Falha ao salvar. A jornada foi mantida.",bright);
        }else if(page==Guide){
            frame(287,76,1346,928,"AJUSTES  /  ENTRADA","Controles");
            const char *actions[]={"Mover","Saltar","Dash","Atacar","Curar","Interagir","Diário","Pausa","Confirmar","Voltar"};
            const char *kb[]={"A / D","Espaço","K","J","Q","E","Tab","P / Esc","Enter","Esc"};
            const char *ds[]={"Direcional / analógico","Cruz","R1","Quadrado","L2","Cima","R2","Touchpad","Cruz","Círculo"};
            u.text(Small,340,283,"AÇÃO",bronze);
#ifndef PS4
            u.text(Small,875,283,"TECLADO",bronze);
#endif
            u.text(Small,1566,283,"DUALSHOCK 4",bronze,1);
            for(int k=0;k<10;k++){
                int y=330+k*57;
                if(k%2==0)u.rect(335,y-30,1250,43,slate);
                u.text(Label,353,y,actions[k]);
#ifndef PS4
                u.text(Small,875,y,kb[k],muted);
#endif
                u.text(Small,1566,y,ds[k],ivory,1);
            }
            u.text(Small,1566,944,back,muted,1);
        }else if(page==Credits){
            frame(474,166,972,748,"TRAVESSIA","Créditos");
            u.icon(Emblem,526,376);
            u.text(Menu,640,433,"Travessia");
            u.text(Body,526,562,"Cormorant Garamond e Lora");
            u.text(Small,526,610,"SIL Open Font License 1.1",muted);
            u.text(Small,526,713,"SDL2   ·   FFmpeg   ·   stb_image   ·   LDtk",muted);
            u.text(Small,1393,846,back,muted,1);
        }
    }
};
