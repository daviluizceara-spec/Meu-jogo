#pragma once

namespace Abilities {
using Mask = unsigned;
enum Power : Mask {
    Dash = 1u << 0, Vertical = 1u << 1, Wall = 1u << 2, Pogo = 1u << 3,
    Veteran = 1u << 4, DoubleDash = 1u << 5, Wind = 1u << 6, Glass = 1u << 7,
    Echo = 1u << 8, Well = 1u << 9, Feather = 1u << 10, Plume = 1u << 11, Rope = 1u << 12
};
constexpr Mask saved = Dash | Vertical | Wall | Pogo | Veteran | Rope;
constexpr Mask legacy = Dash | Vertical | Wall | Veteran;
constexpr Mask moves = Dash | Vertical | Wall | Pogo | DoubleDash;
enum Kind { Movement, Blade, Lume, Charm, Health };
struct Definition {
    Power power;
    Mask needs;
    Kind kind;
    int charm;
    const char *name, *description;
};
constexpr Definition catalog[] = {
    {Dash,0,Movement,-1,"Passo da Corrente","Impulso no chão e no ar. Libera a esquiva e o segundo corte aéreo."},
    {Vertical,0,Blade,-1,"Cortes da Presilha","Libera cortes direcionais, sequência terrestre e ataque carregado."},
    {Wall,0,Movement,-1,"Âncora do Sino","Encoste numa parede em queda. Salte de novo para se afastar."},
    {Pogo,Vertical,Blade,-1,"Retorno do Eco","Acerte um alvo abaixo durante a queda para ganhar altura."},
    {Rope,0,Movement,-1,"Corda do Peregrino","Aponte para um anel e pressione F ou L1. Cima e baixo ajustam o alcance. Pressione de novo para soltar."},
    {DoubleDash,Dash,Movement,-1,"Selo do Guardião","Um segundo impulso aéreo antes de tocar o chão."},
    {Wind,Dash,Charm,0,"Vento da Fenda","O dash recarrega mais cedo."},
    {Glass,0,Charm,1,"Vidro ressonante","Concentre o Lume por menos tempo para curar."},
    {Echo,0,Charm,2,"Eco da Ponte","Derrotar inimigos comuns devolve Lume."},
    {Well,0,Lume,-1,"Âmbar do Carrilhão","Mais espaço para Lume. Descansar enche a reserva."},
    {Feather,0,Health,-1,"Pena do Jardim","Uma pena adicional de vida máxima."},
    {Plume,0,Health,-1,"Pluma de Pedra","Uma pena adicional de vida máxima."}
};
constexpr int count = sizeof catalog / sizeof *catalog;
constexpr int baseHealth = 5, baseLume = 4, reserveBonus = 2, healthBonus = 1;
constexpr bool valid() {
    Mask prior = 0;
    unsigned charms = 0;
    for (auto &item : catalog) {
        if ((prior & item.power) || (item.power & (item.power-1)) || (item.needs & ~prior)) return false;
        prior |= item.power;
        if (item.charm >= 0) {
            if (item.charm > 2 || (charms & (1u << item.charm))) return false;
            charms |= 1u << item.charm;
        }
    }
    return (saved & ~(prior | Veteran)) == 0 && charms == 7;
}
static_assert(valid(),"Ability dependencies must be ordered, with distinct powers and charms");

inline Mask resolve(Mask discovered, unsigned inactive = 0) {
    Mask active = 0;
    for (auto &item : catalog)
        if ((discovered & item.power) && (active & item.needs) == item.needs &&
            (item.charm < 0 || !(inactive & (1u << item.charm))))
            active |= item.power;
    return active;
}
inline const Definition *definition(Mask power) {
    for (auto &item : catalog)
        if (item.power == power) return &item;
    return nullptr;
}
}
