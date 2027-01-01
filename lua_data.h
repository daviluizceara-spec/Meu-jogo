#pragma once
// Generated from the Lua V2 manifests by tools/lua-art.py.
namespace Lua {
enum Frame {
    Hero_attack_follow,
    Hero_attack_recover,
    Hero_attack_strike,
    Hero_attack_windup,
    Hero_crouch,
    Hero_dash,
    Hero_defeat,
    Hero_dodge,
    Hero_down_recover,
    Hero_down_strike,
    Hero_down_windup,
    Hero_heal_end,
    Hero_heal_hold,
    Hero_heal_start,
    Hero_hurt_00,
    Hero_hurt_01,
    Hero_idle_00,
    Hero_idle_01,
    Hero_idle_02,
    Hero_idle_03,
    Hero_jump_apex,
    Hero_jump_fall,
    Hero_jump_rise,
    Hero_jump_takeoff,
    Hero_land_00,
    Hero_land_01,
    Hero_ledge_climb,
    Hero_pogo_rebound,
    Hero_run_00,
    Hero_run_01,
    Hero_run_02,
    Hero_run_03,
    Hero_up_extend,
    Hero_up_recover,
    Hero_up_strike,
    Hero_up_windup,
    Hero_walk_00,
    Hero_walk_01,
    Hero_walk_02,
    Hero_walk_03,
    Hero_wall_jump,
    Hero_wall_push,
    Hero_wall_slide,
    Hero_wall_slide_alt,
    agua_cascata_00,
    agua_cascata_01,
    agua_cascata_02,
    agua_cascata_03,
    agua_onda_00,
    agua_onda_01,
    agua_onda_02,
    agua_onda_03,
    agua_respingo_00,
    agua_respingo_01,
    agua_respingo_02,
    agua_respingo_03,
    arquitetura_arco_inteiro,
    arquitetura_arco_partido,
    arquitetura_piso_continuo,
    arquitetura_ponte_madeira,
    fauna_casquilho_esconde,
    fauna_casquilho_idle,
    fauna_casquilho_passo_a,
    fauna_casquilho_passo_b,
    fauna_lagartixa_alerta,
    fauna_lagartixa_idle,
    fauna_lagartixa_passo_a,
    fauna_lagartixa_passo_b,
    fauna_mariposa_asa_alta,
    fauna_mariposa_asa_baixa,
    fauna_mariposa_asa_media,
    interiores_castical,
    interiores_estante,
    interiores_fonte_bacia,
    interiores_lampiao,
    interiores_mesa_pergaminho,
    interiores_nicho,
    interiores_porta_arco,
    interiores_tapecaria,
    interiores_vitral,
    marcos_brotos_lume,
    marcos_cogumelos,
    marcos_estatua,
    marcos_pilar_xisto,
    marcos_ramo_rubro,
    marcos_santuario,
    marcos_trepadeira,
    mecanismos_alavanca_ativa,
    mecanismos_alavanca_fechada,
    mecanismos_balsa_ativa,
    mecanismos_balsa_travada,
    mecanismos_berco_alto,
    mecanismos_berco_baixo,
    mecanismos_escada_enrolada,
    mecanismos_escada_soltar,
    mecanismos_guincho_ativo,
    mecanismos_guincho_fechado,
    particulas_folhas_00,
    particulas_folhas_01,
    particulas_folhas_02,
    particulas_folhas_03,
    particulas_lume_00,
    particulas_lume_01,
    particulas_lume_02,
    particulas_lume_03,
    particulas_poeira_00,
    particulas_poeira_01,
    particulas_poeira_02,
    particulas_poeira_03,
    recompensas_banco_aceso,
    recompensas_banco_apagado,
    recompensas_farol_aceso,
    segredos_tecido_aberto,
    segredos_tecido_dir,
    segredos_tecido_esq,
    segredos_tecido_fechado,
    segredos_vidro_intacto,
    terreno_calcario_aqueduto,
    terreno_calcario_arco_ponte,
    terreno_calcario_dreno,
    terreno_calcario_trecho_aqueduto,
    terreno_jardim_arbusto,
    terreno_jardim_arco,
    terreno_jardim_parede_esquerda,
    terreno_jardim_piso,
    terreno_jardim_trepadeira,
    terreno_jardim_tronco,
    terreno_ruinas_pilar,
    terreno_ruinas_piso,
    terreno_ruinas_porta,
    terreno_santuario_arco,
    terreno_santuario_estandarte,
    terreno_santuario_lectern,
    terreno_santuario_pilar,
    terreno_santuario_piso,
    terreno_santuario_vitral,
    terreno_xisto_arco,
    terreno_xisto_parede_vertical,
    terreno_xisto_piso,
    terreno_xisto_recesso,
    terreno_xisto_suporte,
    travas_braseiro,
    travas_sino_idle,
    vegetacao_flor_00,
    vegetacao_flor_dir,
    vegetacao_flor_esq,
    vegetacao_grama_00,
    vegetacao_grama_dir,
    vegetacao_grama_esq,
    vegetacao_samambaia_00,
    vegetacao_samambaia_dir,
    vegetacao_samambaia_esq,
    material_arquitetura,
    material_terreno_xisto,
    material_terreno_jardim,
    material_terreno_ruinas,
    material_terreno_santuario,
    Count
};
struct Clip { const Frame *frames; const unsigned short *ends; int count, span; };
constexpr Frame cascataFrames[] = {agua_cascata_00, agua_cascata_01, agua_cascata_02, agua_cascata_03};
constexpr unsigned short cascataEnds[] = {100, 200, 300, 400};
constexpr Clip cascata = {cascataFrames,cascataEnds,4,400};
constexpr Frame ondaFrames[] = {agua_onda_00, agua_onda_01, agua_onda_02, agua_onda_03};
constexpr unsigned short ondaEnds[] = {70, 160, 270, 400};
constexpr Clip onda = {ondaFrames,ondaEnds,4,400};
constexpr Frame respingoFrames[] = {agua_respingo_00, agua_respingo_01, agua_respingo_02, agua_respingo_03};
constexpr unsigned short respingoEnds[] = {55, 130, 220, 340};
constexpr Clip respingo = {respingoFrames,respingoEnds,4,340};
constexpr Frame folhasFrames[] = {particulas_folhas_00, particulas_folhas_01, particulas_folhas_02, particulas_folhas_03};
constexpr unsigned short folhasEnds[] = {60, 135, 235, 380};
constexpr Clip folhas = {folhasFrames,folhasEnds,4,380};
constexpr Frame lumeFrames[] = {particulas_lume_00, particulas_lume_01, particulas_lume_02, particulas_lume_03};
constexpr unsigned short lumeEnds[] = {100, 220, 320, 500};
constexpr Clip lume = {lumeFrames,lumeEnds,4,500};
constexpr Frame poeiraFrames[] = {particulas_poeira_00, particulas_poeira_01, particulas_poeira_02, particulas_poeira_03};
constexpr unsigned short poeiraEnds[] = {60, 145, 245, 375};
constexpr Clip poeira = {poeiraFrames,poeiraEnds,4,375};
constexpr Frame tecido_ventoFrames[] = {segredos_tecido_fechado, segredos_tecido_esq, segredos_tecido_fechado, segredos_tecido_dir};
constexpr unsigned short tecido_ventoEnds[] = {420, 670, 1120, 1370};
constexpr Clip tecido_vento = {tecido_ventoFrames,tecido_ventoEnds,4,1370};
constexpr Frame casquilho_caminharFrames[] = {fauna_casquilho_passo_a, fauna_casquilho_idle, fauna_casquilho_passo_b, fauna_casquilho_idle};
constexpr unsigned short casquilho_caminharEnds[] = {135, 225, 360, 450};
constexpr Clip casquilho_caminhar = {casquilho_caminharFrames,casquilho_caminharEnds,4,450};
constexpr Frame lagartixa_caminharFrames[] = {fauna_lagartixa_passo_a, fauna_lagartixa_idle, fauna_lagartixa_passo_b, fauna_lagartixa_idle};
constexpr unsigned short lagartixa_caminharEnds[] = {135, 225, 360, 450};
constexpr Clip lagartixa_caminhar = {lagartixa_caminharFrames,lagartixa_caminharEnds,4,450};
constexpr Frame mariposa_vooFrames[] = {fauna_mariposa_asa_alta, fauna_mariposa_asa_media, fauna_mariposa_asa_baixa, fauna_mariposa_asa_media};
constexpr unsigned short mariposa_vooEnds[] = {70, 135, 205, 270};
constexpr Clip mariposa_voo = {mariposa_vooFrames,mariposa_vooEnds,4,270};
constexpr Frame samambaia_ventoFrames[] = {vegetacao_samambaia_00, vegetacao_samambaia_dir, vegetacao_samambaia_00, vegetacao_samambaia_esq};
constexpr unsigned short samambaia_ventoEnds[] = {450, 680, 1080, 1310};
constexpr Clip samambaia_vento = {samambaia_ventoFrames,samambaia_ventoEnds,4,1310};
constexpr Frame grama_ventoFrames[] = {vegetacao_grama_00, vegetacao_grama_dir, vegetacao_grama_00, vegetacao_grama_esq};
constexpr unsigned short grama_ventoEnds[] = {450, 680, 1080, 1310};
constexpr Clip grama_vento = {grama_ventoFrames,grama_ventoEnds,4,1310};
constexpr Frame flor_ventoFrames[] = {vegetacao_flor_00, vegetacao_flor_dir, vegetacao_flor_00, vegetacao_flor_esq};
constexpr unsigned short flor_ventoEnds[] = {450, 680, 1080, 1310};
constexpr Clip flor_vento = {flor_ventoFrames,flor_ventoEnds,4,1310};
constexpr Frame player_idleFrames[] = {Hero_idle_00, Hero_idle_01, Hero_idle_02, Hero_idle_03};
constexpr unsigned short player_idleEnds[] = {220, 440, 660, 880};
constexpr Clip player_idle = {player_idleFrames,player_idleEnds,4,880};
}
