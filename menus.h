#pragma once
#include "room.h"
#include "controls.h"
#include "sound.h"
#include "ui_polish.h"

struct Preferences {
    int gain[3] = {100, 100, 100};
    bool captions = true, reduceMotion = false;
    int effectMode = 0;
    void apply(Sound &sound) const { sound.volumes(gain[0], gain[1], gain[2]); }
    bool store(Journal &j, bool write) {
        if (!j.available)
            return false;
        PreferenceRecord r;
        r.format = 0x55493130;
        r.revision = 1;
        r.flags = gain[0] | (gain[1] << 8) | (gain[2] << 16) | (int(captions) << 24) | (int(reduceMotion) << 25) | (effectMode << 26);
        r.check = r.sum();
        if (!j.preferences(r, write) || r.format != 0x55493130 || r.check != r.sum() || r.flags >> 26 > 2)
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
    enum Page { Home, Pause, SettingsPage, Guide, Credits, Confirm, Map, Diary, Relics, Skills, Load };
    enum Action { Stay, Resume, LoadSaved, New, Replay, Quit, Display, MovementTrial };
    bool deferRestart=false;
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
    static constexpr int sliderX = 1040, sliderLength = 280;
    UiAnim::Track<2> panelMotion;
    UiAnim::Track<1> focusMotion;
    UiAnim::Track<1> focusOffset;
    double titleClock=0;
    UiAnim::Track<3> mapMotion;
    void enterVisuals(bool reduced){
        panelMotion.set(reduced?UiAnim::Track<2>::Value{0,1}:UiAnim::Track<2>::Value{8,.64f});
        if(!reduced)panelMotion.to({0,1},180);
        focusMotion.set({1});
        focusOffset.set({0});
        mapMotion.set(mapTarget());
    }
    UiAnim::Track<3>::Value mapTarget()const{
        return {zoom==2?1.82f:zoom==1?1.32f:1.f,float(panX*90),float(panY*69)};
    }
    void retargetVisuals(Page from,int oldRow,bool reduced){
        if(from!=page)enterVisuals(reduced);
        if(!reduced&&from==page&&oldRow!=row){
            focusMotion.set({.43f});
            focusMotion.to({1},150);
            if(page==Home || page==Pause){
                const int distance=rowBox(oldRow).y-rowBox(row).y;
                focusOffset.set({limit(distance+focusOffset.get(),-102,102)});
                focusOffset.to({0},150);
            }
        }
    }
    bool advanceVisuals(double ms,bool reduced){
        if(reduced){
            bool active=panelMotion.active()||focusMotion.active()||mapMotion.active();
            panelMotion.set({0,1});focusMotion.set({1});focusOffset.set({0});mapMotion.set(mapTarget());
            return active;
        }
        if(page==Home)titleClock+=ms/1000.;
        bool changed=panelMotion.advance(ms);
        changed=focusOffset.advance(ms)||changed;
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
    static constexpr int homeRows=6;
#else
    static constexpr int homeRows=7;
#endif
#ifdef _WIN32
    static constexpr int motionRow=5;
#else
    static constexpr int motionRow=4;
#endif
    static constexpr int effectsRow=motionRow+1, guideRow=effectsRow+1, pauseSettings=5;
    static const char *roomName(int site){
        if (!Ruins::world().contains(site)) return "Ruínas do Silêncio";
        return site < Ruins::Count ? Ruins::campaignRooms[site].caption : Ruins::level(site).name;
    }
    Abilities::Mask relicMask=0;
    unsigned landmarkRelics=0;
    int category=0, entry=-1;
    static bool diaryMatch(const Tale::Person &p,unsigned bits,int filter) {
        if(filter==2){
            if(bits&p.accepted)return true;
            for(int i=0;i<p.count;++i)
                if(bits&p.goals[i].bit)return true;
            return false;
        }
        return (bits&p.accepted) && bool(bits&p.completed)==(filter==1);
    }
    void listRelics(const Journal &journal) {
        relicMask=Progression::earned(journal.current.region(),journal.current.powers());
        landmarkRelics=journal.events.count(Guardian::core)?8:0;
        for(int i=0;i<3;++i) if(journal.events.count(Special::items[i].id)) landmarkRelics|=1u<<i;
    }
    static bool belongs(const Abilities::Definition &item,int cat) {
        return item.kind==(cat==0?Abilities::Charm:cat==1?Abilities::Lume:Abilities::Health);
    }
    static const Abilities::Definition &springCore() {
        static constexpr Abilities::Definition item{Abilities::Power(0),0,Abilities::Charm,-1,"Núcleo da Nascente",
                                                   "O cristal que o Guardião Esquecido protegia."};
        return item;
    }
    static int itemArt(const Abilities::Definition &item) {
        using namespace Interface;
        if(&item==&springCore())return Crystal;
        switch(item.power){
        case Abilities::Dash: case Abilities::DoubleDash: return DashArt;
        case Abilities::Wall: return Passage;
        case Abilities::Vertical: case Abilities::Pogo: return Sword;
        case Abilities::Wind: return Leaf;
        case Abilities::Glass: return Crystal;
        case Abilities::Echo: case Abilities::Rope: return Ring;
        case Abilities::Well: return Drop;
        default: return Feather;
        }
    }
    static int landmarkIndex(const Abilities::Definition &entry) {
        for(int i=0;i<3;++i) if(&entry==&Special::items[i].entry) return i;
        return -1;
    }
    const Abilities::Definition *relic(int index) const {
        for (const auto &item:Abilities::catalog)
            if(belongs(item,category) && (relicMask&item.power) && index--==0)return &item;
        if(category==0) for(int i=0;i<3;++i)
            if((landmarkRelics&(1u<<i)) && index--==0) return &Special::items[i].entry;
        if(category==0&&(landmarkRelics&8u)&&index==0)return &springCore();
        return nullptr;
    }
    int relicCount() const {
        int n=0;
        for(const auto &item:Abilities::catalog)
            if(belongs(item,category)&&(relicMask&item.power))++n;
        if(category==0) for(int i=0;i<4;++i) n+=bool(landmarkRelics&(1u<<i));
        return n;
    }
    static constexpr int skillCount=6;
    int settingsCount() const {return guideRow+2+(root==Pause);}
    static SDL_Rect skillBox(int k) {
        const SDL_Point positions[]={{642,523},{877,376},{386,388},{879,682},{389,725},{875,727}};
        return {positions[k].x-72,positions[k].y-72,144,144};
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
            return settingsCount();
        case Confirm:
            return 2;
        case Diary:
            return 3;
        case Skills:
            return skillCount;
        case Relics:
            return std::max(1,relicCount());
        default:
            return 1;
        }
    }
    SDL_Rect rowBox(int k) const {
        int offset = int(panelMotion.value[0]);
        switch (page) {
        case Home: return {294,UiV3::titleRows[1]+UiV3::titleRows[2]*k+offset,612,58};
        case Pause: return {670,UiV3::pauseRows[1]+UiV3::pauseRows[2]*k+offset,580,61};
        case Relics: return relic(k)?SDL_Rect{UiV3::items[0]+k*125,UiV3::items[1]+offset,103,103}:SDL_Rect{};
        case Skills: return skillBox(k);
        case SettingsPage: return {427,270+64*k+offset,1096,55};
        case Load: return {270,302+offset,1380,124};
        case Confirm: return {490,571+77*k+offset,940,60};
        case Diary: return entry>=0?SDL_Rect{}:SDL_Rect{271,302+99*k,457,72};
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
        const auto &mapView=UiV3::atlas;
        SDL_Rect chart{mapView[0],mapView[1],mapView[2],mapView[3]};
        bool back=page!=Home && page!=Pause && contains({650,970,620,65});
        if(page==Relics&&p.release)
            for(int i=0;i<3;i++)
                if(contains({207,310+i*102,336,70})){
                    category=i;
                    row=0;
                    return true;
                }
        if (p.press) {
            pressedRow = rowAt(down);
            if (page == SettingsPage && pressedRow >= 0 && pressedRow < 3 &&
                down.x >= sliderX - 10 && down.x <= sliderX + sliderLength + 10)
                volumeDrag = pressedRow;
            else if (page == Map) {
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
        if (page == Map && p.wheel && contains(chart)) {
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
        entry=-1;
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
        if(page==Diary && entry>=0) {
            if(cmd.back || cmd.log){entry=-1;return Stay;}
            int direction=int(cmd.down)-int(cmd.up);
            if(direction)
                for(int i=1;i<=4;++i){
                    int next=(entry+4+i*direction)%4;
                    if(diaryMatch(Tale::people[next],journal.current.story(),row)){entry=next;break;}
                }
            if(!pause)return Stay;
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
            } else if(root==Pause) {
                const int choice=page==Map?1:page==Relics?2:page==Skills?3:page==Diary?4:0;
                open(Pause,choice);
            } else
                open(Home,page==Load?2:page==Credits?4:1);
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
        if(page==Relics && dx) {
            category=(category+3+dx)%3;
            row=0;
            return Stay;
        }
        if(page==Skills && dx && !dy)dy=dx;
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
            else if (row == 5)
                return MovementTrial;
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
            else if (deferRestart || journal.restart())
                return New;
            else
                failed = true;
            break;
        case Pause:
            if (!row)return Resume;
            if (row==1)open(Map);
            else if (row==2){listRelics(journal);category=0;open(Relics);}
            else if (row==3)open(Skills);
            else if (row==4)open(Diary);
            else if (row==5)open(SettingsPage);
            else {
                root=Home;
                resumeAllowed=journal.current.valid();
                open(Home,resumeAllowed?0:1);
            }
            break;
        case Diary:
            for(int k=0;k<4;++k)
                if(diaryMatch(Tale::people[k],journal.current.story(),row)){entry=k;break;}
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
            else if (row==guideRow+1 && root==Pause){
                if(edited && !prefs.store(journal,true)){failed=true;break;}
                edited=false;
                return Replay;
            }
            else if (row==settingsCount()-1) {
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
        u.pageHeading("Mapa");
        u.corners(165,220,1590,700,200);
        u.text(Body,810,284,"Ruínas do Silêncio",ivory,2);
        constexpr int left=UiV3::atlas[0],top=UiV3::atlas[1],
                      right=left+UiV3::atlas[2],bottom=top+UiV3::atlas[3];
        int x0=1000001,x1=-1000001,y0=x0,y1=x1,discovered=0;
        for(int i : j.visits){
            auto &l=level(i);
            x0=std::min(x0,l.mapX); x1=std::max(x1,l.mapX+l.w);
            y0=std::min(y0,l.mapY); y1=std::max(y1,l.mapY+l.h);
            discovered++;
        }
        if(discovered){
            float fit=std::min(.128f,std::min((right-left-128.f)/(x1-x0),(bottom-top-118.f)/(y1-y0)));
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
            for(int i : j.visits){
                auto a=pos(i);auto &l=level(i);
                unsigned tone=i==m.site?0xb8d7f0:0x7ba1bf;
                paint(a.x+4,a.y+4,a.w-8,a.h-8,tone);
                paint(a.x+6,a.y+6,a.w-12,a.h-12,i==m.site?0x41637d:0x223849);
                // Preserve discovery rules even when showing the silhouette of the traversable space.
                bool conceals=false;
                for(int k=0;k<l.n;++k)
                    conceals|=!l.points[k].visible(j.flags,&j.journal.events);
                if(!conceals)
                    for(int k=0;k<l.count;++k){
                        const auto &b=l.blocks[k];
                        if(b.x<0||b.y<0||b.x>=l.w||b.y>=l.h||b.w<112)continue;
                        int bx=std::max(a.x+6,a.x+int(b.x*scale));
                        int by=std::max(a.y+6,a.y+int(b.y*scale));
                        int lastX=std::min(a.x+a.w-6,a.x+int((b.x+b.w)*scale));
                        int lastY=std::min(a.y+a.h-6,a.y+int((b.y+b.h)*scale));
                        paint(bx,by,lastX-bx,lastY-by,b.ledge?0x536f87:0x172634);
                    }
                for(int k=0;k<l.n;++k){
                    auto &p=l.points[k];
                    if((p.kind!=RopeAnchor || !m.knows(Abilities::Rope))&&
                       (p.kind!=RopeBridge||!j.journal.events.count(Rope::bridge)))continue;
                    int x=a.x+int(p.x*scale),y=a.y+int(p.y*scale);
                    if(x>=left+12&&x<right-12&&y>=top+12&&y<bottom-12)u.stamp(Ring,x,y,185);
                }
                if(Economy::owned(j.journal,Economy::Map)){
                    for(int k=0;k<l.n;++k){
                        const auto &p=l.points[k];
                        if(p.kind!=Seat && p.kind!=Dock && p.kind!=Landmark)continue;
                        const int x=a.x+int(p.x*scale),y=a.y+int(p.y*scale);
                        if(x>=left+16&&x<right-16&&y>=top+16&&y<bottom-16)
                            u.stamp(p.kind==Seat?Bench:p.kind==Dock?Interface::Passage:Ring,x,y,200);
                    }
                }
                if(i==j.checkpoint){
                    auto rest=l.find(Seat);
                    if(rest){
                        int x=a.x+int(rest->x*scale),y=a.y+int(rest->y*scale);
                        if(x>=left+16&&x<right-16&&y>=top+16&&y<bottom-16)u.stamp(Bench,x,y,235);
                    }
                }
                if(i==m.site){
                    int x=a.x+int(limit(m.x,0,l.w)*scale),y=a.y+int(limit(m.y-110,0,l.h)*scale);
                    if(x>=left+16&&x<right-16&&y>=top+16&&y<bottom-16)u.stamp(Chart,x,y);
                }
            }
            for(int i : j.visits){
                auto &l=level(i);auto a=pos(i);
                for(int k=0;k<l.n;k++){
                    auto &p=l.points[k];
                    if(p.kind!=Exit || !Crossing::available(p,j.flags,m.powers,&j.journal.events) || !j.visited(p.target) ||
                       !p.visible(j.flags,&j.journal.events))continue;
                    if(p.partner>=0 && !level(p.target).points[p.partner].visible(j.flags,&j.journal.events))continue;
                    int x=a.x+int(p.x*scale),y=a.y+int(p.y*scale);
                    if(p.side==Left||p.side==Right)paint((p.side==Left?a.x:a.x+a.w)-9,y-3,18,6,bright);
                    if(p.side==Top||p.side==Bottom)paint(x-3,(p.side==Top?a.y:a.y+a.h)-9,6,18,bright);
                }
            }
        }else u.text(Body,207,568,"As primeiras salas surgirão durante a jornada.",muted);
        const int x=UiV3::legend[0],y=UiV3::legend[1];
        const char *labels[]={"Você","Descanso","Passagem aberta"};
        const int icons[]={Chart,Bench,Interface::Passage};
        for(int k=0;k<3;k++){
            u.stamp(icons[k],x,y+k*99);
            u.text(Body,x+39,y+10+k*99,labels[k],ivory);
        }
        if(discovered && j.visited(m.site))
            u.text(Small,810,905,roomName(m.site),muted,2);
        const char *mapHelp=pad?"Direcional · Mover    Cruz · Zoom":"Setas · Mover    Enter · Zoom";
#ifndef PS4
        if(mouseMode)mapHelp="Roda · Zoom    Arrastar · Mover";
#endif
        u.footer((std::string(mapHelp)+"    "+back).c_str());
    }
    void draw(unsigned *dst, const Journey &j, const Motion &m, const NpcArt &npc, const Preferences &prefs,
              bool full,const Gallery *art=nullptr) const {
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
        if(page!=Home && page!=Pause)kit().paintBackground(dst,1);
        const int alpha=int(255*panelMotion.value[1]);
        u.dy=int(panelMotion.value[0]);
        auto option=[&](const char *label,int k,bool enabled=true){
            auto r=rowBox(k);
            int y=r.y-u.dy+r.h/2;
            const bool selected=enabled&&row==k;
            if(page==Home || page==Pause){
                int center=page==Home?UiV3::titleRows[0]:UiV3::pauseRows[0];
                if(selected)u.focus(center,y+int(focusOffset.get()),std::max(153,u.measure(Body,label)/2+35)+int(8*(1-focusMotion.get())),
                                   int(alpha*focusMotion.get()));
                u.text(Body,center,y+11,label,selected?bright:enabled?ivory:0x8b8492,2,alpha);
            }else{
                if(selected)u.stamp(Pointer,r.x+18,y,int(alpha*focusMotion.get()));
                u.text(Body,r.x+48,y+11,label,selected?bright:enabled?ivory:muted,0,alpha);
            }
        };
        auto footer=[&](const std::string &s){ u.footer(s.c_str(),alpha); };
        if (page==Home){
            UiPolish::title(dst,titleClock,prefs.reduceMotion);
            u.inBox(Wordmark,UiV3::wordmark,alpha);
            u.stamp(Crest,UiV3::titleCrest[0],UiV3::titleCrest[1]+33,alpha);
            u.stamp(Filigree,UiV3::titleRule[0],UiV3::titleRule[1]+52,alpha);
            const char *items[]={"Continuar","Novo jogo","Carregar jogo","Configurações","Créditos","Pista de movimento","Sair"};
            for(int k=0;k<homeRows;++k)option(items[k],k,(k!=0&&k!=2)||resumeAllowed);
            u.text(Small,600,965,help,muted,2,alpha);
            return;
        }
        if(page==Pause){
            Canvas{dst}.rect(0,0,width,height,night,208);
            u.center(Heading,154,"Pausa",ivory,alpha);
            u.stamp(Divider,960,208,alpha);
            const char *items[]={"Continuar","Mapa","Inventário","Habilidades","Diário","Configurações","Voltar ao título"};
            for(int k=0;k<count();k++)option(items[k],k);
            u.stamp(Filigree,960,862,alpha);
            u.center(Small,931,std::string(help)+"    "+back,muted,alpha);
            return;
        }
        if(page==Map){u.dy=0;atlas(u,j,m,back);return;}
        if(page==Diary){npc.diary(dst,j.journal.current.story(),entry>=0?entry:row,entry<0,alpha);return;}
        if(page==Relics){
            u.pageHeading("Inventário",alpha);
            auto &frame=UiV3::inventory;
            u.corners(frame[0],frame[1],frame[2],frame[3],alpha);
            const char *groups[]={"Relíquias","Lume","Vitalidade"};
            const int icons[]={Leaf,Drop,Feather};
            for(int k=0;k<3;++k){
                int y=342+k*102;
                u.stamp(icons[k],241,y,k==category?alpha:126);
                u.text(Body,319,y+11,groups[k],k==category?bright:muted,0,alpha);
            }
            u.rect(1174,284,1,535,seam,130);
            auto active=Abilities::resolve(j.known(),j.journal.current.inactive());
            auto selected=relic(row);
            for(int i=0;i<relicCount();++i){
                auto r=rowBox(i);
                int y=r.y-u.dy;
                auto &item=*relic(i);
                u.rect(r.x,y,r.w,r.h,night,126);
                u.rect(r.x,y+r.h-1,r.w,1,i==row?ivory:seam,alpha);
                int icon=landmarkIndex(item), a=i==row?255:160;
                if(icon>=0 && art) art->relicIcon(dst,icon,r.x+r.w/2,y+r.h/2+u.dy,a);
                else u.stamp(itemArt(item),r.x+r.w/2,y+r.h/2,a);
            }
            if(selected){
                int icon=landmarkIndex(*selected);
                if(icon>=0 && art) art->relicIcon(dst,icon,1450,368+u.dy,alpha);
                else u.stamp(itemArt(*selected),1450,368,alpha);
                u.text(Menu,1450,526,selected->name,ivory,2,alpha);
                u.stamp(Filigree,1450,578,alpha);
                u.wrap(Body,1220,671,470,selected->description,ivory);
                if(selected->charm>=0)
                    u.text(Small,1450,817,failed?"Falha ao salvar":active&selected->power?"Equipado":"Guardado",aqua,2,alpha);
            }else{
                u.text(Menu,1450,531,"Nenhum item nesta categoria",ivory,2,alpha);
                u.wrap(Body,1224,625,450,"As descobertas das Ruínas aparecem aqui.",muted);
            }
            std::string controls="Esq. e dir. · Categoria";
            if(selected&&selected->charm>=0)
                controls+=pad?"    Cruz · Equipar ou guardar":"    Enter · Equipar ou guardar";
            footer(controls+"    "+back);
        }else if(page==Skills){
            u.pageHeading("Habilidades",alpha);
            u.rect(1080,281,1,540,seam,145);
            auto known=j.known();
            Ink diagram{dst,0,0,1};
            for(int k=0;k<skillCount;++k)
                for(int parent=0;parent<skillCount;++parent)
                    if(Abilities::catalog[k].needs&Abilities::catalog[parent].power){
                        auto a=skillBox(k),b=skillBox(parent);
                        diagram.line(a.x+72,a.y+72,b.x+72,b.y+72,seam,161);
                    }
            for(int k=0;k<skillCount;++k){
                const auto &ability=Abilities::catalog[k];
                auto r=skillBox(k);
                bool seen=(known&ability.power)!=0;
                diagram.disc(r.x+72,r.y+72,66,k==row?ivory:seam,k==row?alpha:145,2);
                u.stamp(itemArt(ability),r.x+72,r.y+72,seen?255:62);
            }
            auto &ability=Abilities::catalog[row];
            bool seen=(known&ability.power)!=0;
            u.stamp(itemArt(ability),1410,396,seen?255:84);
            u.text(Menu,1410,562,ability.name,ivory,2,alpha);
            u.stamp(Filigree,1410,632,alpha);
            u.wrap(Body,1170,728,495,seen?ability.description:"Ainda não descoberta.",seen?ivory:muted);
            footer(std::string(pad?"Direcional · Selecionar":"Setas · Selecionar")+"    "+back);
        }else if(page==SettingsPage){
            u.pageHeading("Configurações",alpha);
            const char *items[]={"Volume geral","Música","Efeitos sonoros","Legendas",
#ifdef _WIN32
                 "Tela cheia",
#endif
                 "Movimento reduzido","Partículas","Controles","Rever abertura","Voltar"};
            for(int k=0;k<count();++k){
                int y=308+k*64;
                option(k>=guideRow+1?(k==count()-1?"Voltar":"Rever abertura"):items[k],k);
                unsigned color=k==row?bright:muted;
                if(k<3){
                    int value=sliderX+prefs.gain[k]*sliderLength/100;
                    u.rect(sliderX,y-12,sliderLength,2,seam,alpha);
                    u.rect(sliderX,y-12,value-sliderX,2,bronze,alpha);
                    u.jewel(value,y-11,7,ivory,alpha);
                    u.text(Small,1510,y,std::to_string(prefs.gain[k])+"%",color,1,alpha);
                }else if(k==effectsRow){
                    const char *modes[]={"Padrão da plataforma","Reduzidas","Clássicas"};
                    u.text(Small,1510,y,modes[prefs.effectMode],color,1,alpha);
                }else if(k<=motionRow){
                    bool active=k==3?prefs.captions:k==motionRow?prefs.reduceMotion:full;
                    u.text(Small,1510,y,active?"Ativada":"Desativada",active?ivory:muted,1,alpha);
                }
            }
            footer(failed?"Falha ao salvar os ajustes.":std::string(row<3?"Esq. e dir. · Ajustar":help)+"    "+back);
        }else if(page==Load){
            u.pageHeading("Carregar jogo",alpha);
            const auto &record=j.journal.current;
            u.corners(270,245,1380,663,alpha);
            if(record.valid()){
                u.stamp(Pointer,344,368,alpha);
                u.stamp(Book,509,368,alpha);
                u.text(Body,684,357,roomName(record.rest),ivory,0,alpha);
                auto explored=record.visited.size();
                u.text(Small,684,407,std::to_string(explored)+(explored==1?" sala registrada":" salas registradas"),muted,0,alpha);
                u.rect(397,451,1140,1,seam,170);
            }else u.text(Body,684,382,"Nenhuma jornada gravada",muted,0,alpha);
            footer(std::string(help)+"    "+back);
        }else if(page==Confirm){
            u.pageHeading("Iniciar nova jornada",alpha);
            u.text(Body,960,473,"O progresso atual será substituído. Uma cópia do último registro será mantida.",ivory,2,alpha);
            option("Cancelar",0);option("Iniciar novo jogo",1);
            if(failed)u.center(Small,756,"Falha ao salvar. A jornada foi mantida.",bright,alpha);
            footer(std::string(help)+"    "+back);
        }else if(page==Guide){
            u.pageHeading("Controles",alpha);
            const char *actions[]={"Mover","Saltar","Dash","Atacar","Esquivar","Curar","Interagir","Diário","Pausa","Confirmar","Voltar"};
            const char *kb[]={"A / D","Espaço","K","J","H","Q","E","Tab","P / Esc","Enter","Esc"};
            const char *ds[]={"Direcional / analógico","Cruz","R1","Quadrado","Círculo","L2","Cima","R2","Touchpad","Cruz","Círculo"};
            for(int k=0;k<11;k++){
                int y=309+k*53;
                u.text(Body,405,y,actions[k],ivory,0,alpha);
#ifndef PS4
                u.text(Small,934,y,kb[k],muted,2,alpha);
#endif
                u.text(Small,1510,y,ds[k],ivory,1,alpha);
            }
            footer(back);
        }else if(page==Credits){
            u.pageHeading("Créditos",alpha);
            u.stamp(Medallion,960,390,alpha);
            u.center(Menu,535,"Travessia",ivory,alpha);
            u.center(Body,631,"Cormorant Garamond e Lora",ivory,alpha);
            u.center(Small,688,"SIL Open Font License 1.1",muted,alpha);
            u.center(Small,790,"SDL2    ·    FFmpeg    ·    stb_image    ·    LDtk",muted,alpha);
            footer(back);
        }
    }
};
