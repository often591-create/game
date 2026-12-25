#pragma once
#include "RoadSim.h"

namespace ND {
struct Headlights {
 float high=0;
 bool raised=false;

 // Mode 0 follows conditions. Modes 1 and 2 force dipped and main beam.
 void tick(const Game& g,float dt,float daylight,float rain,int mode){
  if(!std::isfinite(dt)||dt<0)return;
  if(mode==1||mode==2){
   raised=mode==2;
   hold=0;
  }else if(!(daylight<(raised?.38f:.24f))||!(rain<(raised?.65f:.42f))||traffic(g)){
   raised=false;
   hold=.60f;
  }else{
   // Continue dipping during the clear-road delay. Only the part of a
   // frame after this delay can contribute to bringing the beam back up.
   float waiting=std::min(hold,dt);
   hold-=waiting;dt-=waiting;
   blend=advance(blend,0,waiting/.16f);
   raised=hold<=0;
  }
  blend=advance(blend,raised?1.f:0.f,dt/(raised?.36f:.16f));
  high=TrafficClock::smooth(blend);
 }

private:
 float blend=0,hold=0;
 bool traffic(const Game& g)const{
  // Use rendered coordinates and yaw so imported tours and bent streets
  // need no special cases. A wider release envelope avoids edge chatter.
  const float s=std::sin(g.angle),c=std::cos(g.angle);
  const float extra=raised?0.f:15.f;
  for(int i=0;i<g.activeCount();i++){
   const auto& car=g.cars[i];
   if(car.type!=0)continue;
   float dx=car.x-g.x,dz=car.z-g.z;
   float ahead=dx*s+dz*c;
   if(ahead<=0||ahead>150.f+extra)continue;
   if(std::abs(dx*c-dz*s)>(raised?9.f:11.f)+.14f*ahead)continue;
   // Negative speed reverses the model relative to the lane tangent.
   float facing=std::cos(car.dir-g.angle)*(car.speed<0?-1.f:1.f);
   if(ahead<=(facing<-.25f?150.f:95.f)+extra)return true;
  }
  return false;
 }
};
}
