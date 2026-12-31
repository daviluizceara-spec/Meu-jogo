#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../combat_range.h"
#include "../sound.h"
#include <cassert>

using CombatFeedback::Cue;

int count(const Combat &c,Cue cue) {
    const auto &f=c.feedback;
    int n=0;
    for (unsigned i=f.first();i<f.written;++i)
        n+=f.get(i).cue==cue;
    return n;
}

int main() {
    assert(!SDL_Init(0));
    assert(Ruins::world().load(nullptr));
    static Room room;
    static Sound sound;
    assert(room.init("assets/motion.bin") && room.combatArt.ready);
    assert(sound.load() && sound.combatClips);
    for (const auto &image:room.combatArt.images) assert(image.w && image.h && !image.pixels.empty());
    for (const auto &clip:sound.combatBank) assert(!clip.empty() && clip.size()<=72000);

    for (int face:{-1,1}) for (bool hit:{false,true}) {
        CombatRange::Trial trial;
        auto &m=trial.motion;
        auto &c=trial.combat;
        m.face=face;
        for (auto &target:c.targets) target={-2000,-2000};
        if (hit) c.targets[0]={m.x+face*171,m.y-129};
        trial.step({},Cut::Across,false);
        assert(!count(c,Cue::attack_active_light));
        for (int k=0;k<45;++k) {
            trial.step({},Cut::None,false);
            if (c.action.tick==c.action.timing().first && c.action.active())
                assert(count(c,Cue::attack_active_light)==1);
        }
        assert(count(c,Cue::attack_active_light)==1);
        assert(count(c,Cue::confirmed_hit)==int(hit));
        assert(c.targets[0].hits==int(hit));
    }
    {
        CombatRange::Trial t;
        t.step({},Cut::None,true);
        while (t.threat<CombatRange::Trial::release-3) t.step({},Cut::None,false);
        Input dodge{};
        dodge.evade=true;
        dodge.axis=-1;
        t.step(dodge,Cut::None,false);
        for(int i=0;i<9;++i) t.step({},Cut::None,false);
        assert(t.combat.riposte && count(t.combat,Cue::dodge_start)==1 &&
               count(t.combat,Cue::dodge_perfect_confirmed)==1 &&
               !count(t.combat,Cue::player_hit_confirmed));
        assert(t.combat.freeze<=t.combat.lab.stop);
    }
    {
        CombatRange::Trial t;
        Input dash{};
        dash.dash=true;
        t.step(dash,Cut::None,false);
        for (int k=0;k<36;++k) t.step({},Cut::None,false);
        assert(count(t.combat,Cue::dash_start)==1);
    }
    {
        CombatRange::Trial t;
        t.motion.grounded=false;
        t.motion.y-=52;
        t.motion.vy=380;
        for (int k=0;k<60;++k) t.step({},Cut::None,false);
        assert(count(t.combat,Cue::land_confirmed)==1);
        assert(count(t.combat,Cue::footstep_marker)==0);
    }
    {
        CombatRange::Trial t;
        t.motion.grounded=false;
        t.motion.y-=65;
        t.motion.vy=440;
        for (int k=0;k<24;++k)
            t.step({},k==0?Cut::Down:Cut::None,false);
        assert(count(t.combat,Cue::confirmed_ground_hit)==1);
    }

    for (int type : {0,1}) {
        Interactive::State props;
        Combat c;
        Motion m;
        props.add(type,int(m.x)+128,int(m.y));
        const auto &prop=props.props[0];
        const float y=m.y-prop.height()*.5f;
        c.action={Cut::Across,1,10,false};
        c.swingSerial=1;
        c.blade={{m.x+54,y},{m.x+209,y}};
        props.step(m,c,&c.feedback);
        assert(count(c,Cue::confirmed_hit)==1);
        assert(c.feedback.get(0).material==(type==1?CombatFeedback::Material::wood:CombatFeedback::Material::stone));
        props.step(m,c,&c.feedback);
        assert(count(c,Cue::confirmed_hit)==1);
    }

    Combat demo;
    Motion listener;
    const Point2 center{listener.x,listener.y-120};
    constexpr Audio::Bus fx=Audio::CombatFx;
    unsigned before=sound.mixer.started[fx];
    demo.feedback.push({Cue::confirmed_hit,center,0,1,1,0,CombatFeedback::Material::armor});
    demo.feedback.push({Cue::confirmed_hit,{center.x+203,center.y},0,1,1,0,CombatFeedback::Material::stone});
    sound.practice(listener,demo);
    assert(sound.mixer.started[fx]==before+2);
    sound.practice(listener,demo);
    assert(sound.mixer.started[fx]==before+2);
    int peak=0;
    int16_t output[4800*2];
    sound.mixFrames(output,4800);
    for (const int n:output) peak=std::max(peak,std::abs(n));
    assert(peak>100 && peak<32767);
    printf("28 texturas, 20 clipes, sincronização, materiais e deduplicação OK. Pico dois impactos: %d/32767\n",peak);
}
