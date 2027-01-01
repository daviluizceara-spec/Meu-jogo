#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../controls.h"
#include <cassert>
#include <cstdio>

static Room scene;
static unsigned image[width*height];
using namespace Ruins;
using namespace Economy;

static void capture(const char *kind,int id,Journey &j,Combat &c,Motion &m){
    assert(scene.stream.prime(m.site));
    assert(scene.npcs.active==id && scene.npcs.portrait);
    scene.explore(image,m,c,j);
    char path[80];
    snprintf(path,sizeof path,"%s-%d.bgra",kind,id);
    auto *file=fopen(path,"wb");
    assert(file && fwrite(image,sizeof image,1,file)==1 && !fclose(file));
}

int main(int argc,char **argv){
    assert(argc==2 && SDL_Init(SDL_INIT_GAMECONTROLLER|SDL_INIT_VIDEO)==0);
    assert(world().load(nullptr) && scene.init("assets/motion.bin") && Interface::kit().load());
    Journey j; Motion m; Combat c;
    j.begin(c,m,argv[1]);
    j.fade=0;
    const unsigned startingStory=j.journal.current.story();
    auto command=[&](bool yes=false,bool no=false,bool up=false,bool down=false){
        assert(j.interact(c,m,{yes,no,up,down},false,2));
    };
    for(int i=0;i<4;++i){
        const auto &a=Tale::anchors[i];
        int offset=i==0?-140:142;
        j.enter(c,m,a.site,a.x+offset,a.y,true);
        assert(m.grounded && j.encounter(c,m)==i);
        capture("world",i,j,c,m);
        assert(j.interact(c,m,{},true,2) && j.book.npc==i);
        for(int n=0;n<24;++n)command();
        capture("dialogue",i,j,c,m);
        if(i==1 || i==2){
            command(false,false,true);
            assert(j.book.market && j.shop.seller==i);
            command(false,true);
            assert(j.book.npc==i && !j.book.market);
        }
        command(false,true);
    }
    for(int i=0;i<merchantCount;++i){
        auto &v=vendors[i];
        auto &l=level(v.site);
        assert(l.supports(v.x,v.y) && l.supports(v.propX,v.y));
        j.enter(c,m,v.site,v.x+161,v.y,true);
        assert(j.vendorNear(c,m)<0);
        Input in; in.axis=-1;
        for(int k=0;k<43;++k)j.step(c,m,in,Cut::None,false);
        assert(m.grounded && j.vendorNear(c,m)==i+4);
        capture("world",i+4,j,c,m);
        assert(j.interact(c,m,{},true,2) && j.shop.seller==i+4);
        for(int n=0;n<24;++n)command();
        capture("dialogue",i+4,j,c,m);
        command(true);assert(j.shop.confirm);
        command(false,true);assert(!j.shop.confirm && j.book.market && j.journal.marks==0);
        command(true);command(true);assert(!j.journal.marks && !owned(j.journal,i?Sword:Vane));
        command(false,true);assert(!j.book.open());
    }
#if SDL_VERSION_ATLEAST(2,0,14)
    // The same SDL controls used by the game must route commands to the market.
    {
        Controls pad;
        int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,SDL_CONTROLLER_AXIS_MAX,
                                         SDL_CONTROLLER_BUTTON_MAX,0);
        assert(id>=0);
        auto *joystick=SDL_JoystickOpen(id);
        assert(joystick);
        const auto &v=vendors[0];
        j.enter(c,m,v.site,v.x,v.y,true);
        auto poll=[&]{
            bool show=false,done=false;
            pad.modal=j.book.open();
            auto in=pad.poll(show,done,&c.lab);
            assert(!done && (!pad.modal || (!in.tap && !in.jump && pad.request==Cut::None)));
            j.interact(c,m,pad.talk,pad.use,2);
        };
        auto press=[&](SDL_GameControllerButton button){
            SDL_JoystickSetVirtualButton(joystick,button,1);poll();poll();
            SDL_JoystickSetVirtualButton(joystick,button,0);poll();
        };
        poll();
        press(SDL_CONTROLLER_BUTTON_DPAD_UP);
        assert(j.shop.seller==4 && j.book.market);
        press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        assert(j.shop.row==1);
        press(SDL_CONTROLLER_BUTTON_A);
        assert(j.shop.confirm);
        press(SDL_CONTROLLER_BUTTON_B);
        assert(!j.shop.confirm && j.book.market);
        press(SDL_CONTROLLER_BUTTON_B);
        assert(!j.book.open());
        SDL_JoystickClose(joystick);
        assert(!SDL_JoystickDetachVirtual(id));
        puts("SDL virtual: seleção, confirmação e retorno da loja sem comandos de combate OK");
    }
