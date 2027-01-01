#pragma once
// 給接手的 AI：先到 https://github.com/often591-create/game 的 work/next 分支讀 CLAUDE.md 和 HANDOFF.md，
// 每個檔案在做什麼看 docs/FILES.md。做完一版要更新這兩份。
#include "NearMiss.h"
#include "World.h"
#include <vector>
#include <queue>
#include <functional>
#include <array>
#include "Bends.h"
#include "Wild.h"
#include "Gearbox.h"
#include "Chassis.h"
#include "TrafficClock.h"

namespace ND {
// Distances are metres, speed is signed m/s, clockwise from +Z. The display
// receives absolute coordinates; sub-millimetre integration survives 50 km.
constexpr float RoadPi=3.141592653589793f,Quarter=RoadPi*.5f;
inline float rad(float a){return std::remainder(a,2.f*RoadPi);}
inline float advance(float a,float b,float d){return a+sat(b-a,-d,d);}
inline bool inWorld(float X,float Z){return X>=-50000.f&&X<50000.f&&Z>=-50000.f&&Z<50000.f;}
// A dent, in the frame of the car: where the outline was touched, the way it
// was pushed in, how deep, and how broad the thing was that hit it.
struct Dent {float x=0,z=0,nx=0,nz=0,deep=0,wide=1,y=.6f,tall=1.5f;};
// What was hit: how heavy, how broad to either side, and where up the car it
// reaches. Kilograms and metres. Whatever is built on ground does not move.
struct Thing {float mass=1e9f,wide=1.25f,y=.6f,tall=1.5f;};
static constexpr float CarMass=1400.f;
static constexpr Thing Bumper{CarMass,.92f,.56f,.62f},LampPost{190.f,.13f,.60f,2.f},Corner{1e9f,.55f,.6f,1.6f};
// The work that is left to the bodywork when it meets something at a speed.
// Two that can move share it; a light thing is only pushed out of the way.
inline float crushWork(float closing,const Thing& t){
 const float m=t.mass>1e6f?CarMass:CarMass*t.mass/(CarMass+t.mass);return .5f*m*closing*closing*(t.mass>1e6f?1.f:t.mass>500.f?.5f:.85f);
}
// How far sheet metal gives for it. The same work on a narrow strip goes deeper.
// 780 kN per metre of depth and width is what barrier tests of cars come to.
// What it costs of the hundred points of the car. A wall at 100 km/h takes a
// quarter; no single crash takes more than half.
inline float toll(float work){return std::min(45.f,24.f*std::pow(work/540e3f,.75f));}
inline float crushDepth(float work,float wide,bool side){return std::sqrt(work/((side?430e3f:780e3f)*std::max(.05f,wide)));}
// A round through the skin: where it came from, in the frame of the car.
struct Hole {float x=0,y=0,z=0,dx=0,dy=0,dz=0;};
struct Entity {
 float x=0,z=0,dir=0,speed=0,hp=0;
 int type=3;
 float lane=0,target=0,desired=0,pace=0,previous=0;
 float untilTurn=0,turnLeft=0;
 bool crossing=false,braking=false;
 // Hit by the player: velocity, wobble around its own heading and the time
 // until the driver carries on.
 float kx=0,kz=0,spin=0,wreck=0,home=0;
 // Extra braking when the player stops short in front.
 float urgent=0;
 // In the real city: height, slope, and the place on its road.
 float y=0,grade=0,along=0;int edge=-1;bool back=false;
 // Rounds taken. From 50 on it is a burning wreck.
 float harm=0;
 // Thrown up by a rocket: height, speed upwards, and the roll it is in.
 float air=0,rise=0,flip=0,turn=0;
 std::array<Dent,3> marks{};int marked=0;
 std::array<Hole,14> holes{};int pierced=0;
};
struct Spark { float x,y,z,vx,vy,vz,life;uint32_t tint; };
// Arcade handling settings. Speed in m/s, acceleration and braking in m/s².
// Steering scales both lateral grip and response to the driver's input.
struct DriveProfile {
 float boostedTop,top,boostAccel,accel,braking,steering;
 // The road cars use tyre-limited launches and a power-limited
 // high-speed range. Grip, steering and drag are game tuning parameters.
 float zero100=0,drag=0;
 bool production()const{return zero100>0;}
 float throttle(float v,float seconds,float steer)const{
  // Rear-wheel longitudinal grip is shared with lateral tyre forces.
  // accel gives the straight-ahead rear traction limit at launch.
  const double ref=100./3.6;
  const double lateral=std::min(1.f,std::abs(steer))*.62*steering;
  double dt=seconds*std::sqrt(std::max(.15,1.-lateral*lateral));
  if(v<0){
   double back=std::min(dt,-double(v)/braking);
   v=float(v+braking*back);dt-=back;
   if(dt<=0)return v;
  }
  if(v>=top)return top;
  // Integrate a linearly decreasing launch force. Inverting the speed
  // curve on every input allows braking and throttle changes mid-launch.
  const double taper=accel*zero100/ref-1.;
  double speed=v;
  if(speed<ref){
   const double a=1.+taper;
   double u=(2.*speed/ref)/(a+std::sqrt(a*a-4.*taper*speed/ref));
   double used=std::min(dt,(1.-u)*zero100);
   u+=used/zero100;
   speed=ref*u*(1.+taper*(1.-u));dt-=used;
   if(speed<ref-.0003)return float(speed);
   speed=ref;
  }
  // Match the tractive force at 100 km/h and subtract rising drag.
  // d(v²)/dt = 2 * net power per unit mass.
  const double ratio=(speed-ref)/(top-ref);
  const double power=ref*ref*(1.-taper)/zero100;
  const double net=power*(1.-drag*ratio*ratio*ratio);
  return std::min(top,float(std::sqrt(speed*speed+2.*dt*net)));
 }
};
constexpr DriveProfile driveProfiles[]={
 // Boost top   Cruise top   Boost   Base    Stop  Steering
 {154.f,       141.f,        19.f,   9.f,   35.f, 1.f},    // 鯤鵬 in the neon world; out in the real one: see profile()
 {245.f/3.6f,  220.f/3.6f,  8.6f,   4.6f,  27.f, 1.12f},  // Turbo hatch
 {278.f/3.6f,  250.f/3.6f,  10.9f,  6.7f,  31.f, 1.08f},  // Rally sedan
 {255.f/3.6f,  230.f/3.6f,  9.3f,   5.1f,  29.f, 1.18f},  // Roadster
 {340.f/3.6f,  304.f/3.6f,  13.7f,  7.3f,  32.f, 1.04f},  // Turbo coupe
 {310.f/3.6f,  282.f/3.6f,  11.8f,  6.1f,  28.f, .88f},   // Grand tourer
 {295.f/3.6f,  266.f/3.6f,  11.3f,  6.4f,  30.f, .95f},   // Race wagon
 {315.f/3.6f,  286.f/3.6f,  12.9f,  7.f,   26.f, .82f},   // Muscle
 {270.f/3.6f,  241.f/3.6f,  9.7f,   5.5f,  24.f, .74f},   // SUV
 {210.f/3.6f,  188.f/3.6f,  7.5f,   3.8f,  22.f, .66f},   // Pickup
 {430.f/3.6f,  386.f/3.6f,  17.2f,  8.4f,  36.f, 1.02f},  // V10 hypercar
 {390.f/3.6f,  356.f/3.6f,  16.4f,  8.2f,  38.f, 1.15f},  // V12 endurance
 // The last two columns give 0-100 km/h seconds and aerodynamic drag tune.
 {219.f/3.6f,219.f/3.6f,0, 5.15f, 9.65f,1.13f,6.5f,.89f}, // MX-5 ND 2.0 manual
 {250.f/3.6f,250.f/3.6f,0, 7.58f,10.50f,1.01f,4.3f,.58f}, // GR Supra 3.0 8AT
 {296.f/3.6f,296.f/3.6f,0,10.25f,12.65f,1.17f,3.2f,.88f}, // 992 GT3 RS
 {310.f/3.6f,310.f/3.6f,0,10.85f,12.10f,1.09f,3.0f,.87f}  // Huracan STO
};
}
#include "Guide.h"
namespace ND {
// Fast forward: never so fast that the next two and a half seconds lead off
// the map that is loaded, and never slower than usual.
inline float hurry(float asked,float room,float pace){return sat(room/(2.5f*std::max(1.f,pace)),1.f,asked);}
struct Game {
 // A real constructor: GCC 13 fails internally when it builds a record of
 // this size as a temporary from its default member values alone.
 Game(){}
 int model=0;
 // Parts fitted in the garage, 0 to 3 each. They have to be felt from the first
 // step on. The drag strip does without, so its times stay comparable.
 struct Parts {int engine=0,tyres=0,brakes=0,chassis=0;
  float power()const{return 1.f+.17f*engine;} float reach()const{return 1.f+.06f*engine;}
  float grip()const{return 1.f+.10f*tyres;} float stop()const{return 1.f+.20f*brakes;} float answer()const{return 1.f+.20f*chassis;}
 } parts;
 bool launchTest=false;
 const DriveProfile& profile()const{
  // With room to run and its fans on, the three-way car does 600 km/h.
  static constexpr DriveProfile open{600.f/3.6f,150.f,20.f,10.f,36.f,1.f};if(model==0&&real())return open;
  return driveProfiles[model>=0&&model<int(sizeof(driveProfiles)/sizeof(*driveProfiles))?model:0];
 }
 float x=2,z=0,angle=0,vx=0,speed=110.f/3.6f,meters=0;
 float health=100,boost=100,clock=0,cooldown=0,flash=0,inv=0,laser=0,pulse=0;
 float aimX=0,aimZ=0,aimY=0,warning=0,enemyX=0,enemyZ=0,impactX=0,impactZ=0;
 // Drawn posture only, written by CarMotion: extra yaw, roll, pitch, front
 // wheel lock and the camera heading, the yaws being relative to angle.
 float slip=0,lean=0,dive=0,wheels=0,look=0;
 Gearbox gearbox;
 // Free steering: the car goes where it is driven instead of keeping a lane.
 // `loose` is set by the caller. `heading` is the true direction on the map,
 // which differs from `angle` on roads that are drawn curved.
 bool loose=false,rolling=false,scraping=false;
 Chassis body;
 float heading=0,driftTime=0,driftScore=0,driftGap=0,impact=0;
 int impacts=0,faults=0;
 float impactPower=0;
 int kills=0,turn=0;
 float junction=-1;
 bool onRing=false,cruise=true,over=false,won=false,boosting=false;
 static constexpr int Count=96;
 int slots=0;
 float hour=8.f,resizeIn=0;
 bool autoTime=true;
 double phase=8,day=8;
 NearMiss nearMiss;
 int buckets[256],links[Count];
 int trafficLevel=1,passCount=0;
 int64_t regionX=0,regionZ=0;
 uint32_t frame=0;
 Entity cars[Count]{};Spark sparks[144]{};uint32_t head=0;
 Rng rng{33487};
 float track=0,offset=0,steerTime=0,brakeTime=0;
 bool parked=false,locked=false;
 int intent=0;
 float arc=0,radius=0,centerX=0,centerZ=0,entry=0;
 double sx=0,sz=0,trip=0;
 float exitX=0,exitZ=0;
 bool leftOpen=false,rightOpen=false,through=true;
 float distanceToCrossing=0;
 float checkAfter=0;
 // Keep one 100 km coordinate frame for rendering and physics. The integer
 // indices preserve the trip across seams without accumulating float error.
 bool real()const{return Real::here(regionX,regionZ);}
 void rebase(){
  x=float(sx);z=float(sz);
  if(real())return;
  if(inWorld(x,z))return;
  int64_t rx=int64_t(std::floor((double(x)+50000.)/100000.));
  int64_t rz=int64_t(std::floor((double(z)+50000.)/100000.));
  regionX=int64_t(uint64_t(regionX)+uint64_t(rx));
  regionZ=int64_t(uint64_t(regionZ)+uint64_t(rz));
  float dx=float(rx)*100000.f,dz=float(rz)*100000.f;
  sx-=dx;sz-=dz;x=float(sx);z=float(sz);
  centerX-=dx;centerZ-=dz;exitX-=dx;exitZ-=dz;
  aimX-=dx;aimZ-=dz;impactX-=dx;impactZ-=dz;enemyX-=dx;enemyZ-=dz;
  for(auto& e:cars){e.x-=dx;e.z-=dz;}
  for(auto& p:sparks){p.x-=dx;p.z-=dz;}
  for(auto& q:shards){q.x-=dx;q.z-=dz;}for(auto& r:rockets){r.x-=dx;r.z-=dz;}for(auto& f:fires){f.x-=dx;f.z-=dz;}for(auto& q:scars){q.x-=dx;q.z-=dz;}
  bumpX-=dx;bumpZ-=dz;
 }
 int activeCount()const{return slots;}
 // The street that traffic is placed on. Half way round a corner this is
 // already the exit street: the body heading points at no road at all, and
 // cars placed along it used to land in the oncoming lanes.
 struct Way {float track,offset;};
 Way way()const{
  if(radius<=0)return {track,offset};
  const float h=rad(std::round((entry+turn*Quarter)/Quarter)*Quarter);
  return {h,(x-exitX)*std::cos(h)-(z-exitZ)*std::sin(h)};
 }
 int targetCars()const{return launchTest?0:TrafficClock::demand(trafficLevel,hour,x,z,regionX,regionZ);}
 int queuedCount()const{
  int n=0;for(int i=0;i<slots;i++)if(!cars[i].type&&std::abs(cars[i].speed)<2.5f)++n;
  return n;
 }
 float signalHour()const{return float(phase);}
 // Other traffic: 0 as in life, 1 one drives through it, 2 empty roads.
 int ghost=0;
 void ignore(int how,bool racing){
  if(how==ghost)return;const int was=ghost;ghost=how;
  if(how==2){for(auto& e:cars)e=Entity{};slots=0;}
  else if(was==2&&!racing)density(true,true); // Rivals of a race keep their places.
 }
 void density(bool immediate,bool rebuild=false){
  int demand=real()?std::min(44,TrafficClock::demand(trafficLevel,hour,2,-1280,0,0)):targetCars();
  if(ghost==2)demand=0;
  if(real()){realDensity(demand,rebuild);return;}
  if(rebuild){for(auto& e:cars)e=Entity{};slots=0;}
  while(slots<demand){
   int i=slots++;
   spawn(i,rebuild?(i==0?21.f:i==2?-16.f:33.f+i*7.2f):258.f+35.f*rng.next(),rebuild);
   if(!immediate)break;
  }
  while(slots>demand){
   int cut=slots-1;float far=0;
   for(int i=cruise?0:std::min(18,demand);i<slots;++i){
    float a=cars[i].x-x,b=cars[i].z-z,d=a*a+b*b;
    if(cars[i].type==3)d=1e7f;
    if(d>far){far=d;cut=i;}
   }
   if(!immediate&&far<80*80)break;
   --slots;cars[cut]=cars[slots];cars[slots]=Entity{};
   if(!immediate)break;
  }
 }
 void setTraffic(int level){
  int prior=trafficLevel;
  trafficLevel=level<0?0:level>3?3:level;
  density(true,!frame||(prior!=trafficLevel&&parked));
 }
 void setTime(float h,bool automatic){
  hour=std::fmod(h,24.f);if(hour<0)hour+=24.f;
  phase=hour;autoTime=automatic;density(true,!frame);
 }
 // Out of the two metres that the map has for one of the land, how many are gone for one that
 // was driven. And whether the clock keeps to the way: kilometres are speed times hours then.
 float stretch=1.f;bool led=false;
 bool linked()const{return real()&&(automatic||led||stretch>1.5f);}
 // Moves the sun. `day` follows any hour that was set from outside.
 void advanceDay(float dt){
  if(!autoTime)return;
  if(float(day)!=hour)day=hour;
  day+=linked()?double(dt)*stretch/Real::Wide/3600.:double(dt)/TrafficClock::daySecondsPerHour;if(day>=24.)day-=24.;
  hour=float(day);
 }
 void advanceTime(float dt){
  phase+=double(dt)/TrafficClock::secondsPerHour;if(phase>=24.)phase-=24.;
  advanceDay(dt);
  resizeIn-=dt;
  if(resizeIn<=0){resizeIn=.12f;density(false);}
 }
 // Stop lines are fourteen metres before urban intersection centres.
 // Vehicles already in the junction continue on to clear it.
 float stopLine(float X,float Z,float u,float v)const{
  if(trafficLevel!=3)return 10000.f;
  bool east=std::abs(u)>.9f;
  if((!east&&std::abs(v)<.9f)||TrafficClock::green(signalHour(),east))return 10000.f;
  float along=east?(u>0?X:-X):(v>0?Z:-Z);
  float dist=std::ceil((along+.05f)/250.f)*250.f-along;
  // Evaluate the actual crossing, including streets on the far edge of town.
  float crossX=std::round((X+dist*u)/250.f)*250.f;
  float crossZ=std::round((Z+dist*v)/250.f)*250.f;
  if(dist<12||WorldDetail::district(crossX,crossZ,regionX,regionZ)<0)return 10000.f;
  return std::max(0.f,dist-14.f);
 }
 static float follow(float gap,float leader,float current){
  return std::min(std::sqrt(leader*leader+13.f*std::max(0.f,gap-6.f)),
                  std::max(0.f,leader+(gap-6.35f-current*.64f)*1.2f));
 }
 float jamLimit(float u,float v,float& side)const{
  float limit=std::sqrt(18.f*stopLine(x,z,u,v));
  for(int i=0;i<slots;i++){
   const auto& e=cars[i];if(e.type)continue;
   float X=e.x-x,Z=e.z-z,d=u*X+v*Z,w=v*X-u*Z;
   if(std::abs(d)<5.f&&std::abs(w-side)<2.35f&&w*side>0)side=0;
   if(d<=0||std::abs(w-side)>=2.28f)continue;
   float lead=e.speed*std::cos(e.dir-track);
   if(lead<-.3f)continue;
   limit=std::min(limit,follow(d,std::max(0.f,lead),speed));
  }
  return limit;
 }
 void standstill(){
  reset(true);
  launchTest=true;speed=0;parked=true;boosting=false;
  density(true,true);
 }
 void endLaunch(){
  if(!launchTest)return;
  launchTest=false;
  density(true);
 }
 void reset(bool quiet=true){
  cruise=quiet;teleport(2,-48,0);
  if(!cruise)spawn(1,72);
 }
 void teleport(float X,float Z,float heading,int64_t rx=0,int64_t rz=0){
  bool quiet=cruise;
  int level=trafficLevel;float h=hour;bool automatic=autoTime;double t=phase;
  int selected=model;const Parts fitted=parts;
  *this=Game{};model=selected;parts=fitted;cruise=quiet;trafficLevel=level;regionX=rx;regionZ=rz;
  hour=h;autoTime=automatic;phase=t;
  if(real()){realPlace(X,Z,heading);return;}
  sx=X;sz=Z;rebase();X=x;Z=z;
  const float ring=WorldDetail::ring;
  onRing=std::abs(X-ring)<=3.f&&std::abs(Z+ring)<=3.f;
  if(onRing){X=ring+2.25f;Z=-ring;heading=0;}

  float a,w,off;roadAt(X,Z,off,a,w,regionX,regionZ);
  if(std::abs(off)>7.f){
   X-=off*std::cos(a);Z+=off*std::sin(a);off=0;
  }
  // Honour the requested axis at crossroads even if the nearest-road
  // tie-break chose the perpendicular lane.
  const float cardinal=std::round(heading/Quarter)*Quarter;
  if(std::abs(rad(heading-a))>.78f&&std::abs(rad(heading-a))<2.36f){
   float cx=std::sin(cardinal),cz=std::cos(cardinal);
   if(drivable(X+cx*23,Z+cz*23,regionX,regionZ)&&
      std::abs(rad(heading-cardinal))<.35f){
    a=cardinal;
    float lateral=X*cz-Z*cx;
    off=std::remainder(lateral,250.f);
   }
  }
  if(std::cos(heading-a)<0){a+=RoadPi;off=-off;}
  track=angle=rad(a);
  float aheadX=std::sin(track)*21,aheadZ=std::cos(track)*21;
  if(!drivable(X+aheadX,Z+aheadZ,regionX,regionZ)&&drivable(X-aheadX,Z-aheadZ,regionX,regionZ)){
   track=angle=rad(track+RoadPi);off=-off;
  }
  offset=off;sx=X;sz=Z;rebase();
  crossing();
  density(true,true);
 }
 // Test the centre lines of upcoming streets, not the building positions.
 // This also identifies urban T junctions and the mountain road entrances.
 void crossing(){
  leftOpen=rightOpen=false;through=true;junction=-1;distanceToCrossing=0;
  const float cardinal=std::round(track/Quarter)*Quarter;
  if(std::abs(rad(cardinal-track))>.002f)return;
  float fx=std::round(std::sin(cardinal)),fz=std::round(std::cos(cardinal));
  float s=x*fx+z*fz;
  float d=std::ceil((s+.014f)/250.f)*250.f-s;
  for(int i=0;i<5;++i,d+=250.f){
   float X=x+fx*d-fz*offset,Z=z+fz*d+fx*offset;
   auto clear=[&](float u,float v){
    float xx=X+u*fx+v*fz,zz=Z+u*fz-v*fx;
    return drivable(xx,zz,regionX,regionZ);
   };
   bool l=clear(0,-27),r=clear(0,27),th=clear(27,0);
   if(!l&&!r&&th)continue;
   junction=distanceToCrossing=d;exitX=X;exitZ=Z;
   leftOpen=l;rightOpen=r;through=th;return;
  }
 }
 // A circle tangent to the entry and exit lanes keeps the body centre on
 // tarmac. Tiny corrections between simulation ticks do not accumulate.
 // Corners follow a racing line: line up on the outside, pass the kerb, run
 // out wide. The wide arc is what lets a car keep its cruising speed.
 // Middle of the two lanes between the painted lines at 0.15, 4.5 and 9.45 m.
 static constexpr float Inner=2.3f,Outer=6.95f;
 float turnLane()const{return onRing?3.f:turn>0?Inner:Outer;}
 float arcStart()const{
  float off,a,half,wide;
  roadAt(x,z,off,a,half,regionX,regionZ);
  const float h=track+turn*Quarter;
  roadAt(exitX+std::sin(h)*30.f,exitZ+std::cos(h)*30.f,off,a,wide,regionX,regionZ);
  const float out=std::min(turnLane(),std::max(1.5f,wide-2.f));
  for(float s=18.f;s>9.f;s-=.5f){
   // Keep the whole car, about a metre and a half to each side, off the kerb.
   const float R=s-turn*out,u=R-(half-turn*offset),v=s-wide;
   if(u<=0||v<=0||R-std::sqrt(u*u+v*v)>1.7f)return s;
  }
  return 9.f;
 }
 // Move over to the outside only while nobody drives there.
 float lineUp()const{
  const float move=sat((turnLane()-offset)*2.8f,-9.f,9.f);
  if(std::abs(move)<.6f)return move;
  const float u=std::sin(track),v=std::cos(track);
  for(int i=0;i<slots;i++)if(!cars[i].type){
   const float X=cars[i].x-x,Z=cars[i].z-z,along=u*X+v*Z,side=v*X-u*Z;
   // Neither into a car alongside nor in behind a slower one.
   const float closing=std::max(0.f,speed-cars[i].speed*std::cos(cars[i].dir-track));
   if(along>-8.5f&&along<8.5f+closing*1.6f&&side*move>1.f&&std::abs(side)<5.4f)return 0;
  }
  return move;
 }
 static float cornerSpeed(float r){return std::min(110.f/3.6f,std::sqrt(60.f*r));}
 void beginArc(){
  const float lane=turnLane();
  radius=sat(distanceToCrossing-turn*lane,2.f,24.f);
  centerX=x+turn*radius*std::cos(track);
  centerZ=z-turn*radius*std::sin(track);
  entry=track;arc=0;speed=sat(speed,5.f,1.25f*cornerSpeed(radius));vx=0;
 }
 bool pressing=false; // The throttle is down.
 void forwardStep(float dt,float steer,bool gas,bool brake){
  pressing=gas;
  DriveProfile car=profile();
  if(!launchTest){
   const float r=parts.reach(),p=parts.power();
   car.top*=r;car.boostedTop*=r;car.accel*=p;car.boostAccel*=p;car.zero100/=p;
   car.braking*=parts.stop();car.steering*=1.f+.5f*(parts.grip()-1.f)+.4f*(parts.answer()-1.f);
  }
  speed=std::min(speed,car.boostedTop);
  const float ring=WorldDetail::ring;
  if(onRing&&std::abs(std::abs(x)-ring)>10&&std::abs(std::abs(z)-ring)>10)onRing=false;
  if(radius>0){
   const float pace=cornerSpeed(radius);
   if(speed>pace)speed=advance(speed,pace,dt*34.f);
   arc=advance(arc,Quarter,speed*dt/radius);
   track=angle=rad(entry+turn*arc);
   sx=centerX-turn*radius*std::cos(track);
   sz=centerZ+turn*radius*std::sin(track);
   x=float(sx);z=float(sz);vx=turn*7.f;
   if(arc>=Quarter){
    offset=(x-exitX)*std::cos(track)-(z-exitZ)*std::sin(track);
    vx=0;turn=0;radius=0;locked=true;crossing();checkAfter=0;
   }
   return;
  }
  float off,ta,half;roadAt(x,z,off,ta,half,regionX,regionZ);
  if(std::cos(track-ta)<0){ta+=RoadPi;off=-off;}
  float change=rad(ta-track);
  // Crossing a perpendicular road must never pull the driver onto it.
  if(std::abs(change)<.51f){
   if(std::abs(change)>.0002f)checkAfter=0;
   track=rad(ta);offset=off;
  }else{
   float ax=std::round(std::sin(track)),az=std::round(std::cos(track));
   offset=std::remainder(x*az-z*ax,250.f);
  }
  if(checkAfter<=0){crossing();checkAfter=.067f;}
  checkAfter-=dt;
  if(junction>=0){
   distanceToCrossing=(exitX-x)*std::sin(track)+(exitZ-z)*std::cos(track);
   junction=distanceToCrossing;
   if(junction<=0){turn=0;crossing();}
  }
  int direction=steer<-.4f?-1:steer>.4f?1:0;
  if(direction!=intent){intent=direction;steerTime=0;locked=false;}
  if(!direction)locked=false;
  steerTime+=dt;
  if(!launchTest&&junction>=0&&speed>=0){
   float lead=(car.production()?47.f:81.f)+speed*speed/(car.production()?2.f*car.braking:69.f);
   if(junction<=lead&&junction>3.1f&&turn==0){
    const bool corner=onRing&&std::abs(std::abs(exitX)-ring)<.5f&&std::abs(std::abs(exitZ)-ring)<.5f;
    if(corner&&leftOpen)turn=-1;
    // Too late to turn in at this speed means going straight on.
    else if(junction>std::min(13.f,speed*.6f)&&!gas&&!locked&&steerTime>=.45f&&((direction<0&&leftOpen)||(direction>0&&rightOpen))){
     turn=direction;onRing=false;
    }
    // At a dead end keep moving along an available road.
    if(!through&&!turn){
     if(direction<0&&leftOpen)turn=-1;
     else if(rightOpen)turn=1;else if(leftOpen)turn=-1;
    }
   }
   if(turn&&junction<=20.f&&junction>1.f&&junction<=arcStart()){beginArc();return;}
  }
  if(speed<-.1f)turn=0;
  if(brake){
   if(speed>0)speed=advance(speed,0,dt*car.braking);
   if(speed<=0){
    brakeTime+=dt;parked=true;
    if(!launchTest&&brakeTime>.70f)speed=advance(speed,-13.7f,dt*9.f);
   }
  }else{
   brakeTime=0;
   if(gas)parked=false;
   if(parked)speed=advance(speed,0,dt*21.f);
   else if(gas&&car.production())speed=car.throttle(speed,dt,steer);
   else if(launchTest&&!gas)speed=advance(speed,0,dt*(.45f+.0004f*speed*speed));
   else if(gas)speed=advance(speed,boosting?car.boostedTop:car.top,dt*(boosting?car.boostAccel:car.accel));
   else speed=advance(speed,110.f/3.6f,dt*(speed>32.f?10.f:8.f));
  }
  if(turn&&junction>0){
   // Start braking soon enough for the compact city turn.
   const float begin=arcStart(),limit=cornerSpeed(begin-turn*turnLane());
   float cap=std::sqrt(limit*limit+(car.production()?3.4f*car.braking:90.f)*std::max(0.f,junction-begin));
   speed=std::min(speed,cap);
  }
  // Limit cornering speed on the 125m hairpins. A look-ahead prevents
  // entering a switchback at the full 550 km/h motorway speed.
  float bx=WorldDetail::passOrigin(x),bz=WorldDetail::passOrigin(z);
  if(WorldDetail::switchback(bx,bz,regionX,regionZ)&&x-bx>20&&x-bx<1180&&z-bz>=228&&z-bz<=1022&&speed>0){
   float u=std::sin(track),v=std::cos(track),off2,a2,w2;
   roadAt(x+u*55,z+v*55,off2,a2,w2,regionX,regionZ);
   if(std::abs(std::sin(track-a2))>.04f||std::abs(change)>.001f)
    speed=std::min(speed,36.f);
   else speed=std::min(speed,68.f);
  }
  float available=std::max(2.f,half-1.7f);
  available=std::min(available,7.7f);
  float desired=turn?lineUp():steer*sat(std::abs(speed)*.35f*car.steering,trafficLevel==3?4.f:0.f,std::min(12.f,12.f*car.steering));
  vx=advance(vx,desired,(direction==0||turn?44.f:33.f)*dt*car.steering);
  float side=sat(offset+vx*dt,-available,available)-offset;
  if(std::abs(side)+.0004f<std::abs(vx*dt))vx=0;
  // In a jam the car follows the one ahead by itself, but only while the
  // throttle is up. Whoever presses it wants to go.
  if(!launchTest&&trafficLevel==3&&speed>=0&&!pressing&&!ghost){
   speed=std::min(speed,jamLimit(std::sin(track),std::cos(track),side));
   if(speed<32)boosting=false;
  }
  float along=speed*dt/Bends::stretch(x,z,track,regionX,regionZ);
  float rx=std::cos(track),rz=-std::sin(track);
  if(std::abs(rx)<.000001f)rx=0;
  if(std::abs(rz)<.000001f)rz=0;
  double nx=sx-rz*along+rx*side,nz=sz+rx*along+rz*side;
  if(drivable(float(nx),float(nz),regionX,regionZ)){
   sx=nx;sz=nz;x=float(sx);z=float(sz);
  }else{
   // Allow reversing away from the end of a one-way approach.
   speed=0;vx=0;parked=true;turn=0;
  }
  angle=rad(track+sat(vx/(std::abs(speed)+15.f),-.195f,.195f)*(speed<0?-1:1));
 }
 // Each car has a preferred pace, a target lane, and a braking envelope.
 // A staggered update spreads headway checks across eight simulation ticks.
 bool clearSpot(int i,float X,float Z)const{
  if(!drivable(X,Z,regionX,regionZ))return false;
  for(int j=0;j<Count;j++)if(j!=i&&cars[j].type==0){
   float u=cars[j].x-X,v=cars[j].z-Z;
   if(u*u+v*v<43)return false;
  }
  return true;
 }
 static int cell(int X,int Z){return (uint32_t(X)*37u+uint32_t(Z)*97u)&255u;}
 void neighbours(){
  std::fill(buckets,buckets+256,-1);
  for(int i=0;i<slots;i++)if(!cars[i].type){
   int c=cell(int(std::floor(cars[i].x/10)),int(std::floor(cars[i].z/10)));
   links[i]=buckets[c];buckets[c]=i;
  }
 }
 bool occupied(int i,float X,float Z,float u,float v)const{
  int cx=int(std::floor(X/10)),cz=int(std::floor(Z/10));
  for(int p=cx-1;p<=cx+1;p++)for(int q=cz-1;q<=cz+1;q++)
   for(int j=buckets[cell(p,q)];j>=0;j=links[j]){
    const auto& o=cars[j];if(j==i||o.type)continue;
    float a=o.x-X,b=o.z-Z;
    if(std::abs(a)>5||std::abs(b)>5)continue;
    if(std::abs(a*v-b*u)<2.45f&&std::abs(a*u+b*v)<4.95f&&
      a*(X-cars[i].x)+b*(Z-cars[i].z)>0)return true;
   }
  return false;
 }
 bool seedRush(int i,float dx,float dz){
  if(junction<39||junction>120||WorldDetail::district(x,z,regionX,regionZ)<0)return false;
  Entity car;car.type=0;car.dir=track;
  float lane=(i&1)?Outer:Inner;
  // Vary the number waiting at the stop line as well as distant slots.
  int load=targetCars(), rows=std::max(1,(load+12)/24);
  int waiting=4*rows, moving=4*std::max(1,(load+16)/32);
  int farStart=waiting+moving;
  float d=0,sign=1;
  if(i<waiting){
   sign=i<rows*2?1.f:-1.f;lane*=sign;
   d=junction-sign*(14.1f+6.9f*((i%(rows*2))/2));
  }else if(i<farStart){
   sign=(i&2)?-1.f:1.f;
   car.dir=rad(track+sign*Quarter);
   float reach=18.f+12.f*((i-waiting)/4);
   car.crossing=true;
   car.x=exitX-sign*(dz*reach+dx*lane);
   car.z=exitZ+sign*(dx*reach-dz*lane);
   if(!drivable(car.x,car.z,regionX,regionZ))return false;
   car.lane=car.target=lane;
   car.desired=11.f+i%4;
   car.braking=stopLine(car.x,car.z,sign*dz,-sign*dx)<45;
   car.pace=car.speed=car.braking?.01f:car.desired;
   cars[i]=car;return true;
  }else{
   sign=(i&2)?-1.f:1.f;lane*=sign;
   d=junction+73.f+std::min(30.f,864.f/load)*((i-farStart)/4);
  }
  car.x=x+dx*d+dz*(lane-offset);
  car.z=z+dz*d-dx*(lane-offset);
  if(!drivable(car.x,car.z,regionX,regionZ))return false;
  car.lane=car.target=lane;car.previous=d;
  car.desired=9.5f+rng.next()*6;
  bool queued=i<waiting&&stopLine(car.x,car.z,sign*dx,sign*dz)<45;
  car.pace=queued?0.f:car.desired*.60f;
  car.speed=sign*std::max(.01f,car.pace);car.braking=queued;
  cars[i]=car;return true;
 }
 void spawn(int i,float d,bool initial=false){
  const int type=(cruise&&!armed)||i>=18?0:(i%5==1?1:i%5==3?2:0);
  const Way road=way();
  const float track=road.track,offset=road.offset;
  float dx=std::sin(track),dz=std::cos(track);
  auto& e=cars[i];e=Entity{};
  if(!type&&trafficLevel==3&&initial&&!radius&&seedRush(i,dx,dz))return;
  if(!type&&i%5==4&&junction>(initial?13:115)&&junction<220&&!radius){
   // A cross street has its own right-hand traffic. The near approach
   // turns right on a six-metre radius and the far one crosses straight.
   float sign=(i/5)%2?-1.f:1.f;
   float dist=17+((i/5)%6)*11.f;
   float X=exitX-sign*(dz*dist+dx*Inner),Z=exitZ+sign*(dx*dist-dz*Inner);
   if(clearSpot(i,X,Z)){
    e.x=X;e.z=Z;e.type=0;e.crossing=true;e.dir=rad(track+sign*Quarter);
    e.lane=e.target=Inner;e.speed=e.desired=e.pace=10.f+float(i%7);
    if((i/5)%2==0){e.untilTurn=dist-8;e.turnLeft=Quarter;}
    return;
   }
  }
  // A car from behind. With free steering, solid cars need room to brake.
  if(!type&&i%10==2&&speed<42)d=loose?-72.f-(i%15):-16.f-(i%25);
  if(!type&&!initial&&d>0)d=246.f+54.f*rng.next();
  for(int tries=0;tries<12;tries++){
   static constexpr float lanes[4]={-Outer,-Inner,Inner,Outer};
   float lane=lanes[std::min(3,int(rng.next()*4))];
   if(i==0&&clock==0)lane=-Outer;
   if(d<0)lane=i==2?Outer:Inner;
   float sign=lane<0&&!type?-1.f:1.f;
   float X=x+dx*d+dz*(lane-offset),Z=z+dz*d-dx*(lane-offset);
   if(type?drivable(X,Z,regionX,regionZ):clearSpot(i,X,Z)){
    e.x=X;e.z=Z;e.dir=track;e.type=type;
    e.hp=type==1?3.f:1.f;
    e.lane=e.target=lane;e.previous=d;
    e.desired=trafficLevel==3?9.f+8.f*rng.next():d<0?loose?21.f+9.f*rng.next():43.f:13.f+18.f*rng.next();
    e.pace=e.desired;
    e.speed=type==2?0.f:(type==1?18.f:sign*e.desired);
    if(loose&&d<0)e.speed=std::min(e.desired,std::max(12.f,speed+7.f));
    return;
   }
   d=(!type&&!initial)?loose&&d<0&&tries<4?d-4.f:246.f+54.f*rng.next():tries<3?d+10.f:25.f+rng.next()*132.f;
  }
  e.hp=-.47f;
 }
 // After a corner the old street is the cross street and the reverse.
 void regroup(){
  for(int i=0;i<slots;i++)if(!cars[i].type){
   auto& e=cars[i];
   e.crossing=e.turnLeft>0||std::abs(std::cos(e.dir-track))<.5f;
   e.previous=0;
  }
 }
 // The line through a corner is driven for the player, who cannot dodge there.
 // So everyone else makes room: cars short of the crossing wait at its edge,
 // cars on the way out of it or ahead of the player hurry on.
 bool committed()const{return radius>0||(turn&&junction>0&&junction<95.f);}
 float makeWay(const Entity& e,float u,float v,float sign,float pace,float now,bool blocked)const{
  if(!committed())return pace;
  const float U=u*sign,V=v*sign,left=(exitX-e.x)*U+(exitZ-e.z)*V;
  const float aside=std::abs((exitX-e.x)*V-(exitZ-e.z)*U);
  if(aside>14.f||left>120.f||left<-90.f)return pace;
  // Nobody dawdles on the crossing itself.
  if(std::abs(left)<13.f)return std::max(pace,20.f);
  const float heading=radius>0?entry:track,out=heading+turn*Quarter;
  const bool along=U*std::sin(heading)+V*std::cos(heading)>.9f;
  const bool ahead=along&&(left<25.f||(e.x-x)*U+(e.z-z)*V>0);
  const bool leaving=left<0&&U*std::sin(out)+V*std::cos(out)>.9f;
  if(ahead||leaving)return blocked?pace:std::max(pace,std::min(36.f,std::max(16.f,speed+4.f)));
  if(left<0)return pace;
  const float gap=left-16.f;
  // Too close to stop: clear the crossing quickly instead.
  if(now*now>30.f*std::max(0.f,gap)+20.f)return blocked?pace:std::max(pace,20.f);
  return std::min(pace,std::sqrt(22.f*std::max(0.f,gap)));
 }
 // ---- Free steering ----------------------------------------------------
 // The strongest claim any street has on this spot: how far the car is past
 // the kerb (negative inside), and the direction out over that kerb.
 // With climb, the pavement up to the planters counts as open ground.
 float overKerb(float X,float Z,float a,float& nx,float& nz,bool climb=false)const{
  float off,road,half;roadAt(X,Z,off,road,half,regionX,regionZ);
  const float room=climb&&WorldDetail::walkable(X,Z,regionX,regionZ)?WorldDetail::Apron:0.f;
  half+=room;
  auto past=[&](float lateral,float dir){
   const float d=a-dir;
   return std::abs(lateral)-(half+.2f-.97f*std::abs(std::cos(d))-2.08f*std::abs(std::sin(d)));
  };
  float p=past(off,road);
  nx=std::cos(road);nz=-std::sin(road);
  if(off<0){nx=-nx;nz=-nz;}
  // Around a crossing the other street has a say too.
  const float grid=WorldDetail::district(X,Z,regionX,regionZ)>=0?250.f:1250.f;
  const float sideX=std::remainder(X,grid),sideZ=std::remainder(Z,grid);
  if(std::abs(sideX)<half+3.f&&std::abs(sideZ)<half+3.f){
   // Only the corner of the block is in the way. Compare the real outline of
   // the car with it, along both kerbs and along both sides of the car.
   const float qx=sideX<0?-1.f:1.f,qz=sideZ<0?-1.f:1.f,edge=half+.2f;
   const float cx=std::abs(sideX),cz=std::abs(sideZ);
   const float fx=std::sin(a)*qx,fz=std::cos(a)*qz,gx=std::cos(a)*qx,gz=-std::sin(a)*qz;
   auto reach=[&](float X,float Z){return 2.08f*std::abs(X*fx+Z*fz)+.97f*std::abs(X*gx+Z*gz);};
   p=cx+reach(1,0)-edge;nx=qx;nz=0;
   auto side=[&](float X,float Z){
    if(X+Z<0){X=-X;Z=-Z;}
    if(X<0||Z<0)return;
    const float d=cx*X+cz*Z+reach(X,Z)-edge*(X+Z);
    if(d<p){p=d;nx=X*qx;nz=Z*qz;}
   };
   side(0,1);side(fx,fz);side(gx,gz);
  }
  return p;
 }
 // Which street the car is on, for traffic, scoring and the display. At a
 // crossing the old street is kept until the car has clearly turned away.
 void follow(){
  float off,road,half;roadAt(x,z,off,road,half,regionX,regionZ);
  const float grid=WorldDetail::district(x,z,regionX,regionZ)>=0?250.f:1250.f;
  if(std::abs(std::remainder(x,grid))<13.f&&std::abs(std::remainder(z,grid))<13.f){
   const float old=std::round(track/Quarter)*Quarter;
   road=std::abs(rad(angle-old))<.96f?old:std::round(angle/Quarter)*Quarter;
   const float ax=std::round(std::sin(road)),az=std::round(std::cos(road));
   off=std::remainder(x*az-z*ax,grid);
  }else if(std::cos(angle-road)<0){road+=RoadPi;off=-off;}
  const bool turned=std::abs(rad(road-track))>.7f;
  track=rad(road);offset=off;
  if(turned){checkAfter=0;regroup();}
 }
 int hops=0;float hop=0,raised=0,lift=0,dirt=0,escape=1,backing=0,retry=0;int attempts=0,rescued=0;bool soaked=false;
 // Whether the kerbs of a street or a barrier hold the car here.
 bool confined(float X,float Z)const{
  if(!Wild::open(X,Z,regionX,regionZ))return true;
  float off,road,half;roadAt(X,Z,off,road,half,regionX,regionZ);
  if(std::abs(off)>10.4f)return false;
  if(Wild::fenced(X,Z,regionX,regionZ))return true;
  const float lx=X-off*std::cos(road),lz=Z+off*std::sin(road);
  // In a street it depends on the block on this side: a low kerb or a high one.
  if(WorldDetail::district(lx,lz,regionX,regionZ)>=0){
   const float way=off<0?-60.f:60.f,along=std::abs(std::cos(road))>.5f?0.f:1.f;
   // Behind the last street of a town the fields begin: open as well.
   return !Wild::open(along?X:lx+way,along?lz-way*std::sin(road):Z,regionX,regionZ);
  }
  // A shore on one side does not close the other one.
  const float out=off<0?-12.f:12.f;
  return !Wild::open(lx+out*std::cos(road),lz-out*std::sin(road),regionX,regionZ);
 }
 // Paving of a town. The squares are as high as they are drawn.
 float paved(float X,float Z,bool* wet=nullptr)const{
  if(!WorldDetail::landmark(X,Z,regionX,regionZ))return WorldDetail::paving(X,Z,regionX,regionZ);
  const float a=std::abs(std::remainder(X,250.f)),b=std::abs(std::remainder(Z,250.f));if(a<10.05f||b<10.05f)return 0;
  const auto o=Bends::sample(X,Z,regionX,regionZ);return std::max(-.12f,Wild::ground(X+o.x,Z+o.z,regionX,regionZ,wet));
 }
 // The river carries the car for a moment before it is fished out.
 float afloat(float bed)const{ // Out in the world the surface is where the land is.
  if(real()&&Real::city().open)return bed+std::max(0.f,-.38f+.44f*hull);
  return std::max(bed,-.38f-.10f*std::min(1.f,sinking)+.44f*hull);}
 // Height of the ground under a point of the straightened world.
 float height(float X,float Z,bool* wet=nullptr)const{
  if(wet)*wet=false;
  if(real()){const auto q=Real::city().ground(X,Z,alt+.25f);return q.wet?afloat(q.y):q.y;}
  float off,road,half;roadAt(X,Z,off,road,half,regionX,regionZ);
  if(std::abs(off)<10.05f)return 0;
  if(!Wild::country(X,Z,regionX,regionZ))return paved(X,Z,wet);
  if(std::abs(off)<10.4f)return 0;
  const auto b=Bends::sample(X,Z,regionX,regionZ);
  return Wild::ground(X+b.x,Z+b.z,regionX,regionZ,wet);
 }
 // Off the road: softer ground, and trees, rocks, walls and houses.
 void wild(float dt,float steer,bool gas,double& X,double& Z){
  float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
  const bool town=!Wild::country(float(X),float(Z),regionX,regionZ);
  const float soft=town?0.f:sat((std::abs(off)-9.6f)/1.6f);
  dirt+=(soft-dirt)*std::min(1.f,dt*8.f);
  if(std::abs(off)<8.f)return;
  bool wet=false;
  if(town){
   // The edge of a basin or a dock is where a car stops.
   bool deep=false;if(WorldDetail::landmark(float(X),float(Z),regionX,regionZ)){paved(float(X),float(Z),&deep);bool was=false;paved(float(sx),float(sz),&was);if(deep&&!was){if(body.pace()>3.f)knock(body.pace()*.5f,std::sin(angle),std::cos(angle));X=sx;Z=sz;body.u*=-.2f;body.w=body.r=0;}}
  }else{
  const float now=height(float(X),float(Z),&wet);soaked=wet&&soft>0;
  if(std::abs(now-raised)>.12f){hops++;hop=std::min(1.f,.15f+body.pace()/60.f);body.u*=.985f;}
  raised=now;
  }
  body.u*=std::exp(-(.085f*dirt+(wet?.75f:0.f))*dt);
  // Soft ground takes more the faster the wheels plough through it.
  body.u-=std::copysign(std::min(std::abs(body.u),std::min(8.5f,.0021f*body.u*body.u)*dirt*dt),body.u);
  const auto bend=Bends::sample(float(X),float(Z),regionX,regionZ);
  const float s=std::sin(heading),c=std::cos(heading);
  const float gx=float(X)+bend.x,gz=float(Z)+bend.z;float mx=0,mz=0;
  Wild::around(gx,gz,60.f,regionX,regionZ,[&](const Wild::Land& l,float ox,float oz){
   for(const auto& t:l.things){
    const float X0=gx+mx-ox-t.x,Z0=gz+mz-oz-t.z,far=t.hw+t.hd+3.4f;
    if(std::abs(X0)>far||std::abs(Z0)>far)continue;
    float best=0,nx=0,nz=0,arm=0;
    for(int i=-1;i<=1;i++){
     float a,b;const float d=Wild::touch(t,X0+s*1.22f*i,Z0+c*1.22f*i,.96f,a,b);
     if(d>best){best=d;nx=a;nz=b;arm=1.22f*i;}
    }
    if(best<=0)continue;
    if(t.shape==Wild::Loose){
     Fallen n;n.ix=l.ix;n.iz=l.iz;n.rx=l.rx;n.rz=l.rz;n.axis=2;n.u=t.x-l.ix*250.f;n.v=t.z-l.iz*250.f;
     n.wide=t.hw;n.deep=t.hd;n.s=t.s;n.c=t.c;
     if(down(n))continue;
     const float way=body.u<0?-1.f:1.f;n.sx=n.dx=s*way;n.sz=n.dz=c*way;
     // A long rail can only fall over its own length, whatever hits it.
     if(std::max(t.hw,t.hd)>.6f){const bool deep=t.hd<t.hw;const float mx0=deep?t.s:t.c,mz0=deep?t.c:-t.s,m=mx0*n.sx+mz0*n.sz;n.dx=m<0?-mx0:mx0;n.dz=m<0?-mz0:mz0;}
     n.pace=body.pace();n.slide=.4f+.05f*std::min(n.pace,40.f);
     fallen[felled++%Posts]=n;body.u*=.965f;hops++;hop=std::min(1.f,.3f+n.pace/50.f);
     continue;
    }
    const float push=std::min(best,.22f+body.pace()*dt);mx+=nx*push;mz+=nz*push;
    // Only the speed into it is lost. A glancing touch slides along.
    const float vX=body.u*s+body.w*c,vZ=body.u*c-body.w*s,into=-(vX*nx+vZ*nz);
    if(into>0){
     const float ax=vX+nx*into*1.06f,az=vZ+nz*into*1.06f,rub=1.f-.10f*std::min(1.f,into/8.f);
     body.u=(ax*s+az*c)*rub;body.w=(ax*c-az*s)*rub*.7f;
     const float side=nx*c-nz*s;
     body.r=body.r*.5f+sat(side*arm*into*.10f,-1.1f,1.1f);
     escape=side<0?-1.f:side>0?1.f:escape;
     if(into>1.8f){if(t.shape==Wild::Wall&&t.top>2.2f&&into>6.5f){
      // Which side of it, and where on that side.
      const float na=nx*t.c-nz*t.s,no=nx*t.s+nz*t.c;const bool ends=std::abs(no)>.98f;
      if(ends||std::abs(na)>.98f){const float PX=X0+s*arm,PZ=Z0+c*arm,A=PX*t.c-PZ*t.s,O=PX*t.s+PZ*t.c,sign=(ends?no:na)<0?-1.f:1.f;Face q;q.any=true;q.nx=nx;q.nz=nz;q.high=t.top;
       const float half=ends?t.hw:t.hd,along=sat(ends?A*sign:-O*sign,-half,half),out=(ends?t.hd-std::abs(O):t.hw-std::abs(A));q.x=ox+t.x+PX+nx*out;q.z=oz+t.z+PZ+nz*out;q.left=half+along;q.right=half-along;ram(q,into);}
     }
     const float size=sat(std::max(t.hw,t.hd),.12f,1.3f);touchX=float(X);touchZ=float(Z);knock(into,-nx,-nz,true,false,Thing{1e9f,size,.6f,1.6f});}else if(body.pace()>4.f)scraping=true;
    }
    // Rolling against something thin: slip past it to the freer side.
    if(gas&&body.pace()<4.f&&t.hw+t.hd<3.f){
     const float way=std::abs(steer)>.25f?std::copysign(1.f,steer):escape;
     mx+=c*way*1.6f*dt;mz-=s*way*1.6f*dt;
    }
   }
  });
  if(mx!=0||mz!=0){
   const float det=1.f/std::max(.2f,1.f-bend.dx*bend.dz);
   X+=(mx-bend.dx*mz)*det;Z+=(mz-bend.dz*mx)*det;
  }
 }
 // Climbing the kerb jolts the car and costs a little speed. Lamp posts stop
 // it: head on they stop it dead, off the corner they turn it aside.
 void pavement(float dt,float steer,bool gas,double& X,double& Z){
  if(!Wild::country(float(X),float(Z),regionX,regionZ))soaked=false;else return;
  const float f=std::sin(angle),g=std::cos(angle);
  float high=0;
  for(int i:{-1,1})for(int j:{-1,1})high+=.25f*paved(float(X)+f*1.32f*i+g*.80f*j,float(Z)+g*1.32f*i-f*.80f*j);
  const float step=std::abs(high-raised);
  if(step>.035f){
   hops++;hop=std::min(1.f,.25f+body.pace()/45.f);
   if(high>raised)body.u*=1.f-std::min(.05f,.35f*step);
   body.r*=.94f;
  }
  if(step>.035f||high<.01f)raised=high;
  if(high<.01f)return;
  // Paving slabs hold a little less than asphalt and roll a little harder.
  const float drag=std::exp(-.055f*dt);body.u*=drag;
  WorldDetail::posts(float(X),float(Z),regionX,regionZ,[&](float dx,float dz,const WorldDetail::PostRef& post){
   const float a=dx*f+dz*g,b=dx*g-dz*f,L=2.08f+post.radius,W=.97f+post.radius;
   if(std::abs(a)>=L||std::abs(b)>=W)return;
   if(!post.solid){fell(post,b,f,g);return;}
   const float ends=L-std::abs(a),sides=W-std::abs(b),sa=a<0?-1.f:1.f,sb=b<0?-1.f:1.f;
   if(sides<ends&&sides<.45f){
    // Along the flank: slide past.
    X-=g*sb*sides;Z+=f*sb*sides;
    if(body.w*sb>0){if(body.w*sb>2.f)knock(body.w*sb,g*sb,-f*sb);body.w=0;}
    if(body.r*sb*sa>0)body.r=0;
    scraping=body.pace()>4.f;
    return;
   }
   X-=f*sa*ends;Z-=g*sa*ends;
   const float into=body.u*sa;
   if(into>1.5f)knock(into,f*sa,g*sa,true,false,Thing{1e9f,std::max(.14f,post.radius),.6f,2.f});
   if(into>0)body.u=into>4.f?-.12f*body.u:0.f;
   // Turn the nose past the post, back towards the road.
   float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
   const float inX=(off<0?1.f:-1.f)*std::cos(road),inZ=(off<0?-1.f:1.f)*std::sin(road);
   const float way=inX*g-inZ*f>0?1.f:-1.f;
   if(gas||std::abs(steer)>.25f){heading=rad(heading+way*sa*1.5f*dt);X+=inX*2.f*dt;Z+=inZ*2.f*dt;}
   body.w=body.r=0;
  });
 }
 // Posts driven down, the oldest forgotten first. By then it is far behind.
 struct Fallen:WorldDetail::PostRef {
  float dx=0,dz=1,sx=0,sz=0,slide=0,pace=0;
  // Axis 2: a small thing in the country, at u, v in its tile.
  float v=0,wide=0,deep=0,s=0,c=1;
 };
 static constexpr int Posts=96;
 std::array<Fallen,Posts> fallen{};int felled=0;
 bool down(const WorldDetail::PostRef& p)const{
  for(int i=0;i<std::min(felled,Posts);i++)if(fallen[i].axis<2&&fallen[i].same(p))return true;
  return false;
 }
 bool down(const Fallen& p)const{
  for(int i=0;i<std::min(felled,Posts);i++){
   const auto& o=fallen[i];
   if(o.axis==2&&o.ix==p.ix&&o.iz==p.iz&&o.rx==p.rx&&o.rz==p.rz&&std::abs(o.u-p.u)<.3f&&std::abs(o.v-p.v)<.3f)return true;
  }
  return false;
 }
 // It breaks at the foot. Hit fast it topples back over the car, hit slowly it
 // is pushed over forwards. Either way it ends up along the pavement.
 void fell(const WorldDetail::PostRef& post,float b,float f,float g){
  if(down(post))return;
  Fallen n;static_cast<WorldDetail::PostRef&>(n)=post;
  const float pace=body.pace(),run=(post.axis?f:g)*(body.u<0?-1.f:1.f),way=(run<0?-1.f:1.f)*(pace>7.f?-1.f:1.f);
  n.dx=post.axis?way:0.f;n.dz=post.axis?0.f:way;
  const float out=(b<0?-1.f:1.f);n.sx=g*out;n.sz=-f*out;n.slide=.55f+.02f*std::min(pace,30.f);n.pace=pace;
  fallen[felled++%Posts]=n;
  body.u-=std::copysign(std::min(std::abs(body.u)*.45f,1.4f+.07f*pace),body.u);
  body.r*=.5f;
  touchX=x+g*b*.8f;touchZ=z-f*b*.8f;knock(std::min(6.5f,2.f+pace*.16f),f,g,true,false,Thing{0.f});if(pace>3.f){dent(f,g,pace,LampPost,x+g*b*.8f,z-f*b*.8f);hurt(toll(crushWork(pace,LampPost)));}
 }
 float kerbTime=0,kerbSide=0,quiet=0,pushing=0,pinned=0;
#include "Combat.h"
#include "RealDrive.h"
#include "Pilot.h"
 void freeStep(float dt,float steer,bool gas,bool brake,bool hand){
  const float asked=steer;const bool pedal=gas;
  const auto& car=profile();
  if(!rolling){
   rolling=true;turn=0;radius=0;vx=0;
   body=Chassis{};body.u=speed;heading=Bends::sample(x,z,regionX,regionZ).heading(angle);
   driftTime=driftScore=driftGap=0;
  }
  body.car=model;body.u=speed;
  body.rubber=parts.grip()*(1.f-.27f*dirt);body.keen=parts.answer();
  // The fans of the three-way car suck it onto the road, the harder the faster it goes.
  if(real()&&model==0&&!airborne&&hull<.1f)body.rubber*=1.f+.55f*sat((body.pace()-18.f)/60.f);
  const float worn=fragile?.72f+.28f*health/100.f:1.f; // A battered engine pulls less.
  const float pull=parts.power()*worn,reach=parts.reach(),stopping=car.braking*parts.stop();
  float thrust=0,stop=0;
  retry=std::max(0.f,retry-dt);
  // Nose against a tree with the throttle held: roll back and turn away.
  if(backing>0&&(!gas||brake||(std::abs(offset)<9.f&&!real())))backing=0;
  if(backing>0){
   backing-=dt;gas=false;steer=-escape;
   if(body.u>-4.2f)thrust=-9.f;
  }else
  if(brake&&body.u<=.4f&&!gas){
   // Held at a standstill, the pedal selects reverse.
   brakeTime+=dt;
   if(body.u>-.05f&&brakeTime<BackHold)body.u=0;
   else thrust=-8.f*sat((BackTop+body.u)*.7f,-1.f,1.f);
  }else{
   if(!brake)brakeTime=0;
   if(brake)stop=stopping;
   else if(gas&&body.u<-1.f)stop=stopping;
   else if(gas){
    const float v=std::max(0.f,body.u);
    // More power raises both the shove and the speed where it runs out.
    const float w=v/reach;
    float next=reach*(car.production()?car.throttle(w,dt*pull/reach,0):advance(w,boosting?car.boostedTop:car.top,dt*pull/reach*(boosting?car.boostAccel:car.accel)));
    if(gearbox.manual)next=gearbox.drive(v,next,dt,true);
    thrust=(next-v)/dt;
   }else{
    const float v=std::abs(body.u);
    stop=std::min(v/dt*.5f,.9f+.00045f*v*v);
    if(gearbox.manual&&body.u>0)stop+=(body.u-gearbox.drive(body.u,body.u,dt,false))/dt;
   }
  }
  // And for a sharp bend it takes the speed off by itself, to what its tyres can hold.
  if(real()&&model==0&&!airborne&&hull<.1f&&!brake&&std::abs(steer)>.40f){
   const float safe=150.f-98.f*sat((std::abs(steer)-.40f)/.45f);if(body.u>safe){thrust=std::min(thrust,0.f);stop=std::max(stop,std::min(26.f,4.f+(body.u-safe)*.9f));}}
  quiet=std::max(0.f,quiet-dt);
  // With another car on the nose there is no racing on, only shoving.
  if(pushing>0){pushing-=dt;if(body.u>6.f){thrust=0;stop=std::max(stop,7.f);}}
  // Against a kerb, turning further into it would only hold the car there.
  if(kerbTime>0){
   kerbTime-=dt;
   if(steer*kerbSide>0)steer*=body.pace()<14.f?0.f:.35f;
   if(body.input*kerbSide>0)body.input*=std::exp(-14.f*dt);
  }
  const bool lifted=boat()||(real()&&airborne&&gliding);
  if(lifted)craft(dt,steer,thrust,stop,hand,gas,brake);else body.tick(dt,steer,thrust,stop,hand);
  if(body.pace()<.12f&&!gas&&(thrust==0)){body.u=body.w=body.r=0;}
  parked=std::abs(body.u)<.12f&&!gas;
  // With the wheel let go, a nearly straight car settles onto the road.
  if(!lifted&&std::abs(steer)<.07f&&body.u>8.f&&std::abs(body.angle())<.08f&&std::abs(offset)<10.f){
   const float astray=rad(track-angle);
   if(std::abs(astray)<.24f)heading+=sat(astray*1.5f,-.16f,.16f)*dt;
  }
  heading=rad(heading+body.r*dt);
  if(real()){realStep(dt,steer,asked,pedal,brake);return;}
  // Velocity over the ground, then into the straightened road coordinates.
  float vX=body.u*std::sin(heading)+body.w*std::cos(heading);
  float vZ=body.u*std::cos(heading)-body.w*std::sin(heading);
  const auto bend=Bends::sample(x,z,regionX,regionZ);
  const float det=1.f/std::max(.2f,1.f-bend.dx*bend.dz);
  auto flat=[&](float a,float b,float& p,float& q){p=(a-bend.dx*b)*det;q=(b-bend.dz*a)*det;};
  float p,q;flat(vX,vZ,p,q);
  double X=sx+p*dt,Z=sz+q*dt;
  float hx,hz;flat(std::sin(heading),std::cos(heading),hx,hz);
  angle=std::atan2(hx,hz);
  float nx,nz;
  scraping=false;
  // In open country nothing but the things that stand there is in the way.
  const bool held=confined(float(X),float(Z));
  if(held&&!Wild::open(float(X),float(Z),regionX,regionZ)&&Wild::open(float(sx),float(sz),regionX,regionZ)){
   float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
   if(std::abs(off)>13.5f){
    // The shore, or the back of a town: no way in except by the road.
    if(body.pace()>3.f)knock(body.pace()*.6f,std::sin(angle),std::cos(angle));
    X=sx;Z=sz;body.u*=-.15f;body.w=body.r=0;
   }
  }
  if(!held)wild(dt,steer,gas,X,Z);else dirt=std::max(0.f,dirt-4.f*dt);
  const float over=held?overKerb(float(X),float(Z),angle,nx,nz,true):-1.f;
  if(over>0){
   X-=nx*over;Z-=nz*over;
   // The kerb's direction as drawn.
   float gx=nx+bend.dx*nz,gz=nz+bend.dz*nx;
   const float gl=1.f/std::max(.01f,std::hypot(gx,gz));gx*=gl;gz*=gl;
   const float into=vX*gx+vZ*gz;
   if(into>0||(gas&&body.pace()<3.f)){
    // The kerb takes the speed that went into it. What runs along it stays,
    // and the car is turned parallel, so it can always drive on.
    const float f=std::sin(heading),g=std::cos(heading);
    float tx=-gz,tz=gx;
    float facing=f*tx+g*tz;
    if(std::abs(facing)<.12f&&std::abs(steer)>.1f)facing=(g*tx-f*tz)*steer;
    // Nose first against the end of a block: turn towards the open road.
    if(std::abs(facing)<.62f){
     float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
     const float inward=(off<0?1.f:-1.f)*(tx*std::cos(road)-tz*std::sin(road));
     facing+=.8f*inward;
    }
    if(facing<0){tx=-tx;tz=-tz;}
    float along=vX*tx+vZ*tz;
    const float hard=std::max(0.f,into);
    along-=std::copysign(std::min(std::abs(along),.22f*hard*float(hard>1.5f)+(body.pace()>5.f?3.f*dt:0.f)),along);
    const float off=rad(std::atan2(tx,tz)-heading),rate=1.3f+.16f*hard;
    if(gas||body.pace()>1.f)heading=rad(heading+sat(off,-rate*dt,rate*dt));
    body.r=0;body.u=along;body.w=0;
    if(gas&&std::abs(off)>.5f)body.u=std::min(body.u,2.5f);
    kerbTime=.4f;kerbSide=(g*gx-f*gz)>0?1.f:-1.f;
    scraping=body.pace()>4.f;
    if(scraping&&frame%7==0)burst(x+nx*1.1f,.35f,z+nz*1.1f,sun,2);
    if(into>2.2f)knock(into,nx,nz);
   }
  }
  // A last resort that needs no reason: whoever holds the throttle for most of
  // a second without moving is eased back towards the lane, facing along it.
  // Not against another car: that one gives way, and a wheel that turns by
  // itself is the last thing one wants. In a fight only after a long while.
  if(!held&&pedal&&!brake&&backing<=0){
   pinned=pushing>0?0.f:body.pace()<1.f?pinned+dt:std::max(0.f,pinned-dt*2.f);
   if(pinned>(armed?5.f:.65f)){
    // Twice in a row at the same spot: try the other side, and further.
    const bool again=retry>0;
    if(again)escape=-escape;else if(std::abs(asked)>.25f)escape=std::copysign(1.f,asked);
    backing=again?1.7f:1.05f;retry=6.f;pinned=0;
    attempts=again?attempts+1:0;
    if(attempts>=3){
     // Wedged for good: back to the nearest road.
     float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
     const float way=std::cos(heading-road)<0?road+RoadPi:road,keep=std::cos(way-road)*3.f;
     X-=(off-keep)*std::cos(road);Z+=(off-keep)*std::sin(road);
     heading=Bends::sample(float(X),float(Z),regionX,regionZ).heading(way);angle=way;
     backing=retry=0;attempts=0;rescued++;dirt=0;body.u=2;body.w=body.r=0;
    }
   }
  }else if(held)pinned=gas&&!brake&&body.pace()<.8f?pinned+dt:std::max(0.f,pinned-dt*3.f);
  if(held&&pinned>.7f){
   float off,road,half;roadAt(float(X),float(Z),off,road,half,regionX,regionZ);
   const float way=std::cos(angle-road)<0?road+RoadPi:road,step=(off<0?1.f:-1.f)*std::min(2.4f*dt,std::abs(off));
   X+=step*std::cos(road);Z-=step*std::sin(road);
   heading=rad(heading+sat(rad(way-angle),-1.6f*dt,1.6f*dt));
   body.u=std::max(body.u,1.2f);
   if(pinned>3.f)pinned=0;
  }
  pavement(dt,steer,gas,X,Z);
  sx=X;sz=Z;x=float(sx);z=float(sz);
  speed=body.u;
  follow();
  if(checkAfter<=0){crossing();checkAfter=.067f;}
  checkAfter-=dt;
  if(junction>=0){
   junction=distanceToCrossing=(exitX-x)*std::sin(track)+(exitZ-z)*std::cos(track);
   if(junction<=0)crossing();
  }
  // Drifts earn points while the angle, the pace and the paint hold.
  const float slip=std::abs(body.angle()),pace=body.pace();
  if(slip>.20f&&pace>9.f&&!scraping&&impact<=0){
   driftTime+=dt;driftGap=0;driftScore+=dt*pace*std::min(slip,.8f)*11.f;
  }else if(driftTime>0){
   driftGap+=dt;
   if(driftGap>.55f){
    if(driftTime>.55f&&cruise)nearMiss.slide(driftScore);
    driftTime=driftScore=driftGap=0;
   }
  }
  impact=std::max(0.f,impact-dt);
 }
 // Something was hit at this closing speed, in the given direction.
 // Only a crash the player drove into costs points. Being hit does not.
 void knock(float closing,float nx,float nz,bool fault=true,bool car=false,const Thing& what=Thing{}){
  const float mx=touchX,mz=touchZ;touchX=touchZ=1e9f;
  // One crash is one knock, not a rattle.
  if(quiet>0&&closing<impactPower*1.25f)return;
  quiet=.35f;impacts++;faults+=fault;impactPower=closing;
  if(closing>4.f)burst(x+nx*1.2f,.5f,z+nz*1.2f,sun,std::min(24,int(closing*1.4f)));
  if(closing>7.f&&fault){
   flash=.22f;impact=.5f;driftTime=driftScore=driftGap=0;
   // Hitting things scores as well, but not the same wall over and over.
   if(cruise&&!car&&std::hypot(x-bumpX,z-bumpZ)>25.f){nearMiss.bonus(NearMiss::Bump,std::min(160.f,closing*6.f));bumpX=x;bumpZ=z;}
  }
  if(closing>2.f){dent(nx,nz,closing,what,mx<1e8f?mx:x,mz<1e8f?mz:z);if(closing>7.f)scatter(mx<1e8f?mx+nx:x+nx*1.6f,mz<1e8f?mz+nz:z+nz*1.6f,nx,nz,closing,coat);}
  if(closing>2.5f)hurt(toll(crushWork(closing,what)));
 }
 // Moves a traffic car aside. Its lane position goes along with it, so the
 // driver steers back to the lane afterwards.
 void shove(Entity& e,float X,float Z){
  if(real()){e.x+=X;e.z+=Z;return;}
  float nx,nz;
  e.x+=X;e.z+=Z;
  const float over=overKerb(e.x,e.z,e.dir,nx,nz);
  if(over>0&&over<4.f){e.x-=nx*over;e.z-=nz*over;X-=nx*over;Z-=nz*over;}
  const float f=std::sin(e.home),g=std::cos(e.home);
  e.lane+=X*g-Z*f;
  if(e.turnLeft>0)e.untilTurn-=(X*f+Z*g)*(e.speed<0?-1.f:1.f);
 }
 // Contact between the player and one traffic car: three discs along each
 // body. A crash costs the player speed. It never throws the car sideways,
 // and at walking pace the other car simply gives way.
 void collide(Entity& e){
  if(ghost||e.air>1.3f)return;
  const float pf=std::sin(angle),pg=std::cos(angle),ef=std::sin(e.dir),eg=std::cos(e.dir);
  float best=0,nx=0,nz=0,ea=0,pa=0;
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
   const float a=i*1.28f,b=j*1.28f;
   const float X=e.x+ef*b-x-pf*a,Z=e.z+eg*b-z-pg*a,d=std::hypot(X,Z);
   const float deep=1.96f-d;
   if(deep>best&&d>.01f){best=deep;nx=X/d;nz=Z/d;ea=b;pa=a;}
  }
  if(best<=0)return;
  const bool fresh=e.wreck<=0;
  if(e.wreck<=0){e.home=e.dir;e.kx=ef*e.speed;e.kz=eg*e.speed;e.spin=0;}
  const float vX=body.u*pf+body.w*pg,vZ=body.u*pg-body.w*pf;
  const float closing=(vX-e.kx)*nx+(vZ-e.kz)*nz,ahead=nx*pf+nz*pg;
  // Only the part straight back slows the player's position.
  const float back=body.pace()<5.f?0.f:.35f*best*std::max(0.f,ahead);
  x-=pf*back;z-=pg*back;sx=x;sz=z;
  shove(e,nx*(best-back*ahead),nz*(best-back*ahead));
  if(ahead>.55f)pushing=.12f;
  if(closing<=0)return;
  const float lateral=nx*std::cos(e.home)-nz*std::sin(e.home),facing=nx*std::sin(e.home)+nz*std::cos(e.home);
  if(closing<1.6f||(body.pace()<6.f&&closing<6.f)){
   // Pushing: the other car rolls along with the player.
   const float roll=facing*closing;
   e.kx+=roll*std::sin(e.home);e.kz+=roll*std::cos(e.home);
   e.wreck=std::max(e.wreck,.45f);
   return;
  }
  const float square=ahead*ahead,J=closing*.56f;
  if(ahead>0)body.u=std::max(std::min(body.u,0.f),body.u-J*square-closing*.36f*(1.f-square));
  else body.u+=std::min(3.f,J*square*.5f);
  body.w*=.2f;body.r*=.25f;speed=body.u;
  const float on=facing*J,side=sat(lateral*J*.22f,-2.2f,2.2f);
  e.kx+=on*std::sin(e.home)+side*std::cos(e.home);
  e.kz+=on*std::cos(e.home)-side*std::sin(e.home);
  e.spin=sat(e.spin-lateral*ea*J*.10f,-1.9f,1.9f);
  e.wreck=std::max(e.wreck,1.1f+std::min(.9f,closing*.03f));
  // Whose speed closed the gap? A hit from behind or from the side is not
  // the player's doing.
  const bool own=ahead>-.3f&&vX*nx+vZ*nz>.45f*closing;const int was=impacts;
  touchX=x+pf*pa;touchZ=z+pg*pa;knock(closing,nx,nz,own,true,Bumper);
  mark(e,e.x+ef*ea,e.z+eg*ea,-nx,-nz,closing,Bumper);
  if(own&&fresh&&cruise&&impacts>was)nearMiss.smash(closing); // Once for each car.
 }
 // A car that was hit rolls out, wobbles, and then drives on.
 bool wrecked(Entity& e,float dt){
  if(e.wreck<=0)return false;
  if(e.air>0||e.rise>0){
   e.rise-=9.81f*dt;e.air+=e.rise*dt;e.flip+=e.turn*dt;e.wreck=std::max(e.wreck,1.2f);
   if(e.air<=0){
    e.air=0;const float hit=-e.rise;
    if(hit>2.5f){e.rise=hit*.30f;e.turn*=.55f;scatter(e.x,e.z,0,0,hit*1.3f,0x26282b);burst(e.x,(real()?e.y-alt:0.f)+.3f,e.z,sun,14);mark(e,e.x,e.z,std::sin(e.dir+hit),std::cos(e.dir+hit),hit,Thing{1e9f,1.1f,.9f,1.2f});}
    else e.rise=0;
   }
  }else if(e.flip!=0){
   // It rocks to rest on its wheels or on its roof.
   const float level=std::round(e.flip/RoadPi)*RoadPi;e.flip+=(level-e.flip)*std::min(1.f,dt*7.f);e.turn=0;
  }
  const float f=std::sin(e.home),g=std::cos(e.home);
  float on=e.kx*f+e.kz*g,side=e.kx*g-e.kz*f;
  if(e.air<=0)on-=std::copysign(std::min(std::abs(on),5.5f*dt),on);side*=std::exp(-(e.air>0?0.f:3.5f)*dt);
  e.kx=on*f+side*g;e.kz=on*g-side*f;
  const float tilt=rad(e.dir-e.home);
  e.spin+=(-24.f*tilt-6.5f*e.spin)*dt;e.dir=rad(e.home+tilt+e.spin*dt);
  shove(e,e.kx*dt,e.kz*dt);
  e.braking=true;e.wreck-=dt;
  if(e.wreck<=0){
   const float sign=e.speed<0?-1.f:1.f;
   e.wreck=0;e.dir=e.home;e.spin=0;e.speed=sign*std::max(.01f,on*sign);
  }
  return true;
 }
 void traffic(int i,float dt,float dx,float dz){
  auto& e=cars[i];
  if(wrecked(e,dt))return;
  float u=std::sin(e.dir),v=std::cos(e.dir),sign=e.speed<0?-1.f:1.f;
  float speedNow=std::abs(e.speed);
  if(((frame+i)&7u)==0){
   float stop=stopLine(e.x,e.z,u*sign,v*sign);
   float pace=std::min(e.desired,std::sqrt(9.f*stop));
   float next=sign*(std::abs(e.target)>4?Inner:Outer);
   bool blocked=false,room=true;
   e.urgent=0;
   for(int j=0;j<activeCount();j++){
    const auto& other=cars[j];if(j==i||other.type!=0)continue;
    float X=other.x-e.x,Z=other.z-e.z;
    float along=sign*(u*X+v*Z),side=v*X-u*Z;
    if(along< -16||along>42)continue;
    if(std::abs(side+e.lane-next)<2.7f)room=false;
    if(along>0&&std::abs(side)<2.65f){
     float lead=std::abs(other.speed);
     if(other.crossing!=e.crossing)lead=0;
     if(along<9+speedNow*.72f){
      blocked=true;
      pace=std::min(pace,trafficLevel==3?follow(along,lead,speedNow):std::max(0.f,lead+(along-8-speedNow*.48f)*1.4f));
     }
    }
   }
   if(!e.crossing&&std::abs(e.target-e.lane)<.15f){
    float rel=(x-e.x)*u+(z-e.z)*v,lat=(x-e.x)*v-(z-e.z)*u;
    bool near=std::abs(rel)<std::max(34.f,std::abs(speed-e.speed)*1.25f);
    if(near&&std::abs(lat+e.lane-next)<2.5f)room=false;
    if(near&&std::abs(lat)<2.8f)blocked=true;
    // Nobody may run into the back of a player who has something to lose.
    if((trafficLevel==3||(cruise&&!launchTest))&&rel*sign>0&&rel*sign<60.f&&std::abs(lat)<2.6f)
     pace=std::min(pace,follow(rel*sign,std::max(0.f,speed*sign),speedNow));
    if(room&&blocked&&stop>45&&speedNow>2)e.target=next;
   }
   if(loose){
    const float rel=((x-e.x)*u+(z-e.z)*v)*sign,lat=(x-e.x)*v-(z-e.z)*u;
    const float wide=1.75f+1.2f*std::abs(std::sin(angle-e.dir));
    if(rel>0&&rel<62.f&&std::abs(lat)<wide){
     const float pull=(body.u*std::cos(angle-e.dir)-body.w*std::sin(angle-e.dir))*sign;
     const float lead=std::max(0.f,pull);
     pace=std::min(pace,follow(rel,lead,speedNow));
     // Brake as hard as it takes to stop short of the player, not more.
     if(speedNow>lead){
      const float need=(speedNow*speedNow-lead*lead)*.5f/std::max(.8f,rel-5.4f);
      if(need>6.f){e.urgent=std::min(42.f,need*1.35f);pace=std::min(pace,lead);}
     }
    }
   }
   e.pace=makeWay(e,u,v,sign,pace,speedNow,blocked);
  }
  e.braking=e.pace<speedNow-.5f||e.pace<1.f;
  speedNow=advance(speedNow,e.pace,dt*(speedNow>e.pace?std::max(e.urgent,trafficLevel==3?8.f:15.f):committed()?11.f:4.f));
  if(trafficLevel==3){
   float red=stopLine(e.x,e.z,u*sign,v*sign);
   if(red<1.5f&&speedNow>red*1.6f){speedNow=red*1.6f;e.braking=true;}
  }
  float len=dt*speedNow/Bends::stretch(e.x,e.z,e.dir,regionX,regionZ);
  float lateral=advance(e.lane,e.target,3.4f*dt)-e.lane;
  float delta=0;
  if(e.turnLeft>0&&e.untilTurn<=0)delta=std::min(e.turnLeft,len/6.f);
  float X=e.x+sign*len*std::sin(e.dir+delta*.5f)+v*lateral;
  float Z=e.z+sign*len*std::cos(e.dir+delta*.5f)-u*lateral;
  if(occupied(i,X,Z,u,v)){e.speed=sign*.01f;e.braking=true;return;}
  e.x=X;e.z=Z;e.lane+=lateral;e.speed=sign*std::max(speedNow,.01f);
  if(e.turnLeft>0){
   e.untilTurn-=len;e.turnLeft-=delta;e.dir=rad(e.dir+delta);
   if(e.turnLeft<=0){
    e.crossing=false;
    if(u*dx+v*dz<0){e.dir=rad(e.dir+RoadPi);e.speed=-e.speed;e.lane=e.target=-Inner;}
   }
  }
 }
 void burst(float X,float Y,float Z,uint32_t tint,int count=24){
  // Free driving throws the sparks along with the car.
  const float along=loose?body.u*.55f:0.f,s=std::sin(heading)*along,c=std::cos(heading)*along,wide=loose?7.f:16.f;
  for(int i=0;i<count;i++)sparks[head++%144]={X,Y,Z,(rng.next()-.5f)*wide+s,rng.next()*8-2,(rng.next()-.5f)*wide+c,.25f+rng.next()*.43f,tint};
 }

