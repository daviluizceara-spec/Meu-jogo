#include "npc_animacao.h"
#include <cassert>
#include <iostream>
int main() {
 using namespace ruins_npc;
 for(unsigned t=0;t<=15000;++t) {
  auto i=sample(State::Idle,t), j=sample(State::Idle,t+4000), s=sample(State::Talk,t), r=sample(State::Interact,t);
  assert(i.frame>=0&&i.frame<=1&&i.frame==j.frame&&i.scale_y==j.scale_y);
  assert(i.scale_y>=.997f&&i.scale_y<=1.0031f);
  assert(s.frame>=2&&s.frame<=3&&s.frame==sample(State::Talk,t+1500).frame);
  assert((r.frame==0||r.frame==4||r.frame==5)&&r.finished==(t>=1050));
 }
 std::cout<<"OK — 45003 amostras; ciclo, limites e termino da interacao.\n";
}
