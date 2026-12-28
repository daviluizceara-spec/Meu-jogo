#include "ui_font.h"
#include <cassert>
#include <iostream>
#include <vector>
int main(int argc,char **argv){
 using trav_ui::Font;
 const char *root=argc>1?argv[1]:"fontes";
 for(auto f:{"titulo","cabecalho","menu","dialogo","pequeno","rotulo"}){
  Font font;std::string p=std::string(root)+"/"+f+".trf";assert(font.load(p.c_str()));
  for(auto c:{0x00e1,0x00e3,0x00e7,0x00f3,0x00ea,0x00fa,0x2026})assert(font.find(c)->cp==unsigned(c));
  assert(font.measure("A Travessia")>0);
  assert(font.measure("çãíóú")>0);
  assert(font.measure("a\nbbb")==font.measure("bbb"));
  std::vector<uint32_t> canvas(800*240+2,0xff101820);canvas.front()=0xdeadbeef;canvas.back()=0xdeadbeef;
  font.draw(canvas.data()+1,800,240,800,-10,20,"Ruínas do Silêncio — opção",0xe7d5b3);
  font.draw(canvas.data()+1,800,240,800,740,235,"Éçã",0xe7d5b3);
  font.draw(canvas.data()+1,800,240,800,10,130,"Missão concluída…",0xe7d5b3);
  assert(canvas.front()==0xdeadbeef&&canvas.back()==0xdeadbeef);
  bool visible=false;for(size_t i=1;i+1<canvas.size();++i)visible|=canvas[i]!=0xff101820;assert(visible);
  std::cout<<f<<": UTF-8, desenho, medição e clipping OK\n";
 }
}
