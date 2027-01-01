#pragma once
#include <algorithm>
#include <cmath>

namespace ND {
// One gearbox for the sound, the display and, in manual mode, the drive.
// Automatic mode never touches the speed, so records stay comparable.
struct Gearbox {
 static constexpr float top[16]={600,245,278,255,340,310,295,315,270,210,430,390,219,250,296,310};
 static constexpr float redline[16]={9200,6650,7300,7850,8200,6800,7000,6900,6200,5400,9000,8800,7500,7000,9000,8500};
 // Speed at the red line of every gear, as a share of the top speed.
 static constexpr float common[8]={.18f,.29f,.43f,.59f,.76f,1.f};
 static constexpr float box[4][8]={
  {.256f,.449f,.651f,.805f,.94f,1.12f},
  {.248f,.392f,.61f,.754f,.919f,1.04f,1.28f,1.62f},
  {.268f,.451f,.564f,.694f,.819f,.93f,1.018f},
  {.278f,.41f,.541f,.685f,.817f,.936f,1.027f}};
 int car=-1,gear=1;
 bool manual=false,limiter=false;
 float since=9,rev=0,flame=0,kick=0,coast=9;
 // Counters, so that a reader on another thread cannot miss an event.
 int ups=0,downs=0,refused=0;

 int count()const{return car<12?6:car==12?6:car==13?8:7;}
 float limit(int g)const{return (car<12?common[g-1]:box[car-12][g-1])*top[car]/3.6f;}
 // Torque is cut for this long. The MX-5 has a clutch pedal, the others not.
 float cut()const{return car==12?.17f:car==13?.11f:.075f;}
 float rpm()const{return car<0?850.f:850.f+(redline[car]-850.f)*rev;}
 void select(int id,float speed){
  car=std::clamp(id,0,15);gear=1;since=9;flame=kick=0;
  while(gear<count()&&speed>limit(gear))gear++;
  rev=std::min(1.f,speed/limit(gear));
 }
 void change(int step){
  gear+=step;since=0;(step>0?ups:downs)++;
  if(rev>(step>0?.72f:.50f))flame=step>0?.095f:.075f;
  kick=float(step)*std::min(1.f,.35f+rev);
 }
 // A driver's request. Never lets the engine be dragged past its red line.
 bool request(int step,float speed){
  if(!manual||car<0||since<cut()*.7f)return false;
  const int next=gear+step;
  if(next<1||next>count()||(step<0&&std::abs(speed)>limit(next)*1.03f)){refused++;return false;}
  change(step);return true;
 }
 void tick(int id,float dt,float speed,bool gas){
  const float v=std::abs(speed);
  if(id!=car)select(id,v);
  since+=dt;flame=std::max(0.f,flame-dt);
  coast=gas?0.f:coast+dt;
  if(manual){
   if(v<.8f&&gear>1){gear=1;since=0;}
  }else if(since>.285f){
   if(gear<count()&&v>limit(gear)*(coast<1.3f?.965f:.78f))change(1);
   else if(gear>1&&v<limit(gear-1)*(gas?.76f:.62f))change(-1);
  }
  const float share=v/limit(gear);
  limiter=manual&&gas&&share>.985f&&gear<count();
  // Revs drop as the clutch opens. A downshift is met with a blip.
  float target=std::min(1.f,share+(gas?.03f:0.f));
  if(since<.13f&&downs&&target>rev)target=std::min(1.04f,target+.07f);
  rev+=(target-rev)*(1.f-std::exp(-dt*(since<.22f?25.f:15.f)));
 }
 // Manual mode only: what the chosen gear makes of this step's speed change.
 float drive(float before,float after,float dt,bool gas)const{
  if(!manual||car<0||after<=0)return after;
  const float most=limit(gear);
  if(after>before){
   const float share=after/most;
   float pull=gear==1?1.f:.34f+.66f*std::clamp((share-.22f)/.40f,0.f,1.f);
   if(since<cut())pull=0;
   after=before+(after-before)*pull;
   if(before<=most)after=std::min(after,most);
  }
  // Too fast for this gear: the engine holds the car back.
  if(after>most)after=std::max(most,std::min(after,before)-17.f*dt);
  else if(!gas&&since<.9f&&after/most>.55f)after=std::max(0.f,after-4.f*dt);
  return after;
 }
};
}
