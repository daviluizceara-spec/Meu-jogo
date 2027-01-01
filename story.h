#pragma once
#include "journal.h"
#include "npc/integracao/npc_animacao.h"

namespace Tale {
struct Goal { unsigned bit; int icon; const char *text; };
struct Rule { int node; unsigned all,none; };
struct Choice { const char *text; int next; };
struct Node {
    const char *key;
    int portrait,pages;
    const char *line[2];
    int count;
    Choice choices[3];
    unsigned need,grant;
};
struct Person {
    const char *name;
    int site,size;
    const char *title,*reward;
    int icon;
    unsigned accepted,completed;
    int count;
    Goal goals[3];
    Rule rules[7];
    Node nodes[11];
};
}
#include "npc_data.h"

namespace Tale {
// Nonphysical anchors in LDtk world units. The first four are people.
// Other anchors reference quest and objective indices, not inventory slots.
struct Anchor { int site,x,y,person,goal; };
using namespace Ruins;
constexpr Anchor anchors[]={
    {Spring,432,1456,0,-1},{Archive,1616,2080,1,-1},{Garden,2180,2128,2,-1},{Vigil,1300,928,3,-1},
    {Archive,2064,2080,0,0},{Bell,2752,1184,1,0},{Bridge,4936,1184,1,1},{Choir,5536,1744,1,2},
    {Spring,2536,1504,2,0},{Canal,780,2496,2,1},{Garden,1456,1024,2,2},
    {Bridge,1856,1616,3,0},{Canal,6944,2336,3,1}
};
inline int resident(int site) {
    for(int i=0;i<4;i++) if(people[i].site==site) return i;
    return -1;
}
inline int entry(const Person &p,unsigned bits,int flags) {
    if(flags&Victory) bits|=1u<<17;
    for(auto &r:p.rules)
        if((bits&r.all)==r.all && !(bits&r.none)) return r.node;
    return -1;
}
struct Command { bool confirm=false, back=false, up=false, down=false, log=false, cancel=false; };

struct Book {
    int npc=-1,node=0,page=0,cursor=0,record=-1,age=0,notice=0,item=-1;
    int clock=0, gesture=0;
    bool failure=false, market=false;
    const char *localTitle=nullptr;
    const char *const *local=nullptr;
    int pages=0;
    bool open() const {return npc>=0 || record>=0 || local || market;}
    void startLocal(const char *title,const char *const *lines,int count){
        localTitle=title; local=lines; pages=count;
        page=age=0; failure=false;
    }
    const Node &line() const {return people[npc].nodes[node];}
    bool last() const {return page+1==line().pages;}
    void close(){
        if(npc>=0) gesture=126;
        npc=record=-1; local=nullptr; failure=false; clock=0;
    }
    void resetRoom(){ *this=Book{}; }
    void tick(int steps){
        clock=(clock+steps)%144000;
        if(gesture>0 && (gesture-=steps)<=0){gesture=clock=0;}
        if(notice>0) notice-=steps;
        if(open()) age+=steps;
    }
    int closest(const Motion &m,unsigned bits) const {
        int target=-1;
        float dist=246;
        for(int i=0;i<13;i++){
            auto &a=anchors[i];
            if(a.site!=m.site || fabsf(m.y-a.y)>6) continue;
            if(a.goal>=0 && (bits&people[a.person].goals[a.goal].bit)) continue;
            float d=fabsf(m.x-a.x);
            if(d<dist && m.clearLine(m.x,m.y-96,a.x,a.y-96)) {target=i;dist=d;}
        }
        return target;
    }
    void visit(int dest){ node=dest; cursor=page=age=0; failure=false; }
    bool store(Journal &j,int rest,int flags,unsigned bit,int icon) {
        auto prior=j.current.story();
        if(prior&bit) return true;
        failure=!j.commit(rest,flags,prior|bit);
        if(!failure || npc<0){item=icon;notice=300;}
        return !failure;
    }
    void start(int index,Journal &j,int rest,int flags){
        auto &a=anchors[index];
        auto &p=people[a.person];
        failure=false; notice=0;
        if(a.goal>=0){
            auto &g=p.goals[a.goal];
            store(j,rest,flags,g.bit,g.icon);
            return;
        }
        npc=a.person;
        visit(entry(p,j.current.story(),flags));
        clock=gesture=0;
    }
    void input(Command cmd,Journal &j,int rest,int flags){
        if(cmd.cancel){close();return;}
        if(local){
            if(cmd.back || (cmd.confirm && page+1==pages)) close();
            else if(cmd.confirm){++page;age=0;}
            return;
        }
        if(record>=0){
            if(cmd.back || cmd.log) record=-1;
            else if(cmd.up || cmd.down) record=(record+(cmd.up?3:1))%4;
            return;
        }
        if(cmd.log){record=npc<0?0:npc;age=0;return;}
        if(npc<0) return;
        if(cmd.back){close();return;}
        auto &p=people[npc];
        auto &n=line();
        if(last() && (cmd.up || cmd.down))
            cursor=(cursor+n.count+(cmd.down?1:-1))%n.count;
        if(!cmd.confirm) return;
        if(!last()){++page;age=0;return;}
        if(n.grant && (j.current.story()&n.need)==n.need &&
           !store(j,rest,flags,n.grant,n.grant==p.completed?p.icon:-1)) return;
        int next=n.choices[cursor].next;
        if(next<0) close(); else visit(next);
    }
};
}
