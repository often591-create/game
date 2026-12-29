#pragma once
#include <algorithm>
#include <cmath>

// Close overtakes in the free drive. Every pass adds to a pending score and
// raises the multiplier. The score is banked when nothing follows in time.
// Hitting things adds to it too: what a crash costs is speed, and the car if
// damage is on. Counters let the display notice events between frames.
namespace ND {
struct NearMiss {
 static constexpr float window=5.f;
 static constexpr int top=8;
 enum Grade {None,Pass,Close,Razor,Drift,Smash,Bump,Boom};
 float pending=0,left=0,gain=0,settled=0;
 int chain=0,passes=0,ends=0,grade=None;
 int multiplier()const{return std::min(top,std::max(1,chain));}
 // side: metres between centre lines. closing, speed: metres per second.
 static Grade rate(float side){return side<2.8f?Razor:side<3.5f?Close:side<4.9f?Pass:None;}
 void pass(float side,float closing,float speed,bool oncoming){
  const Grade g=rate(side);
  if(g==None||closing<4.f||speed<14.f)return;
  static constexpr float base[]={0,50,120,250};
  chain++;grade=g;passes++;
  const float pace=std::min(2.5f,std::max(.5f,speed*3.6f/120.f));
  gain=std::round(base[g]*pace*(oncoming?1.5f:1.f)*multiplier()/10.f)*10.f;
  pending+=gain;left=window;
 }
 // A finished drift joins the same chain.
 void slide(float score){
  if(score<30.f)return;
  chain++;grade=Drift;passes++;
  gain=std::round(score*multiplier()/10.f)*10.f;
  pending+=gain;left=window;
 }
 void tick(float dt){
  if(chain==0)return;
  left-=dt;
  if(left<=0)end(pending);
 }
 // Points for something hit or shot. They keep the chain open and are
 // multiplied by it, but only passes, drifts and cars make it longer.
 void bonus(Grade g,float points){
  if(points<5.f)return;
  chain=std::max(1,chain);passes++;grade=g;gain=std::round(points*multiplier()/10.f)*10.f;pending+=gain;left=window;
 }
 void boom(float points){chain++;bonus(Boom,points);}
 // Another car sent rolling: the harder, the more.
 void smash(float closing){
  if(closing<5.f)return;
  chain++;passes++;grade=Smash;
  gain=std::round(std::min(400.f,closing*12.f)*multiplier()/10.f)*10.f;
  pending+=gain;left=window;
 }
private:
 void end(float score){settled=score;ends++;pending=left=0;chain=0;}
};
}
