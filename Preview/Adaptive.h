#pragma once
#include <algorithm>
#include <cmath>

namespace ND {
// Keep the HUD's one-second sample independent of quality changes. A fast
// response must not hide the slow frames which triggered it.
struct Adaptive {
 float fps=0,slow=0;

 void reset(){*this=Adaptive{};}
 void sample(float elapsed){
  if(!(elapsed>0)||!std::isfinite(elapsed))return;
  report.add(elapsed);
  if(report.ready(1.)){
   fps=report.rate();
   slow=report.latePercent();
   report={};
  }
 }
 void tick(float elapsed,bool adjust,int& rays,float& scale){
  if(!(elapsed>0)||!std::isfinite(elapsed))return;
  sample(elapsed);
  if(!adjust){restart();return;}

  // Require several heavy frames in the same quarter second. A long
  // single stall (e.g. jumping to a new city) is not sustained GPU load.
  fast.add(elapsed);
  steady.add(elapsed);
  if(fast.ready(.25)&&fast.frames>=3){
   if(fast.rate()<50.f&&fast.heavy>=3){
    reduce(rays,scale,.12f);
    restart();
    return;
   }
   fast={};
  }
  if(!steady.ready(1.))return;
  const float rate=steady.rate(),late=steady.latePercent();
  // At 60 Hz even sub-millisecond jitter can move half the frames over
  // 17.2 ms. Use lateness to accelerate an actual deficit, not on its own.
  const bool pressure=rate<59.5f;
  const bool sustained=steady.over>=2&&(rate<57.f||late>35.f);
  const bool clear=rate>=59.8f&&late<21.f;
  weak=pressure?weak+1:0;
  good=clear?good+1:0;
  steady={};
  if(pressure&&(sustained||weak>=2)){
   reduce(rays,scale,.06f);
   restart();
  }else if(good>=5){
   // Restore pixel detail first. A disabled RT mode stays disabled.
   if(scale<1.f)scale=std::min(1.f,scale+.05f);
   else if(rays==1)rays=2;
   restart();
  }
 }

private:
 struct Window {
  double seconds=0;
  int frames=0,late=0,over=0,heavy=0;
  void add(float dt){
   seconds+=dt;
   ++frames;
   late+=dt>.0172f;
   over+=dt>1.f/59.5f;
   heavy+=dt>.020f;
  }
  bool ready(double span)const{return seconds+1.e-6>=span;}
  float rate()const{return float(frames/seconds);}
  float latePercent()const{return 100.f*late/frames;}
 };
 Window report,fast,steady;
 int weak=0,good=0;
 void restart(){
  fast={};steady={};
  weak=good=0;
 }
 static void reduce(int& rays,float& scale,float amount){
  if(rays>1)rays=1;
  else scale=std::max(.6f,scale-amount);
 }
};
} // namespace ND
