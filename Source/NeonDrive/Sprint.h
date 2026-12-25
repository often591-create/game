#pragma once
#include "RoadSim.h"

namespace ND {
struct Sprint {
 float elapsed=0,split=0,finish=0,trap=0;
 bool started=false;
 static constexpr float startZ=-48.f,run=400.f,finishZ=startZ+run;

 // The game owns the physical trajectory. Measure each event between the
 // two samples that bracket it, including a partial tick at the finish.
 void tick(Game& g,float dt,bool gas,bool brake){
  if(!g.launchTest||!(dt>0)||!std::isfinite(dt))return;
  // Keep the timing resolution independent of the display refresh rate.
  int n=int(std::ceil(std::min(dt,60.f)*240.f));
  float h=std::min(dt,60.f)/n;
  for(int i=0;i<n;++i){
   if(finish>0){
    g.step(h,0,false,true,false);
    continue;
   }
   if(gas&&!brake)started=true;
   float before=g.speed;
   double metres=g.trip;
   g.step(h,0,gas,brake,false);
   if(!started)continue;
   constexpr float threshold=100.f/3.6f;
   float crossing=1.f;
   bool done=metres<run&&g.trip>=run;
   if(done)crossing=sat(float((run-metres)/(g.trip-metres)));
   if(split==0&&before<threshold&&g.speed>=threshold){
    float fraction=sat((threshold-before)/(g.speed-before));
    if(fraction<=crossing)split=float(timer+h*fraction);
   }
   timer+=h*crossing;elapsed=float(timer);
   if(done){
    finish=elapsed;
    trap=(before+(g.speed-before)*crossing)*3.6f;
    idle=0;
    continue;
   }
   // A brief stop still counts against the result. An abandoned run
   // returns to the line, with the selected model and time preserved.
   idle=g.speed<.001f?idle+h:0.;
   if(idle>=3.-1.e-6){
    g.standstill();*this=Sprint{};
   }
  }
 }

 // All geometry uses the same local frame as Game::standstill(). Bases
 // and flag poles are outside the driving lanes, with 5 m of clear height.
 void track(Batch& out)const{
  constexpr uint32_t steel=0x19273b,edge=0x466684,night=0x090f20;
  constexpr uint32_t white=0xf7fcff,cyan=0x04eaff,gold=0xffb027;
  constexpr uint32_t green=0x24ff91,red=0xff234a;
  auto part=[&](float x,float y,float z,float w,float h,float d,uint32_t rgb,bool lit=false){
   box(out,x,y,z,w,h,d,rgb,lit?3:4);
  };
  auto arch=[&](float z,uint32_t tint){
   for(int s:{-1,1}){
    float x=s*9.39f;
    part(x,.39f,z,1.18f,.78f,1.86f,steel);
    part(x,.8f,z,1.12f,.115f,1.7f,tint,true);
    part(x,3.38f,z,.79f,5.05f,1.16f,edge);
    part(x,3.36f,z-.595f,.55f,4.98f,.055f,night);
    part(x,3.34f,z-.637f,.16f,4.82f,.048f,tint,true);
    part(s*8.98f,3.22f,z,.063f,4.64f,.48f,tint,true);
    for(int k=0;k<3;k++)
     part(x,1.17f+k*.31f,z-.684f,.63f,.088f,.052f,white);
   }
   part(0,5.66f,z,19.65f,1.26f,1.16f,steel);
   part(0,5.68f,z-.603f,19.38f,1.02f,.063f,night);
   part(0,5.085f,z-.06f,19.54f,.108f,1.28f,tint,true);
   part(0,6.285f,z,19.73f,.104f,1.28f,tint,true);
  };
  arch(startZ,cyan);
  arch(finishZ,finish>0?green:gold);
  // A low illuminated line and five individual starter lamps.
  part(0,.023f,startZ,17.4f,.022f,.22f,cyan,true);
  for(int i=-2;i<=2;i++){
   float x=2.f+i*1.02f;
   part(x,5.67f,startZ-.68f,.85f,.89f,.115f,edge);
   part(x,5.67f,startZ-.77f,.655f,.64f,.10f,started?green:red,true);
  }
  for(int s:{-1,1})for(int k=0;k<4;k++)for(int h:{-1,1}){
   // Pitch the long axis of each box to make inward chevrons.
   box(out,s*(5.57f+k*.96f),5.67f+h*.186f,startZ-.7f,.078f,.142f,.606f,
       k%2?ice:cyan,3,Quarter,s*h*.68f);
  }

  // The mirrored check pattern is visible both on the arch and the road.
  for(int s:{-1,1})for(int col=0;col<15;col++)
   part(s*(2.24f+col*.5f),5.43f+.5f*(col&1),finishZ-.675f,.50f,.5f,.07f,white);
  part(0,.021f,finishZ,17.6f,.023f,1.6f,night);
  for(int i=0;i<22;i++)part(-8.4f+i*.8f,.041f,finishZ+((i&1)?.4f:-.4f),.8f,.015f,.8f,white);
  // Backlit seven-segment 400 above the timing strip.
  for(int i=-1;i<=1;i++){
   float x=i*1.04f;
   for(int s:{-1,1}){
    part(x+.336f,5.68f+s*.21f,finishZ-.69f,.096f,.42f,.07f,white,true);
    if(i!=-1||s>0)part(x-.336f,5.68f+s*.21f,finishZ-.69f,.096f,.42f,.07f,white,true);
    if(i!=-1)part(x,5.68f+s*.421f,finishZ-.69f,.7f,.094f,.07f,white,true);
   }
   if(i==-1)part(x,5.68f,finishZ-.69f,.7f,.1f,.07f,white,true);
  }
  // Leave the cross streets at 48 m and 298 m unobstructed.
  for(float m:{16.f,74.f,100.f,142.f,176.f,200.f,238.f,270.f,325.f,355.f,383.f}){
   for(int s:{-1,1}){
    float x=s*9.52f,z=startZ+m;
    uint32_t tint=m<200?cyan:m<350?white:gold;
    part(x,1.9f,z,.09f,3.8f,.10f,edge);
    part(x-s*.37f,2.94f,z,.67f,1.77f,.067f,night);
    part(x-s*.66f,2.94f,z-.05f,.085f,1.77f,.053f,tint,true);
    part(x-s*.37f,3.64f,z-.05f,.6f,.201f,.05f,tint,true);
    part(x-s*.37f,2.28f,z-.05f,.6f,.15f,.05f,tint);
    part(x,.196f,z,.65f,.392f,.64f,steel);
   }
  }
  for(int s:{-1,1})for(float m:{100.f,200.f,300.f}){
   for(int j=0;j<int(m/100);j++)
    part(s*8.16f,.024f,startZ+m+j*.49f,1.19f,.018f,.245f,white,true);
  }
 }

private:
 double timer=0,idle=0;
};
} // namespace ND
