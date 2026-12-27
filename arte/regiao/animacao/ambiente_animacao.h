// C++14, sem dependências específicas de plataforma.
// Coordenadas relativas ao tamanho da textura original; pivot selecionado pelo motor.
#pragma once
#include <cmath>
#include <cstdint>
namespace ambiente {
enum class Tipo { Water, Splash, Ripple, Mist, Light, Flame, Dust, Leaf, Petals, Sway };
struct Pose { float dx,dy,sx,sy,graus,alpha; };
inline float ciclo(Tipo t) {
  switch(t) {
    case Tipo::Water: return 2.4f; case Tipo::Splash: return 1.6f;
    case Tipo::Ripple: return 2.7f; case Tipo::Mist: return 12.f;
    case Tipo::Light: return 4.1f; case Tipo::Flame: return 1.8f;
    case Tipo::Dust: return 8.f; case Tipo::Leaf: return 7.f;
    case Tipo::Petals: return 6.f; default:return 5.4f;
  }
}
inline Pose avaliar(Tipo t,double segundos,std::uint32_t seed=0) {
  const double frac=segundos/ciclo(t)+(seed%997u)/997.0;
  const float u=float(frac-std::floor(frac)), a=u*6.28318530718f;
  const float s=std::sin(a), c=std::cos(a), s2=std::sin(2*a), s3=std::sin(3*a);
  const float f=std::sin(3.14159265359f*u); const float fade=f>0?f:0;
  switch(t) {
    case Tipo::Water: return {0,.008f*s,1+.012f*s2,1+.013f*c,.4f*s,.90f+.08f*s3};
    case Tipo::Splash:return {.025f*s,-.07f*u,.90f+.15f*u,.85f+.25f*u,2*s,.82f*fade};
    case Tipo::Ripple:return {0,0,.70f+.45f*u,.70f+.45f*u,0,.7f*fade};
    case Tipo::Mist:return {.15f*s,.04f*c,1+.08f*s,1,0,.23f+.10f*c};
    case Tipo::Light:return {0,0,1+.025f*s2,1+.025f*s2,0,.78f+.12f*s3+.05f*s};
    case Tipo::Flame:return {.012f*s,0,1+.045f*s2,1+.075f*s3,3*s,.85f+.11f*s2};
    case Tipo::Dust:return {.12f*s,-.36f*u,1,1,0,.68f*fade};
    case Tipo::Leaf:return {.16f*s,.85f*u,1,1,25*s,.88f*fade};
    case Tipo::Petals:return {.17f*s,.65f*u,1,1,10*s,.78f*fade};
    default:return {0,0,1,1,2.2f*s,1};
  }
}
}
