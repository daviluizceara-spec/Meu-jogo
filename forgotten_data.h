#pragma once
// Generated from the V2 manifest and timeline.
namespace Forgotten {
enum Image {img_fase1_dormant=0, img_fase1_rise=1, img_fase1_idle_00=2, img_fase1_idle_01=3, img_fase1_walk_00=4, img_fase1_walk_01=5, img_fase1_walk_02=6, img_fase1_walk_03=7, img_fase1_lunge_windup=8, img_fase1_lunge_strike=9, img_fase1_vertical_windup=10, img_fase1_vertical_strike=11, img_fase1_arc_windup=12, img_fase1_arc_strike=13, img_fase1_recovery=14, img_fase1_hurt=15, img_fase2_transform_00=16, img_fase2_transform_01=17, img_fase2_idle_00=18, img_fase2_idle_01=19, img_fase2_walk_00=20, img_fase2_walk_01=21, img_fase2_walk_02=22, img_fase2_walk_03=23, img_fase2_roots_windup=24, img_fase2_roots_strike=25, img_fase2_projectile_windup=26, img_fase2_projectile_cast=27, img_fase2_area_windup=28, img_fase2_area_strike=29, img_fase2_defeat_00=30, img_fase2_defeat_01=31, img_fase1_rise_mid=32, img_fase1_walk_mid=33, img_fase1_lunge_mid=34, img_fase1_lunge_follow=35, img_fase1_vertical_mid=36, img_fase1_vertical_follow=37, img_fase1_arc_mid=38, img_fase1_arc_follow=39, img_fase2_transform_mid=40, img_fase2_hurt=41, img_fase2_hurt_recovery=42, img_fase2_roots_mid=43, img_fase2_roots_follow=44, img_fase2_projectile_mid=45, img_fase2_area_mid=46, img_fase2_defeat_mid=47, img_fundo=48, img_estrutura=49, img_piso_e_moldura=50, img_flow_00=51, img_flow_01=52, img_flow_02=53, img_flow_03=54, img_flow_04=55, img_flow_05=56, img_flow_06=57, img_flow_07=58, img_arco=59, img_impacto=60, img_fragmentos=61, img_raiz_vertical=62, img_projetil=63, img_projetil_rastro=64, img_raizes_area=65, img_nucleo_da_nascente=66, Images};
struct Clip { int frames[6], ends[6], n, active, recover; bool loop; };
constexpr Clip entrada{{0,32,1,2},{180,216,288,360},4,0,360,false};
constexpr Clip fase1_idle{{2,3},{50,101},2,0,101,true};
constexpr Clip fase1_walk{{4,33,5,6,33,7},{17,22,42,59,64,84},6,0,84,true};
constexpr Clip investida{{8,34,9,35,14,2},{50,62,91,106,133,155},6,62,91,false};
constexpr Clip vertical{{10,36,11,37,14,2},{65,78,96,110,143,163},6,78,96,false};
constexpr Clip arco{{12,38,13,39,14,2},{46,58,77,91,119,133},6,58,77,false};
constexpr Clip fase1_hurt{{15,14},{13,25},2,0,25,false};
constexpr Clip transicao{{16,40,17,18},{60,84,162,222},4,0,222,false};
constexpr Clip fase2_idle{{18,19},{38,77},2,0,77,true};
constexpr Clip fase2_walk{{20,21,22,23},{16,31,47,62},4,0,62,true};
constexpr Clip raiz{{24,43,25,44,18},{52,66,88,125,140},5,66,88,false};
constexpr Clip projetil{{26,45,27,19,18},{49,62,80,113,131},5,62,80,false};
constexpr Clip area{{28,46,29,19,18},{84,102,124,174,196},5,102,124,false};
constexpr Clip derrota{{30,47,31},{60,90,222},3,0,222,false};
constexpr Clip fase2_hurt{{41,42,18},{12,24,34},3,0,34,false};
constexpr int entryEnd=960;
constexpr int entry0=0;
constexpr int entry1=0;
constexpr int entry2=0;
constexpr int entry3=96;
constexpr int entry4=264;
constexpr int entry5=324;
constexpr int entry6=396;
constexpr int entry7=480;
constexpr int entry8=564;
constexpr int entry9=756;
constexpr int entry10=960;
constexpr int phase_changeEnd=264;
constexpr int phase_change0=0;
constexpr int phase_change1=72;
constexpr int phase_change2=72;
constexpr int phase_change3=120;
constexpr int phase_change4=264;
constexpr int victoryEnd=396;
constexpr int victory0=0;
constexpr int victory1=90;
constexpr int victory2=228;
constexpr int victory3=228;
constexpr int victory4=396;
struct Water {int x,y,w,h,offset,opacity;};
constexpr Water falls[]={
{475,100,150,470,0,72},
{783,322,105,310,26,77},
{1242,48,145,345,51,69},
{505,526,110,208,12,56},
{1165,391,138,280,63,59},
};
constexpr int flowTicks=13;
enum SoundId {snd_sino,snd_aviso_polearm,snd_corte_arco,snd_impacto_pedra,snd_raizes,snd_projetil,snd_golpe_area,snd_colapso,snd_cristal, Sounds};
}
