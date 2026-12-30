#pragma once
#include "abilities.h"
#include "region.h"

namespace Special {
enum Place { Sino, Colosso, Peregrinos };
enum Action { None, Inscription, Memory, Relic, Winch, Pilgrim, Diary };
constexpr const char *keys[]={"ruinas.coro","ruinas.abismo","ruinas.vigilia"};
constexpr const char *names[]={"O Sino que Esqueceu","O Colosso Partido","Santuário dos Peregrinos"};
constexpr int first[]={140,146,150,156};
constexpr const char *seen="ruinas.sino.memory_seen", *chamber="ruinas.colosso.chamber_discovered",
                            *shortcut="ruinas.colosso.shortcut_open", *conversation="ruinas.peregrinos.first_conversation";
struct Item { const char *id,*claimed; Abilities::Definition entry; };
constexpr Item items[]={
    {"ruinas.item.fragmento_memoria","ruinas.sino.reward_claimed",
     {{},0,Abilities::Charm,-1,"Fragmento de Memória","Um eco que recusou o esquecimento."}},
    {"ruinas.item.fragmento_reliquia_ancestral","ruinas.colosso.reward_claimed",
     {{},0,Abilities::Charm,-1,"Fragmento de Relíquia Ancestral","Uma pequena peça do que outrora sustentava o colosso."}},
    {"ruinas.item.amuleto_viajante","ruinas.peregrinos.reward_claimed",
     {{},0,Abilities::Charm,-1,"Amuleto do Viajante","Para que a próxima travessia lhe custe um pouco menos."}}
};
constexpr int duration=7*120;
constexpr const char *present="A pedra guardou o que a voz perdeu.";
constexpr const char *past="Não procuramos o alto. Deixamos a lembrança onde o arco ainda sustenta a pedra.";
constexpr const char *inside[]={"Até os gigantes precisam de um chão."};
constexpr const char *pilgrim[]={
    "Pensei que não veria outra máscara como a sua.",
    "Não sei de onde vem. Mas conheço o peso que carrega.",
    "Descanse um instante. Aqui, ninguém precisa provar que merece continuar.",
    "Para que a próxima travessia lhe custe um pouco menos."
};
constexpr const char *diary[]={
    "Cheguei antes do frio. Deixei uma vela acesa para quem viesse depois.",
    "Hoje os passos voltaram a atravessar o corredor. Há mais viajantes do que eu imaginava.",
    "O caminho não se tornou menor. Aprendemos a dividir o peso."
};
struct Anchor { Action action; int place,x,y; };
constexpr Anchor anchors[]={
    {Inscription,Sino,3440,2784}, {Memory,Sino,4736,1936},
    {Relic,Colosso,5184,3952}, {Winch,Colosso,5352,3952},
    {Pilgrim,Peregrinos,5480,1456}, {Diary,Peregrinos,5648,1456}
};
constexpr Block hatch{5440,3952,192,32,false};
inline int group(int site) {
    if(!Ruins::world().contains(site)) return -1;
    const auto &key=Ruins::level(site).key;
    for(int i=0;i<3;++i) if(key==keys[i]) return i;
    return -1;
}
}
