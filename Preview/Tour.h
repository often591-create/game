#pragma once
#include "RoadSim.h"

// Independent route mode. All coordinates use the caller's local metre
// frame. Sampling, vehicles and traffic never query the procedural city.
namespace ND {
struct Tour {
 float length=0,at=0,side=2;
 float leadIn=140,runOut=760;
 bool finished=false;
private:
 struct Point {double x,z;};
 struct Station {float x,z,a,limit;};
 struct Driver {
  double s=0;
  float lane=0,target=0,speed=0,desired=0;
  int sign=1;
  bool braking=false;
 };
 static constexpr int MaxAI=24;
 Driver ai[MaxAI]{};
 std::vector<Station> path;
 float spacing=1;
 double position=0;
 int count=0;
 float nextSpawn=0;
 Rng random{78393};
 static double distance(Point a,Point b){return std::hypot(a.x-b.x,a.z-b.z);}
 static double measure(const std::vector<Point>& p){
  double d=0;
  for(size_t i=1;i<p.size();i++)d+=distance(p[i-1],p[i]);
  return d;
 }
 // Resample by physical arc length. Keep both endpoints exactly, even
 // when the original waypoints have highly uneven spacing.
 static std::vector<Point> uniform(const std::vector<Point>& p,double total){
  int n=std::max(1,int(std::ceil(total/3.)));
  std::vector<Point> out(n+1);
  out.front()=p.front();out.back()=p.back();
  size_t j=1;
  double start=0,d=distance(p[0],p[1]);
  for(int i=1;i<n;i++){
   double s=total*i/n;
   while(j+1<p.size()&&(d<1.e-9||start+d<s)){
    start+=d;++j;d=distance(p[j-1],p[j]);
   }
   double t=d>1.e-9?std::clamp((s-start)/d,0.,1.):0.;
   out[i]={p[j-1].x+t*(p[j].x-p[j-1].x),p[j-1].z+t*(p[j].z-p[j-1].z)};
  }
  return out;
 }
 static void smooth(std::vector<Point>& p){
  // Two passes give a triangular filter. Reflect through the end points
  // to avoid shortening the first and last straight segments.
  int n=int(p.size())-1;
  auto src=p;
  for(int i=1;i<n;i++){
   double X=0,Z=0;
   for(int j=i-8;j<=i+8;j++){
    if(j<0){X+=2*src[0].x-src[-j].x;Z+=2*src[0].z-src[-j].z;}
    else if(j>n){X+=2*src[n].x-src[2*n-j].x;Z+=2*src[n].z-src[2*n-j].z;}
    else{X+=src[j].x;Z+=src[j].z;}
   }
   p[i]={X/17.,Z/17.};
  }
 }
 // A route provider can snap a start to a lay-by, then double back past
 // the same point. Join directly to the outbound leg when both ribbons
 // would occupy the same space. Retain the original endpoint.
 static void trimSpur(std::vector<Point>& p){
  if(p.size()<60)return;
  size_t best=14;
  for(size_t i=15;i<=40;i++)if(distance(p.front(),p[i])<distance(p.front(),p[best]))best=i;
  if(distance(p.front(),p[best])>=21)return;
  Point a=p[6],b=p[best+6],c=p[best-6],o=p.front();
  if((a.x-o.x)*(b.x-c.x)+(a.z-o.z)*(b.z-c.z)>=0)return;
  p.erase(p.begin()+1,p.begin()+best+10);
  p=uniform(p,measure(p));
 }
 // Where an endpoint lies beside an earlier leg, move that leg gently
 // away over ~160 m. Leave the finish gate on its requested coordinates.
 static bool separateEnd(std::vector<Point>& p){
  if(p.size()<48)return false;
  int n=int(p.size())-1,nearest=14;
  for(int i=15;i<std::min(301,n-12);i++)
   if(distance(p[0],p[i])<distance(p[0],p[nearest]))nearest=i;
  double gap=distance(p[0],p[nearest]);
  if(gap>=24||gap<.05)return false;
  Point shift{p[nearest].x-p[0].x,p[nearest].z-p[0].z};
  int span=std::min({27,nearest-1,n-nearest});
  for(int i=1-span;i<span;i++){
   double t=1.-double(i*i)/(span*span),k=t*t*(28.-gap)/gap;
   p[nearest+i].x+=shift.x*k;p[nearest+i].z+=shift.z*k;
  }
  return true;
 }
 // The inner edge of a 20 m road folds backwards at a radius below 10 m.
 // Relax only tight bends, leaving already drivable sections unchanged.
 static void easeTurns(std::vector<Point>& p){
  int n=int(p.size())-1;
  std::vector<double> weight(p.size());
  bool needed=false;
  for(int i=1;i<n;i++){
   auto a=p[i-1],b=p[i],c=p[i+1];
   double area=std::abs((b.x-a.x)*(c.z-b.z)-(b.z-a.z)*(c.x-b.x));
   if(area*30<=distance(a,b)*distance(b,c)*distance(a,c))continue;
   needed=true;
   for(int j=std::max(1,i-11);j<=std::min(n-1,i+11);j++){
    double t=1.-(j-i)*(j-i)/144.;
    weight[j]=std::max(weight[j],t*t);
   }
  }
  if(!needed)return;
  auto q=p;smooth(q);
  for(int i=1;i<n;i++){
   p[i].x+=weight[i]*(q[i].x-p[i].x);
   p[i].z+=weight[i]*(q[i].z-p[i].z);
  }
 }
 int index(float s,float& t)const{
  float q=sat(s,0.f,length)/spacing;
  int k=std::min(int(q),int(path.size())-2);
  t=s>=length?1.f:sat(q-k);
  return k;
 }
 float cap(float s)const{
  float t;int k=index(s,t);
  // Interpolate squared speed for constant deceleration down to zero.
  return std::sqrt(std::max(0.f,path[k].limit*(1-t)+path[k+1].limit*t));
 }
public:
 bool load(const std::vector<float>& xz){
  if(xz.size()<4||xz.size()>120000||xz.size()%2)return false;
  std::vector<Point> raw;raw.reserve(xz.size()/2);
  double total=0;
  for(size_t i=0;i<xz.size();i+=2){
   Point p{xz[i],xz[i+1]};
   if(!std::isfinite(p.x)||!std::isfinite(p.z)||std::abs(p.x)>125000||std::abs(p.z)>125000)return false;
   if(!raw.empty()){
    double d=distance(p,raw.back());
    if(d<.005)continue;
    total+=d;
    // The Java importer separately limits the provider's road distance
    // to 200 m..120 km. Match its allowance for projection rounding.
    if(total>121500.)return false;
   }
   raw.push_back(p);
  }
  if(total<190.)return false;
  auto work=uniform(raw,total);
  trimSpur(work);std::reverse(work.begin(),work.end());
  trimSpur(work);std::reverse(work.begin(),work.end());
  if(work.size()<35)return false;
  smooth(work);smooth(work);
  double arc=measure(work);
  if(arc<100||arc<total*.65)return false;
  auto p=uniform(work,arc);
  bool closeStart=separateEnd(p);std::reverse(p.begin(),p.end());
  bool closeFinish=separateEnd(p);std::reverse(p.begin(),p.end());
  easeTurns(p);
  double adjusted=measure(p);
  if(adjusted<100||adjusted<total*.65)return false;
  if(closeStart||closeFinish||std::abs(adjusted-arc)>.5){
   arc=adjusted;p=uniform(p,arc);
  }
  int n=int(p.size())-1;
  std::vector<Station> ready(p.size());
  float step=float(arc/n);
  for(int i=0;i<=n;i++){
   auto a=p[std::max(0,i-1)],b=p[std::min(n,i+1)];
   if(distance(a,b)<.001)return false;
   float dir=float(std::atan2(b.x-a.x,b.z-a.z));
   ready[i]={float(p[i].x),float(p[i].z),dir,0};
  }
  // A backwards braking pass sees bends hundreds of metres ahead.
  for(int i=n-1;i>=0;i--){
   int lo=std::max(0,i-2),hi=std::min(n,i+2);
   float curvature=std::abs(rad(ready[hi].a-ready[lo].a))/((hi-lo)*step);
   float corner=sat(13.f/std::max(.0001f,curvature),49.f,154.f*154.f);
   ready[i].limit=std::min(corner,ready[i+1].limit+46.f*step);
  }
  path.swap(ready);spacing=step;length=float(arc);
  leadIn=closeStart?12.f:140.f;runOut=closeFinish?10.f:760.f;
  finished=false;at=0;side=2;position=0;count=0;
  return true;
 }
 void pose(float s,float offset,float& x,float& z,float& angle)const{
  if(path.empty()){x=z=angle=0;return;}
  if(!std::isfinite(s))s=0;
  if(!std::isfinite(offset))offset=0;
  float t;int i=index(s,t);
  const auto& a=path[i];const auto& b=path[i+1];
  angle=rad(a.a+t*rad(b.a-a.a));
  x=a.x+t*(b.x-a.x)+offset*std::cos(angle);
  z=a.z+t*(b.z-a.z)-offset*std::sin(angle);
 }
 int target(const Game& g)const{
  if(!length)return 0;
  constexpr int limits[]={5,10,16,24};
  float f=TrafficClock::flow(TrafficClock::Centre,g.hour);
  return int(std::round(limits[std::clamp(g.trafficLevel,0,3)]*(.35f+.65f*f)));
 }
private:
 bool freeLane(int ignore,double s,float lane,float gap)const{
  for(int i=0;i<count;i++){
   auto& other=ai[i];
   if(i==ignore||std::abs(other.s-s)>gap)continue;
   if(std::abs(other.lane-lane)<2.7f||std::abs(other.target-lane)<2.7f)return false;
  }
  return true;
 }
 bool add(const Game& g,bool initial){
  int wanted=target(g);
  if(count>=wanted||count>=MaxAI)return false;
  for(int k=0;k<12;++k){
   float lanes[]={6,-2,2,-6};
   int id=initial?(count+k)%4:int(random.next()*4);
   float lane=lanes[id];
   int sign=lane<0?-1:1;
   float span=std::min(300.f,length-44.f);
   float s=22.f+span*(count/4+id*.2f)/((wanted+3)/4);
   if(!initial){
    if(length-at>210)s=std::min(length-4.f,at+215.f+random.next()*102);
    else if(at>84&&sign>0)s=at-57.f-random.next()*20.f;
    else continue;
   }
   if(s<1||s>length-1||std::abs(s-at)<10||!freeLane(-1,s,lane,14))continue;
   float pace=(g.trafficLevel==3?8.f:13.f)+(g.trafficLevel==3?7.f:16.f)*random.next();
   if(!initial&&s<at)pace=35;
   ai[count++]={s,lane,lane,pace,pace,sign,false};
   return true;
  }
  return false;
 }
 void publish(Game& g)const{
  g.slots=count;
  for(int i=0;i<count;i++){
   const auto& a=ai[i];auto& car=g.cars[i];car=Entity{};
   pose(float(a.s),a.lane,car.x,car.z,car.dir);
   car.type=0;car.speed=a.sign*std::max(.01f,a.speed);
   car.lane=a.lane;car.target=a.target;car.desired=a.desired;
   car.braking=a.braking;car.previous=float(a.s-position);
  }
  for(int i=count;i<Game::Count;i++)g.cars[i].type=3;
 }
 void cars(Game& g,float dt,double previous){
  int wanted=target(g);
  for(int i=0;i<count;i++){
   auto& a=ai[i];
   float pace=a.desired;
   float nearest=1e5f;
   for(int j=0;j<count;j++)if(i!=j){
    const auto& b=ai[j];float d=float((b.s-a.s)*a.sign);
    if(d<=0||std::abs(b.lane-a.lane)>2.7f)continue;
    nearest=std::min(d,nearest);
    pace=std::min(pace,Game::follow(d,b.speed,a.speed));
   }
   if(a.sign>0&&a.s<position&&std::abs(side-a.lane)<2.6f){
    float d=float(position-a.s);
    nearest=std::min(nearest,d);
    pace=std::min(pace,Game::follow(d,std::max(0.f,g.speed),a.speed));
   }
   bool nearPlayer=std::abs(a.s-position)<std::max(26.f,std::abs(g.speed-a.sign*a.speed)*1.35f);
   bool giveWay=nearPlayer&&std::abs(side-a.lane)<2.65f;
   if((giveWay||pace<a.speed-1.f)&&a.target==a.lane){
    float other=a.sign*(std::abs(a.lane)>4?2.f:6.f);
    if((!nearPlayer||std::abs(side-other)>2.65f)&&freeLane(i,a.s,other,14))a.target=other;
    // Accelerate out of a two-abreast group before merging, so a faster
    // driver behind us need not wait for two equal-speed cars indefinitely.
    else if(giveWay&&a.sign>0&&a.s>position&&nearest>34&&g.trafficLevel<3)
     pace=std::min(46.f,pace+18.f);
   }
   a.lane=advance(a.lane,a.target,dt*4.8f);
   a.braking=pace<a.speed-.4f||pace<.5f;
   a.speed=advance(a.speed,pace,(pace<a.speed?12.f:3.5f)*dt);
   float step=std::min(a.speed*dt,std::max(0.f,nearest-6.f));
   bool ahead=a.s>previous;
   a.s+=step*a.sign;
   if(ahead&&a.s<=position&&a.sign>0&&std::abs(side-a.lane)>2.3f)g.passCount++;
  }
  for(int i=count-1;i>=0;i--){
   double d=ai[i].s-position;
   if(ai[i].s<=0||ai[i].s>=length||d< -90||d>380)ai[i]=ai[--count];
  }
  nextSpawn-=dt;
  if(nextSpawn<=0){
   nextSpawn=.12f;
   if(count>wanted){
    int far=0;
    for(int i=1;i<count;i++)if(std::abs(ai[i].s-position)>std::abs(ai[far].s-position))far=i;
    ai[far]=ai[--count];
   }else if(count<wanted)add(g,false);
  }
 }
 void place(Game& g)const{
  pose(at,side,g.x,g.z,g.track);
  g.sx=g.x;g.sz=g.z;g.offset=side;g.meters=at;g.trip=position;
  g.angle=rad(g.track+sat(g.vx/(std::abs(g.speed)+15.f),-.19f,.19f));
 }
 void drive(Game& g,float dt,float steer,bool gas,bool brake){
  ++g.frame;
  g.phase+=double(dt)/TrafficClock::secondsPerHour;
  if(g.phase>=24.)g.phase-=24.;
  if(g.autoTime)g.hour=float(g.phase);
  g.clock=std::fmod(g.clock+dt,1000*RoadPi);
  if(finished)return;
  const auto& car=g.profile();
  g.speed=std::min(g.speed,car.boostedTop);
  g.boosting=!car.production()&&gas&&!brake&&g.boost>0;
  if(brake){
   g.speed=advance(g.speed,0,dt*car.braking*(car.production()?1.f:38.f/35.f));
   if(g.speed==0)g.parked=true;
  }else{
   if(gas)g.parked=false;
   float cruise=gas?(g.boosting?car.boostedTop:car.top):110.f/3.6f;
   float thrust=g.boosting?car.boostAccel:(gas?car.accel*(10.f/9.f):10.f);
   if(gas&&car.production())g.speed=car.throttle(g.speed,dt,steer);
   else g.speed=advance(g.speed,g.parked?0.f:cruise,dt*thrust);
  }
  float safe=cap(at);
  if(car.production())safe*=std::sqrt(car.braking/23.f);
  g.speed=std::min(g.speed,safe);
  if(g.speed<32.f)g.boosting=false;
  if(g.boosting)g.boost=std::max(0.f,g.boost-dt*10.f);
  else if(!gas&&!car.production())g.boost=std::min(100.f,g.boost+dt*6.f);
  float grip=sat(g.speed*.38f*car.steering,4.f,std::min(12.f,12.f*car.steering));
  g.vx=advance(g.vx,steer*grip,dt*37.f*car.steering);
  float nextSide=sat(side+dt*g.vx,-7.8f,7.8f);
  for(int i=0;i<count;i++){
   const auto& a=ai[i];
   float d=float(a.s-position);
   if(std::abs(d)<6.f&&std::abs(a.lane-nextSide)<2.35f&&std::abs(a.lane-nextSide)<std::abs(a.lane-side))nextSide=side;
   if(d>0&&a.sign>0&&std::abs(a.lane-nextSide)<2.3f&&d<10.f+g.speed*.45f)
    g.speed=std::min(g.speed,std::min(std::sqrt(a.speed*a.speed+48.f*std::max(0.f,d-6.f)),
                                     std::max(0.f,a.speed+2.f*(d-6.f))));
  }
  if(nextSide==side)g.vx=0;
  side=nextSide;
  double previous=position;
  position=std::min(double(length),position+double(g.speed)*dt);
  if(length-position<.012){
   position=length;finished=true;
   g.speed=0;g.vx=0;g.parked=true;g.boosting=false;
  }
  at=float(position);
  place(g);cars(g,dt,previous);
 }
public:
 int stationCount()const{return int(path.size());}
 float stepLength()const{return spacing;}
 void start(Game& g){
  int level=g.trafficLevel;
  float hour=g.hour;bool autoClock=g.autoTime;
  int selected=g.model;
  g=Game{};g.model=selected;g.trafficLevel=std::clamp(level,0,3);
  g.hour=hour;g.autoTime=autoClock;g.phase=hour;
  count=0;position=at=0;side=2;finished=path.empty();
  random.s=78393;nextSpawn=0;
  g.speed=finished?0.f:std::min(g.speed,cap(0));
  place(g);
  while(count<target(g)&&add(g,true)){}
  publish(g);
 }
 void sync(Game& g){
  count=at==0?0:std::min(count,target(g));
  while(count<target(g)&&add(g,at==0)){}
  publish(g);
 }
 void tick(Game& g,float dt,float steer,bool gas,bool brake){
  if(path.empty()||!std::isfinite(dt)||dt<=0)return;
  steer=std::isfinite(steer)?sat(steer,-1.f,1.f):0.f;
  float elapsed=std::min(dt,.25f);
  int n=int(std::ceil(elapsed*120));
  for(int i=0;i<n;i++)drive(g,elapsed/n,steer,gas,brake);
  publish(g);
 }
};
} // namespace ND