#endif
    auto tx=[&](int id,int access=7,bool toggle=false){
        return transact(j.journal,j.checkpoint,j.flags,j.learned,id,access,toggle);
    };
    j.journal.marks=500;
    assert(tx(Sword,0)==Locked && j.journal.marks==500);
    assert(tx(Vane)==Done && j.journal.marks==455);
    auto revision=j.journal.current.revision;
    assert(tx(Vane)==Sold && j.journal.current.revision==revision);
    assert(tx(Vane,7,true)==Done && tx(Lens)==Done && tx(Lens,7,true)==Done);
    assert(tx(Seed)==Done && tx(Seed,7,true)==Full && slots(j.journal)==2);
    assert(tx(Lens,7,true)==Done && tx(Seed,7,true)==Done && slots(j.journal)==2);
    assert(tx(Sword)==Done && tx(Cloak)==Done && tx(Reel)==Done && tx(Map)==Done);
    auto prior=j.journal.marks;
    j.journal.available=false;
    assert(tx(Leaf)==Failed && !owned(j.journal,Leaf) && j.journal.marks==prior);
    assert(tx(Vane,7,true)==Failed && equipped(j.journal,Vane));
    j.journal.available=true;
    Journal loaded;
    assert(loaded.open(argv[1]) && loaded.marks==prior && loaded.current.story()==startingStory);
    assert(equipped(loaded,Seed) && equipped(loaded,Vane) && owned(loaded,Map));
    j.refreshEconomy();j.abilities(c,m);
    assert(c.fineEdge && c.seedRelic && m.recoilTicks==24 && j.rope.retract>1 && m.landRecovery<1);

    // Defeating an authored campaign foe creates a physical pickup. The normal
    // movement step collects it only after the protagonist reaches it.
    const auto *spawn=level(Spring).find(CascoSpawn);
    assert(spawn);
    j.enter(c,m,Spring,spawn->x+300,spawn->y,true);
    auto &foe=j.wild.enemies[0];
    assert(foe.alive());
    while(foe.alive())foe.hurt(1,Cut::Across,false);
    j.step(c,m,{},Cut::None,false);
    assert(j.coins[0].value>=2 && j.journal.marks==prior);
    Input forward;forward.axis=-1;
    for(int k=0;k<105 && j.coins[0].value;++k)j.step(c,m,forward,Cut::None,false);
    assert(!j.coins[0].value && j.journal.marks>prior);
    j.store(m);assert(!j.failed);
    assert(loaded.open(argv[1]) && loaded.marks==j.journal.marks);
    assert(loaded.restart() && loaded.marks==0 && !owned(loaded,Vane));
    // Existing exploration rewards count once without minting retroactive currency.
    j.journal.events.insert(Rope::canalLoot);
    j.journal.events.insert(Special::chamber);
    j.journal.events.insert(Rope::springLoot);
    j.journal.events.insert(Special::items[Special::Sino].claimed);
    j.flags|=Feather|Clasp;
    j.journal.events.insert(Economy::healthFragments[0]);
    assert(j.healthFragments()==3 && j.lumeFragments()==3);
    j.abilities(c,m);j.updateFragmentHealth(c);
    assert(c.life.reserve==Progression::maxLume(j.known())+2);
    assert(c.life.maximum==std::min(int(Vitality::slots),Progression::maxHealth(j.known())+2));
    puts("6 NPCs / lojas V3 / compras, cancelamento, persistência, equipar, moeda física, campanha nova OK");
}
