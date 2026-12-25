#pragma once
#include "RoadSim.h"

namespace ND {

// Timed runs on the existing, closed city, bridge and mountain roads.
// Distances are measured along the centre line, metres to the right positive.
struct Stage {
 int id=-1,passed=0,missed=0;
 float length=0,progress=0,elapsed=0,finish=0,trap=0;
 static constexpr float lane=4.5f,tolerance=3.25f,penalty=2.f;

 int count()const{return id==0?6:id==1?8:id==2?16:0;}
 float nextDistance()const{
  int n=passed+missed;
  return std::max(0.f,(n<count()?gate(n):length)-progress);
 }
 float nextLane()const{
  int n=passed+missed;
  return n<count()?target(n):0.f;
 }
 void start(Game& g,int course){
  if(course<0||course>2)return;
  *this=Stage{};
  id=course;
  length=id==0?800.f:id==1?1600.f:float(bendAt(2)+bend+950.);
  const auto p=mark(0);
  g.cruise=true;
  g.trafficLevel=0;
  g.teleport(p.x+(id==0?2:0),p.z-(id==0?0:2),p.yaw,0,0);
  g.launchTest=true;
  g.parked=true;
  g.speed=0;
  g.setTime(id==0?22.f:id==1?18.f:6.f,false);
 }

 void tick(Game& g,float dt,float steer,bool gas,bool brake){
  if(id<0||finish>0||!g.launchTest||!std::isfinite(dt)||dt<=0)return;
  if(timer==0&&(!gas||brake))return;
  if(!std::isfinite(steer))steer=0;
  dt=std::min(dt,60.f);
  const int n=int(std::ceil(dt*240.f));
  const float h=dt/n;
  for(int i=0;i<n;i++){
   const double x=g.sx,z=g.sz,trip=g.trip;
   const float speed=g.speed,side=g.offset;
   g.step(h,steer,gas,brake,false);
   const Sample sample=measure(g.sx,g.sz);
   const double end=std::max(distance,sample.s);
   // Resolve an optical gate at the precise instant the vehicle centre
   // intersects its plane, even during a fast change of lane.
   auto fraction=[&](double s){return std::clamp((s-distance)/(end-distance),0.,1.);};
   auto across=[&](double t){return float(side+(sample.offset-side)*t);};
   int k=passed+missed;
   if(k<count()&&end>=gate(k)){
    if(std::abs(across(fraction(gate(k)))-target(k))<=tolerance){
     hits|=1u<<k;
     ++passed;
    }else ++missed;
   }
   bool done=end>=length;
   double t=done?fraction(length):1.;
   timer+=h*t;
   elapsed=float(timer);
   distance=done?length:end;
   progress=float(distance);
   g.offset=across(t);
   if(done){
    trap=float((speed+(g.speed-speed)*t)*3.6);
    finish=elapsed+penalty*missed;
    // Freeze exactly on the timing strip. Wheel travel stays physical and
    // can differ from the official length when taking a wide line.
    g.sx=x+(g.sx-x)*t;g.sz=z+(g.sz-z)*t;g.rebase();
    g.trip=trip+(g.trip-trip)*t;
    g.meters=float(g.trip);
    g.parked=true;g.boosting=false;g.vx=0;g.speed=0;
    return;
   }
  }
 }