 void hit(float damage){
  if(inv>0)return;
  if(cruise){if(armed&&fragile){inv=.6f;hurt(damage*.35f);burst(x,.7f,z,rose);}return;}
  health=std::max(0.f,health-damage);inv=1.05f;flash=.37f;
  burst(x,.7f,z,rose);
 }
 void step(float dt,float steer,bool gas,bool brake,bool fire,bool benchmark=false){
  if(over||dt<=0)return;
  if(stall>0){gas=false;steer*=.4f;}
  steer=sat(steer,-1.f,1.f);
  clock+=dt;
  if(clock>=1000.f*RoadPi)clock-=1000.f*RoadPi;
  inv-=dt;cooldown-=dt;flash=std::max(0.f,flash-dt);laser-=dt;pulse-=dt;
  boosting=!profile().production()&&gas&&!brake&&boost>0&&!turn;
  if(boosting)boost=std::max(0.f,boost-10.f*dt);
  else if(!gas&&!profile().production())boost=std::min(100.f,boost+6.f*dt);
  const bool cornering=radius>0;
  const float before=speed;
  ++frame;advanceTime(dt);
  if(loose||real()){loose=true;freeStep(dt,steer,gas,brake,fire);}
  else{rolling=false;forwardStep(dt,steer,gas,brake);}
  rebase();
  if(cornering&&radius<=0)regroup();
  // A gear picked by hand limits the pull. Corners are driven for the player.
  if(!loose&&gearbox.manual&&cruise&&!launchTest&&radius<=0&&!turn&&!brake)speed=gearbox.drive(before,speed,dt,gas);
  const Way road=way();
  const float ux=std::sin(road.track),uz=std::cos(road.track);
  trip+=(loose?body.pace():std::abs(speed))*dt;meters=float(trip);
  for(auto& p:sparks)if(p.life>0){
   p.x+=p.vx*dt;p.z+=p.vz*dt;p.y+=p.vy*dt;p.vy-=15.f*dt;p.life-=dt;
  }
  float dx=std::sin(track),dz=std::cos(track);
  int target=-1;
  float closest=160;
  if(armed||fragile)fight(dt);else for(auto& f:fires)f.age+=dt;
  tumble(dt);if(loose)standing();
  if(real()){realTraffic(dt);if(cruise)nearMiss.tick(dt);return;}
  neighbours();
  for(int i=0;i<activeCount();i++){
   auto& e=cars[i];
   if(e.type==3){
    e.hp+=dt;
    if(e.hp>=0)spawn(i,195.f+75.f*rng.next());
    continue;
   }
   if(e.type==0&&cleared(e,dt)){spawn(i,195.f+75.f*rng.next());continue;}
   if(e.type==0)traffic(i,dt,ux,uz);
   else{
   float u=std::sin(e.dir),v=std::cos(e.dir);
   float drift=e.type==1?std::sin(clock*2+i)*1.6f:0;
   e.x+=dt*(u*e.speed+v*drift);e.z+=dt*(v*e.speed-u*drift);
   }
   float rx=e.x-x,rz=e.z-z;
   float forward=rx*dx+rz*dz,side=rx*dz-rz*dx;
   // In a corner the view sweeps over both streets. Keep their cars.
   const bool gone=radius>0?rx*rx+rz*rz>96100.f:
    forward<(loose?-96.f:-45.f)||forward>310.f||std::abs(side)>(e.crossing?loose?170.f:90.f:24.f);
   if(gone||(!(loose&&rx*rx+rz*rz<3600.f)&&!drivable(e.x,e.z,regionX,regionZ))){
    spawn(i,195.f+75.f*rng.next());continue;
   }
   if(radius>0)e.previous=0;
   else if(e.type==0&&!e.crossing){
    if(e.previous>0&&forward<=0&&e.speed>0&&speed>e.speed&&
       std::abs(side)>2.f&&std::abs(side)<15&&std::cos(e.dir-track)>.96f&&e.wreck<=0)passCount++;
    if(e.previous>0&&forward<=0&&cruise&&!ghost&&!launchTest&&e.wreck<=0&&std::abs(std::cos(e.dir-track))>.96f&&(!loose||std::cos(angle-track)>.90f)){
     const float along=e.speed*std::cos(e.dir-track);
     nearMiss.pass(std::abs(side),speed-along,speed,along<0);
    }
    e.previous=forward;
   }
   if(loose&&e.type==0){if(rx*rx+rz*rz<26.f)collide(e);continue;}
   if(e.type==1){
    if(forward>2&&forward<closest&&std::abs(side)<14){target=i;closest=forward;}
   }else if(std::abs(side)<1.88f&&std::abs(forward)<(e.type==2?2.8f:4.3f)){
    if(e.type==2){
     health=std::min(100.f,health+18.f);boost=std::min(100.f,boost+36.f);
     burst(e.x,.8f,e.z,ice);
    }else if(ghost&&cruise)continue;
    else if(cruise&&!launchTest&&committed()&&(radius>0||offset>-.5f)&&trafficLevel!=3){
     // Contact in a corner is nobody's fault. Neither car is stopped.
     continue;
    }else if(cruise&&!launchTest&&inv<=0&&speed-e.speed*std::cos(e.dir-track)>6.f){
     // Free drive has no damage. A collision costs speed, and sends the other flying.
     const float met=speed-e.speed*std::cos(e.dir-track);nearMiss.smash(met);dent(dx,dz,met,Bumper,x,z);mark(e,e.x,e.z,-dx,-dz,met,Bumper);scatter(x+dx*2.2f,z+dz*2.2f,dx,dz,met,coat);hurt(toll(crushWork(met,Bumper)));inv=1.f;flash=.3f;speed*=.55f;boosting=false;
     burst(e.x,.7f,e.z,rose);
     if(trafficLevel==3)continue;
    }else if(trafficLevel==3)continue;
    else if(!cruise)hit(18);
    spawn(i,195.f+75.f*rng.next());
   }
  }
  if(cruise){nearMiss.tick(dt);if(!armed)return;}
  // One visible missile at a time. The marked position is fixed at launch
  // so changing either lane or speed can avoid the impact.
  if(warning>0){
   warning-=dt;
   if(warning<=0){
    burst(impactX,.65f,impactZ,sun);
    if(std::abs((impactX-x)*dz-(impactZ-z)*dx)<2.f&&
       std::abs((impactX-x)*dx+(impactZ-z)*dz)<4.75f)hit(24);
   }
  }
  if(target>=0){
   auto& e=cars[target];
   if(closest<=67.f&&pulse<=0){
    enemyX=e.x;enemyZ=e.z;warning=.72f;pulse=2.1f;
    impactX=x+dx*speed*warning;impactZ=z+dz*speed*warning;
   }
   if(fire&&!cruise&&cooldown<=0){
    cooldown=.118f;laser=.078f;
    aimX=e.x;aimY=2.49f+.14f*std::sin(clock*3+target);aimZ=e.z;
    if(--e.hp<=0){kills++;burst(e.x,aimY,e.z,sun);spawn(target,200.f+63.f*rng.next());}
   }
  }
  if(cruise)return;
  if(benchmark){
   if(health<=0||kills>=10)health=100;
   if(kills>=10)kills=0;
   return;
  }
  won=kills>=10&&health>0;over=won||health<=0;
 }
 // Hands-free cruising for the power test: keep to the emptier forward lane.
 // The result stays below the threshold that would request a turn.
 float laneKeeping()const{
  const float dx=std::sin(track),dz=std::cos(track);
  float room[2]={400.f,400.f};bool blocked[2]={false,false};
  static constexpr float lanes[2]={Inner,Outer};
  for(int i=0;i<slots;i++){
   const auto& e=cars[i];if(e.type)continue;
   const float X=e.x-x,Z=e.z-z,ahead=X*dx+Z*dz,lane=X*dz-Z*dx+offset;
   for(int k=0;k<2;k++)if(std::abs(lane-lanes[k])<2.6f){
    if(ahead>0)room[k]=std::min(room[k],ahead);
    if(ahead>-9.f&&ahead<9.f)blocked[k]=true;
   }
  }
  const int now=offset>4.6f?1:0,other=1-now;
  const int want=room[now]<70.f&&room[other]>room[now]+15.f&&!blocked[other]?other:now;
  return sat((lanes[want]-offset)*.5f,-.39f,.39f);
 }
 // Brake for a slower car while the other lane is taken.
 bool laneBrake()const{
  if(speed<7.f)return false;
  const float dx=std::sin(track),dz=std::cos(track);
  for(int i=0;i<slots;i++){
   const auto& e=cars[i];if(e.type)continue;
   const float X=e.x-x,Z=e.z-z,ahead=X*dx+Z*dz,side=X*dz-Z*dx;
   const float closing=speed-e.speed*std::cos(e.dir-track);
   if(ahead>0&&std::abs(side)<2.4f&&closing>0&&ahead<9.f+closing*1.1f)return true;
  }
  return false;
 }
 void handsFree(float dt){
  parked=false;
  step(dt,laneKeeping(),false,laneBrake(),false);
 }
 void autoDrive(float dt){
  step(dt,.54f*std::cos(clock*1.36f),true,false,true,true);
 }
 // Splinters and tracers. They are seen but not traced: one round is a line
 // tens of metres long, and every ray near it would have to look at it.
 void flying(Batch& out)const{
  out.clear();
  // Rubble below broken walls, the newest first. It falls when the wall breaks.
  int left=96;for(size_t turn=0;turn<breaches.size()&&left>0;turn++){
   const auto& b=breaches[(size_t(broke)+breaches.size()*2-1-turn)%breaches.size()];if(b.age>1e3f||std::hypot(b.x-x,b.z-z)>90.f||b.w<=0)continue;
   const float lift=real()?alt:0.f,tx=b.nz,tz=-b.nx;const int n=std::min(left,int(9+b.w*4.5f));left-=n;
   for(int i=0;i<n;i++){
    uint32_t h=b.seed*2654435761u+uint32_t(i)*0x9E3779B9u;auto u=[&]{h^=h<<13;h^=h>>17;h^=h<<5;return float(h>>8)/16777216.f;};u();u();
    const float size=(.14f+.36f*u()*u())*(b.w>4?1.4f:1.f),flat=.45f+.4f*u(),a=u()*6.28f,side=(u()+u()-1.f)*b.w*.62f,away=.12f+u()*u()*(.5f+.32f*b.w),from=b.y+(u()-.5f)*b.h*.8f,rest=b.floor+size*flat*.42f+std::max(0.f,.34f-away*.45f)*u()*.8f;
    const float t=b.age,fall=from+.8f*t-4.9f*t*t,y=std::max(rest,fall),go=sat(t*2.2f);
    const uint32_t tone[]={0x8d857a,0x9b9387,0x7a4a3a,0x86503d,0xa39c90,0x6e6a64};
    box(out,b.x+tx*side+b.nx*(.05f+away*go),y-lift,b.z+tz*side+b.nz*(.05f+away*go),size,size*flat,size*(.7f+.6f*u()),tone[int(u()*5.99f)],0,a+(y>rest?t*7.f:0.f),(u()-.5f)*.9f);
   }
  }
  for(const auto& q:shards)if(q.life>0)box(out,q.x,q.y-(real()?alt:0.f),q.z,q.w,q.h,q.d,q.rgb,0,q.a,q.b);
  const float dx=std::sin(angle),dz=std::cos(angle);
  if(laser>0&&armed)for(int s:{-1,1}){
   const float X=x+dx*2.12f+s*dz*.5f,Z=z+dz*2.12f-s*dx*.5f,low=muzzle;
   {
    // A round is only seen as a streak somewhere on its way.
    const float t=.12f+.60f*std::fmod(shots*.37f+(s>0?.5f:0.f),1.f),u=std::min(1.f,t+.26f),px=X+(aimX-X)*t,py=low+(aimY-low)*t,pz=Z+(aimZ-Z)*t;
    const float ex=X+(aimX-X)*u,ey=low+(aimY-low)*u,ez=Z+(aimZ-Z)*u,L=std::hypot(ex-px,ez-pz);
    box(out,(px+ex)*.5f,(py+ey)*.5f,(pz+ez)*.5f,.035f,.035f,std::hypot(L,ey-py),0xffd890,3,std::atan2(ex-px,ez-pz),std::atan2(ey-py,L));continue;
   }
  }
 }
 void dynamic(Batch& out,bool coachbuilt=false,bool customTraffic=false)const{
  out.clear();
  auto vehicle=[&](float X,float Z,float a,uint32_t paint,bool player){
   auto part=[&](float px,float py,float pz,float w,float h,float len,uint32_t col,uint32_t mat=4,float slope=0.f){
    box(out,X+px*std::cos(a)+pz*std::sin(a),py,Z+pz*std::cos(a)-px*std::sin(a),w,h,len,col,mat,a,slope);
   };
   part(0,.12f,0,2.17f,.03f,4.68f,0x101421,6);
   part(0,.4f,0,2.05f,.42f,4.36f,0x10162a);
   part(0,.72f,0,2.13f,.48f,4.21f,paint);
   part(0,1.07f,.04f,1.76f,.47f,2.19f,0x152942,5);
   part(0,1.336f,.06f,1.64f,.085f,1.73f,paint);
   part(0,1.115f,-1.27f,1.74f,.075f,.99f,0x172738,5,.43f);
   part(0,1.085f,1.32f,1.73f,.069f,1.13f,0x18374a,5,-.42f);
   part(0,.676f,-2.114f,2.095f,.47f,.085f,0x10101d);
   part(0,.815f,-2.17f,1.97f,.059f,.04f,rose,3);
   part(0,.53f,-2.18f,.52f,.17f,.04f,0xfce8b7,3);
   for(int s:{-1,1}){
    for(int j:{-1,1}){
     part(s*1.02f,.396f,j*1.34f,.25f,.74f,.78f,0x0b0d18);
     part(s*1.155f,.398f,j*1.34f,.04f,.42f,.43f,0x445069);
    }
    part(s*.855f,1.124f,-1.27f,.088f,.095f,.99f,paint,4,.43f);
    part(s*.965f,.824f,-1.36f,.24f,.32f,1.25f,paint);
    part(s*.78f,.697f,-2.17f,.42f,.098f,.054f,rose,3);
    part(s*.76f,.345f,-2.167f,.34f,.128f,.06f,0x677184);
    part(s*.77f,.858f,2.14f,.48f,.098f,.06f,ice,3);
    if(player){
     part(s*.71f,1.078f,-1.95f,.074f,.32f,.17f,0x1a2030);
     part(s*1.08f,1.22f,-1.96f,.055f,.232f,.44f,paint);
     if(boosting)part(s*.76f,.35f,-2.72f,.198f,.079f,1.14f,ice,3);
    }
   }
   if(player){
    part(0,1.239f,-1.946f,2.19f,.083f,.364f,0x151d2c);
    part(0,1.239f,-2.137f,2.12f,.026f,.03f,ice,3);
    for(int i=-3;i<=3;i++)part(i*.16f,.274f,-2.07f,.028f,.21f,.34f,0x202941);
   }
  };

  if(!coachbuilt)vehicle(x,z,angle,0xff5931,true);
  float dx=std::sin(angle),dz=std::cos(angle);
  constexpr uint32_t paints[]={0x467cad,0xeb8863,0x544c81,0xaebbc4,0x8c2c59,0x25968f};
  for(int i=0;i<Count;i++){
   const auto& e=cars[i];float X=e.x,Z=e.z,a=e.dir;
   float d=(X-x)*dx+(Z-z)*dz;
   if(d< -7.f||d>245.f)continue;
   if(!customTraffic&&e.type==0)vehicle(X,Z,a+(e.speed<0?RoadPi:0),paints[i%6],false);
   if(e.type==2){
    float Y=1.f+.18f*std::sin(clock*2.6f+i);
    box(out,X,Y,Z,.96f,.21f,.22f,ice,3,a);
    box(out,X,Y,Z,.21f,.96f,.22f,ice,3,a);
    box(out,X,.12f,Z,.92f,.06f,.92f,0x52ffac,3,clock*2);
   }
   if(e.type==1){
    float Y=2.49f+.14f*std::sin(clock*3+i);
    float u=std::sin(a),v=std::cos(a);
    box(out,X,Y,Z,1.51f,.69f,1.4f,0x2b2949,4,a);
    box(out,X-u*.71f,Y,Z-v*.71f,1.36f,.21f,.16f,rose,3,a);
    for(int s:{-1,1}){
     box(out,X+s*1.01f*v,Y,Z-s*1.01f*u,.75f,.22f,.96f,0x431e3a,4,a);
     box(out,X+s*1.19f*v,Y+.27f,Z-s*1.19f*u,1.41f,.074f,.22f,rose,3,clock*18);
    }
   }
  }
  if(warning>0){
   float u=enemyX-impactX,v=enemyZ-impactZ,t=sat(warning/.72f);
   float a=std::atan2(u,v),length=std::hypot(u,v);
   for(int i=0;i<12;i++){
    float p=(i+.5f)/12*t;
    box(out,impactX+u*p,.135f,impactZ+v*p,.18f,.06f,length*t/21.f+.04f,rose,3,a);
   }
   box(out,impactX+u*t,.52f+2.f*t,impactZ+v*t,.32f,.29f,1.3f,rose,3,a);
   for(int s:{-1,1})box(out,impactX,.136f,impactZ,.15f,.04f,3.3f,rose,3,angle+s*.7854f);
  }
  if(laser>0&&!armed)for(int s:{-1,1}){
   const float wide=.85f,ahead=1.7f,low=1.f;
   const float X=x+dx*ahead+s*dz*wide,Z=z+dz*ahead-s*dx*wide;
   const float L=std::hypot(aimX-X,aimZ-Z),dy=aimY-low;
   box(out,(X+aimX)*.5f,(aimY+low)*.5f,(Z+aimZ)*.5f,.074f,.075f,std::hypot(L,dy),
       ice,3,std::atan2(aimX-X,aimZ-Z),std::atan2(dy,L));
  }
  if(!loose)for(const auto& p:sparks)if(p.life>0&&p.y>0)
   box(out,p.x,p.y,p.z,.115f,.12f,.4f,p.tint,3,p.life*18);
 }
};
}
