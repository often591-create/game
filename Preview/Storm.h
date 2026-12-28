#pragma once
#include "../Source/NeonDrive/RoadSim.h"
#include <cmath>

// Lightning in heavy rain. A strike is two or three flickers within half a
// second. Its thunder follows at the speed of sound.
struct Storm {
 float wait=11,since=99,far=1500;int strikes=0;uint32_t shape=0;
 ND::Rng rng{70707};
 void tick(float dt,float rain){
  since+=dt;
  if(rain<.82f){wait=std::max(wait,5.f);return;}
  wait-=dt;
  if(wait>0)return;
  strikes++;since=0;far=350.f+2400.f*rng.next()*rng.next();shape=uint32_t(rng.next()*1000);
  wait=13.f+34.f*rng.next();
 }
 // Seconds between the light and the sound.
 float delay()const{return far/343.f;}
 float flash()const{
  if(since>.62f)return 0;
  const float second=.11f+.05f*float(shape%3),third=.27f+.08f*float(shape%4);
  auto beat=[&](float at,float power,float fade){return since<at?0.f:power*std::exp(-(since-at)*fade);};
  return std::min(1.f,beat(0,.75f,34.f)+beat(second,1.f,20.f)+beat(third,.40f,11.f))*(1.f-.55f*std::min(1.f,far/2600.f));
 }
};
