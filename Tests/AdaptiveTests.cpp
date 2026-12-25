// g++ -std=c++17 -O2 -IPreview Tests/AdaptiveTests.cpp -o AdaptiveTests
#include "../Preview/Adaptive.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
void closeEnough(float a,float b){assert(std::abs(a-b)<.0001f);}

// Frozen behaviour of the 0.9 one-second controller for paired traces.
struct Old {
 float accum=0,scale=1;
 int rays=2,frames=0,late=0,good=0;
 void sample(float dt){
  accum+=dt;++frames;late+=dt>.0172f;
  if(accum<1)return;
  float fps=frames/accum,slow=100.f*late/frames;
  if(fps<59.5f||slow>35){
   good=0;
   if(rays>1)rays=1;
   else scale=std::max(.6f,scale-(fps<50?.12f:.06f));
  }else if(fps>=59.8f&&slow<21&&++good>=5){
   good=0;
   if(scale<.99f)scale=std::min(1.f,scale+.05f);
   else if(rays)rays=2;
  }
  frames=late=0;accum=0;
 }
};
struct Replay {
 ND::Adaptive control;
 Old old;
 float scale=1;
 int rays=2;
 void feed(int n,float dt,bool adjust=true){
  for(int i=0;i<n;i++){
   old.sample(dt);
   control.tick(dt,adjust,rays,scale);
   assert(scale>=.6f&&scale<=1.f);
   assert(std::isfinite(control.fps+control.slow));
  }
 }
};

void sustained(){
 Replay r;
 int priorFirst=0,priorFloor=0,first=0,floor=0;
 for(int i=1;i<=184;i++){
  r.feed(1,1.f/30);
  if(!priorFirst&&r.old.rays==1)priorFirst=i;
  if(!priorFloor&&r.old.scale==.6f)priorFloor=i;
  if(!first&&r.rays==1)first=i;
  if(!floor&&r.scale==.6f)floor=i;
  if(i==7)assert(r.rays==2);
  if(i==8)assert(r.rays==1&&r.scale==1);
  if(i==16)closeEnough(r.scale,.88f);
  if(i==30){
   closeEnough(r.control.fps,30);closeEnough(r.control.slow,100);
   closeEnough(r.scale,.76f); // no second downgrade from the HUD update
  }
  assert(r.rays>=1);
 }
 assert(first==8&&floor==40&&priorFirst>=30&&priorFloor>=150);
 std::printf("30 Hz, first RT reduction %.3f -> %.3fs, scale floor %.3f -> %.3fs\n",
   priorFirst/30.,first/30.,priorFloor/30.,floor/30.);
 r.feed(5*60,1.f/60);closeEnough(r.scale,.65f);
 r.feed(35*60,1.f/60);assert(r.scale==1&&r.rays==1);
 r.feed(5*60,1.f/60);assert(r.scale==1&&r.rays==2);
 Replay f;
 f.feed(12,1.f/48);assert(f.rays==1&&f.scale==1);
 f.feed(12,1.f/48);closeEnough(f.scale,.88f);
}

void uneven(){
 Replay r;
 for(int i=0;i<300;i++){
  r.feed(1,1.f/60-.0008f);
  r.feed(1,1.f/60+.0008f);
 }
 closeEnough(r.control.fps,60);closeEnough(r.control.slow,50);
 assert(r.rays==2&&r.scale==1&&r.old.rays==1&&r.old.scale<1);
 std::printf("60 Hz +/- 0.8 ms, old RT%d %.0f%%, new RT%d %.0f%%\n",
  r.old.rays,r.old.scale*100,r.rays,r.scale*100);
 // Long map jumps, singly, are insufficient evidence to lower quality.
 for(float pause:{.12f,.4f,1.4f}){
  r.feed(1,pause);r.feed(180,1.f/60);
  assert(r.scale==1&&r.rays==2);
 }
 Replay m;
 m.feed(59,1.f/59);assert(m.rays==2);
 m.feed(60,1.f/60);m.feed(59,1.f/59);assert(m.rays==2);
 m.feed(59,1.f/59);assert(m.rays==1&&m.scale==1);
 m.feed(55,1.f/55);closeEnough(m.scale,.94f);
 // A missed refresh every second is a persistent deficit, even though
 // there is only one long frame in each measurement.
 Replay v;
 v.feed(58,1.f/60);v.feed(1,1.f/30);assert(v.rays==2);
 v.feed(58,1.f/60);v.feed(1,1.f/30);assert(v.rays==1);
}

void consecutive(){
 Replay r;
 r.rays=r.old.rays=1;
 r.feed(4*64,1.f/64);
 r.feed(10*60,1.f/59.7f);
 r.feed(64,1.f/64);
 std::printf("4 good + 10 neutral + 1 good windows, old RT%d, new RT%d\n",r.old.rays,r.rays);
 assert(r.old.rays==2&&r.rays==1);
 r.feed(4*64-1,1.f/64);assert(r.rays==1);
 r.feed(1,1.f/64);assert(r.rays==2);
}

void manual(){
 Replay r;
 r.feed(7,1.f/30);
 r.feed(150,1.f/30,false);
 assert(r.rays==2&&r.scale==1);closeEnough(r.control.fps,30);
 r.feed(1,1.f/30);assert(r.rays==2);
 r.control.reset();assert(!r.control.fps&&!r.control.slow);
 r.feed(7,1.f/30);assert(r.rays==2);
 r.control.reset();
 r.rays=0;r.scale=.8f;
 r.feed(600,1.f/60,false);assert(r.rays==0&&r.scale==.8f);
 r.feed(30,1.f/30);assert(r.rays==0&&r.scale==.6f);
 r.feed(60*60,1.f/60);assert(r.rays==0&&r.scale==1);
 r.control.reset();
 for(float dt:{-1.f,0.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
  r.control.tick(dt,true,r.rays,r.scale);
 assert(!r.control.fps&&!r.control.slow&&r.rays==0&&r.scale==1);
 r.feed(90,1.f/90);closeEnough(r.control.fps,90);closeEnough(r.control.slow,0);
}
}
int main(){
 sustained();uneven();consecutive();manual();
 std::puts("Adaptive timing and quality traces passed.");
}