 // Append only the immediate approach, with a hard bound independent of
 // course length. Neither a second map nor a second traffic pool is needed.
 void track(Batch& out)const{
  if(id<0)return;
  const int n=passed+missed;
  if(progress<25.f)banner(out,false);
  for(int k=std::max(0,n-1);k<std::min(count(),n+3);k++){
   const float s=gate(k);
   if(s<progress-12.f||s>progress+625.f)continue;
   const float centre=target(k);
   const uint32_t tint=k<n?((hits&(1u<<k))?green:red):centre<0?cyan:amber;
   Frame f(out,mark(s));
   f.arch(tint);
   f.add(centre,5.21f,-.08f,2*tolerance,.27f,1.07f,tint);
   f.add(centre,.036f,0,2*tolerance,.024f,.51f,tint);
   for(int sign:{-1,1}){
    float edge=centre+sign*tolerance;
    // The inner uprights are thin projected light, never solid posts.
    f.add(edge,2.64f,0,.071f,5.2f,.075f,tint);
    f.add(edge,.039f,-4,.17f,.026f,8,tint);
    f.add(edge,5.84f,-.56f,.33f,.86f,.125f,tint);
   }
   // Arrowheads over the other lane point towards the opening. Repeated
   // forward arrows on the road remain visible from the bonnet camera.
   float dir=centre<0?-1.f:1.f;
   for(int a=0;a<3;a++)for(int sign:{-1,1}){
    f.add(-centre+dir*(a-1)*1.56f,5.91f+sign*.245f,-.604f,
          .12f,.19f,1.2f,tint,3,Quarter,-dir*sign*.44f);
    f.add(centre+sign*.75f,.045f,-4.4f-a*4.2f,.26f,.018f,1.91f,tint,3,-sign*.956f);
   }
  }
  if(length-progress<520.f)banner(out,true);
 }

private:
 double timer=0,distance=0;
 uint32_t hits=0;
 static constexpr float cityZ=-48.f,bridgeX=35050.f,hillX=-30000.f;
 static constexpr double radius=125.,bend=392.69908169872415; // pi * 125 m
 static constexpr double bendAt(int k){return 950.+k*(750.+bend);}
 static constexpr float target(int k){return (k&1)?lane:-lane;}
 float gate(int k)const{
  // Keep banners clear of overhead city signs and bridge pylons.
  static constexpr float city[]={100,197,337,442,598,694};
  static constexpr float bridge[]={148,288,476,663,876,1026,1281,1488};
  static constexpr float hill[]={175,425,682,886,float(bendAt(0)+bend*.5),
    1498,1752,1980,float(bendAt(1)+bend*.5),
    2630,2898,3120,float(bendAt(2)+bend*.5),3800,4090,4400};
  return id==0?city[k]:id==1?bridge[k]:hill[k];
 }
 struct Sample {double s,offset;};
 struct Point {float x,z,yaw;};
 // The three semicircles have distinct half-planes. Recover their exact
 // angle rather than accumulating driven metres, which depend on the lane.
 Sample measure(double x,double z)const{
  if(id==0)return {z-cityZ,x};
  if(id==1)return {x-bridgeX,-z};
  double u=x-hillX;
  if(u>1000.||(u<250.&&z>375.&&z<875.)){
   int k=u<250.?1:z<625.?0:2;
   double sign=k==1?-1.:1.;
   double dx=sign*(u-(k==1?250.:1000.)),dz=z-(375.+250*k);
   return {bendAt(k)+radius*std::atan2(dx,-dz),sign*(std::hypot(dx,dz)-radius)};
  }
  if(z<375.)return {u-50.,250.-z};
  if(z<625.)return {bendAt(0)+bend+1000.-u,z-500.};
  if(z<875.)return {bendAt(1)+bend+u-250.,750.-z};
  return {bendAt(2)+bend+1000.-u,z-1000.};
 }
 Point mark(double s)const{
  if(id==0)return {0,cityZ+float(s),0};
  if(id==1)return {bridgeX+float(s),0,Quarter};
  if(s<bendAt(0))return {hillX+50+float(s),250,Quarter};
  for(int k=0;k<3;k++){
   double t=s-bendAt(k);
   float sign=k==1?-1.f:1.f,anchor=k==1?250.f:1000.f;
   if(t<bend){
    double theta=t/radius;
    return {hillX+anchor+sign*float(radius*std::sin(theta)),
            375.f+k*250-float(radius*std::cos(theta)),sign*(Quarter-float(theta))};
   }
   if(k==2||s<bendAt(k+1))
    return {hillX+anchor-sign*float(t-bend),500.f+250*k,-sign*Quarter};
  }
  return {};
 }
 static constexpr uint32_t steel=0x20344c,back=0x0a1022,white=0xf1f8ff;
 static constexpr uint32_t cyan=0x26edff,amber=0xffaf2b,green=0x2cff84,red=0xff2258;
 struct Frame {
  Batch& out;
  Point p;
  float c,s;
  Frame(Batch& dst,Point at):out(dst),p(at),c(std::cos(at.yaw)),s(std::sin(at.yaw)){}
  void add(float x,float y,float z,float w,float h,float d,uint32_t rgb,
           uint32_t kind=3,float yaw=0,float slope=0)const{
   box(out,p.x+x*c+z*s,y,p.z-x*s+z*c,w,h,d,rgb,kind,p.yaw+yaw,slope);
  }
  void arch(uint32_t tint)const{
   for(int sign:{-1,1}){
    add(sign*9.4f,.52f,0,1.f,1.04f,1.49f,steel,4);
    add(sign*9.4f,3.34f,0,.64f,4.75f,.76f,steel,4);
    add(sign*9.4f,3.26f,-.414f,.18f,4.82f,.09f,tint);
   }
   add(0,5.94f,0,19.5f,1.22f,.93f,back,4);
   add(0,6.59f,0,19.56f,.103f,.98f,tint);
  }
 };
 void banner(Batch& out,bool goal)const{
  Frame f(out,mark(goal?length:0));
  uint32_t tint=goal?(finish>0?green:amber):(timer>0?green:cyan);
  f.arch(tint);
  f.add(0,5.31f,0,19.56f,.12f,1.f,tint);
  if(!goal){
   f.add(0,.035f,0,17.8f,.02f,.39f,cyan);
   for(int i=-2;i<=2;i++){
    f.add(i*1.42f,5.92f,-.54f,1.12f,1.04f,.18f,steel,4);
    f.add(i*1.42f,5.92f,-.68f,.81f,.78f,.14f,timer>0?green:red);
   }
  }else{
   f.add(0,.021f,0,18,.024f,2,back,6);
   for(int i=0;i<18;i++){
    float x=i-8.5f,sign=i%2?1.f:-1.f;
    f.add(x,.045f,sign*.5f,1,.016f,1,white,6);
    f.add(x,5.94f+sign*.272f,-.535f,1,.535f,.126f,white);
   }
  }
 }
};
} // namespace ND
