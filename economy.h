#pragma once
#include "story.h"

namespace Economy {
enum Index { CoinIcon, Purse, Leaf, FeatherShard, LumeShard, Sword, Cloak, Reel,
             Vane, Lens, Anchor, Seed, Map, Register, ClosedCache, OpenCache };
struct Item {
    const char *id, *name, *description;
    unsigned price;
    int vendor, required;
    bool relic;
};
#include "economy_data.h"
constexpr int capacity=2;
constexpr int merchantCount=2;
struct Vendor {
    const char *name, *hello;
    int site, x, y, side, propX;
};
constexpr Vendor vendors[]={
    {"Téo","Olha só, um viajante! Minha primeira visita desde que a ponte decidiu tirar férias.",
     Ruins::Bell,336,1664,182,212},
    {"Mara","A espada está inteira. O manto, nem tanto. Vamos ver o que dá para fazer.",
     Ruins::Canal,328,2496,200,205}
};
inline int resident(int site){
    for(int i=0;i<merchantCount;++i) if(vendors[i].site==site)return i+4;
    return Tale::resident(site);
}
constexpr const char *healthFragments[]={"economia.fragmento.canal","economia.fragmento.colosso","economia.fragmento.jardim"};
constexpr const char *lumeFragments[]={"economia.fragmento.nascente","economia.fragmento.sino","economia.fragmento.arquivo"};
inline int offer(int vendor,int row){
    for(unsigned i=0;i<sizeof(items)/sizeof(*items);++i)
        if(items[i].vendor==vendor && row--==0)return int(i);
    return -1;
}
inline int offers(int vendor){
    int n=0;
    for(const auto &item:items) n+=item.vendor==vendor;
    return n;
}
inline bool owned(const Journal &j,int item){return j.events.count(items[item].id)!=0;}
inline std::string equippedKey(int item){return std::string("equipada.")+items[item].id;}
inline bool equipped(const Journal &j,int item){return j.events.count(equippedKey(item))!=0;}
inline int slots(const Journal &j){
    int used=0;
    for(unsigned i=0;i<sizeof(items)/sizeof(*items);++i)
        if(items[i].relic && equipped(j,i))++used;
    return used;
}
inline void earn(Journal &j,unsigned amount){j.marks=std::min(unsigned(Journal::marksCap),j.marks+amount);}
struct Coin { float x=0,y=0,vy=0; int age=0, value=0; };
struct Shop {
    int seller=-1,row=0;
    bool confirm=false;
    const char *status=nullptr;
};
enum Result { Done, Locked, Sold, Poor, Full, Failed };
inline Result transact(Journal &j,int rest,int flags,Abilities::Mask learned,
                       int index,int access,bool toggle){
    const auto &item=items[index];
    const bool already=owned(j,index);
    const unsigned prior=j.marks;
    std::string key=item.id;
    bool remove=false;
    if(toggle){
        if(!item.relic || !already)return Sold;
        key=equippedKey(index);
        remove=j.events.count(key)!=0;
        if(!remove && slots(j)>=capacity)return Full;
    } else {
        if(already || !item.price)return Sold;
        if((access&item.required)!=item.required)return Locked;
        if(j.marks<item.price)return Poor;
        j.marks-=item.price;
    }
    if(remove)j.events.erase(key);
    else j.events.insert(key);
    if(j.commit(rest,flags,j.current.story(),learned,j.current.inactive()))return Done;
    if(remove)j.events.insert(key);
    else j.events.erase(key);
    j.marks=prior;
    return Failed;
}
}
