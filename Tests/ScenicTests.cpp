#include "Scenic.h"
#include <cassert>
#include <cstdio>

int main(){
 using namespace ND;
 Game g;
 assert(Scenic::period(4.999f)==3&&Scenic::period(5)==0);
 assert(Scenic::period(7.99f)==0&&Scenic::period(8)==1);
 assert(Scenic::period(16.999f)==1&&Scenic::period(17)==2);
 assert(Scenic::period(19.999f)==2&&Scenic::period(20)==3);
 int tested=0;
 for(int i=-80;i<=80;i++){
  g.regionX=int64_t(i)*46116860184273LL;
  g.regionZ=int64_t(i)*-1099511627779LL;
  g.model=12+(i&3);
  for(int s=0;s<Scenic::slots;s++){
   g.cruise=false;g.launchTest=true;
   auto rx=g.regionX,rz=g.regionZ;
   Scenic::visit(g,s);
   assert(g.regionX==rx&&g.regionZ==rz);
   assert(g.cruise&&!g.launchTest&&!g.autoTime&&g.model==12+(i&3));
   assert(Scenic::slot(g)==s&&Scenic::site(g)==s%8);
   const float x=g.x,z=g.z,yaw=g.angle;
   for(int k=1;k<=4;k++){
    g.setTime(Scenic::nextHour(g.hour),false);
    assert(Scenic::slot(g)==(s+k*Scenic::sites)%Scenic::slots);
    assert(g.x==x&&g.z==z&&g.angle==yaw&&!g.autoTime);
   }
   assert(g.onRing==(s%8==7));
   assert(drivable(g.x,g.z,rx,rz));
   ++tested;
  }
 }
 g=Game{};g.x=Scenic::radius;g.z=0;
 assert(Scenic::site(g)==0);
 g.x+=.125f;assert(Scenic::slot(g)==-1);
 g.standstill();assert(Scenic::slot(g)==-1);
 Scenic::visit(g,-1);Scenic::visit(g,32);assert(g.launchTest);
 std::printf("PASS %d visits, %d in-place time changes, 161 provinces, 32 slots, all clock and radius boundaries.\n",tested,tested*4);
}
