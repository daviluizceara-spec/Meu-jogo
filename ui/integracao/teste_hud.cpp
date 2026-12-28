#include "hud_layout.h"
#include <cassert>
int main(){
 using namespace trav_ui;
 assert(hpCount(5)==5&&hpCount(6)==6&&hpCount(8)==8&&hpCount(99)==8);
 assert(slotFill(4,3)==1&&slotFill(4,4)==0&&slotFill(3.5f,3)==.5f);
 assert(lumeSlot(2).x-lumeSlot(1).x==36);
 assert(!bossWidths(false,16,16,16).visible);
 for(int m=1;m<=16;m++)for(int v=0;v<=m;v++){auto a=bossWidths(true,v,m,m);assert(a.visible&&a.fill>=0&&a.fill<=1080&&a.loss==1080);}
 auto v=bossWidths(true,8,10,16);assert(v.fill==540&&v.loss==675);
}
