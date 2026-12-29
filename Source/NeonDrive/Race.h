#pragma once
#include "RoadSim.h"

namespace ND {
// Events on the ordinary streets of a city. A route is a chain of blocks
// between crossings, worked out from a seed, so it is the same every time.
// Everything is in the straight road coordinates of the simulation.
struct Race {
 Race(){}   // See Game: a real constructor keeps GCC 13 working.
 enum Kind {None=-1,Versus=0,Sprint=1,Drift=2,Delivery=3,Passing=4};
 enum State {Idle=0,Grid=1,Running=2,Won=3,Lost=4};
 static constexpr int mostLegs=16,mostGates=40,rivalsMost=3;
 static constexpr float Corner=16.f,Sight=17.f;
 struct Leg {float x,z,dir,length,from;int turn;};   // turn: at its end
 struct Gate {float x,z,dir,at;int turn;};           // turn: the next one ahead
 struct Pose {float x,z,dir,bend;};
 struct Rival {
  float at=0,speed=0,side=Game::Inner,aim=Game::Inner,wide=0,done=0,skill=1,dirty=0,yaw=0;int model=1;bool braking=false;
 };
 int kind=None,state=Idle,legs=0,gates=0,next=0,laps=1,rivals=0,medal=0,place=0,tier=0;
 uint32_t seed=0;
 float length=0,count=0,clock=0,limit=0,par=0,score=0,cargo=100,progress=0,finish=0;
 float bronze=0,silver=0,gold=0;
 Leg leg[mostLegs]{};Gate gate[mostGates]{};Rival rival[rivalsMost]{};
 // Seen so far, to notice what the drive has added.
 float slide=0,gained=0;int passes=0,impacts=0,faults=0;
 bool routed()const{return kind==Versus||kind==Sprint||kind==Delivery;}
 bool active()const{return state==Grid||state==Running;}

 // ---- The way ---------------------------------------------------------
 bool lay(int city,int blocks){
  Rng r{seed*2654435761u+977u};
  const auto& town=WorldDetail::cities[city&3];
  const int reach=int(town.r/250.f)-3;
  auto inside=[&](int i,int j){return std::abs(i)<=reach&&std::abs(j)<=reach;};
  for(int attempt=0;attempt<60;attempt++){
   int i=int((r.next()*2-1)*std::min(reach-1,9)),j=int((r.next()*2-1)*std::min(reach-1,9)),d=int(r.next()*4)&3;
   static constexpr int dx[]={0,1,0,-1},dz[]={1,0,-1,0};
   std::vector<std::pair<int,int>> seen{{i,j}};
   legs=0;int left=blocks,previous=0;bool ok=true;float from=0;
   while(left>0&&ok){
    const int run=std::min(left,legs?1+int(r.next()*2.6f):2);
    Leg& l=leg[legs];
    l={town.x+250.f*i,town.z+250.f*j,d*Quarter,250.f*run,from,0};
    for(int k=0;k<run;k++){
     i+=dx[d];j+=dz[d];
     ok=ok&&inside(i,j)&&std::find(seen.begin(),seen.end(),std::make_pair(i,j))==seen.end();
     seen.push_back({i,j});
    }
    from+=l.length;left-=run;legs++;
    if(left>0){
     if(legs>=mostLegs){ok=false;break;}
     // Not three times the same way, which would close a circle.
     int t=r.next()<.5f?-1:1;if(t==previous&&r.next()<.7f)t=-t;
     previous=l.turn=t;d=(d+t+4)&3;
    }
   }
   if(!ok)continue;
   leg[legs-1].length-=110.f;          // The line lies in the last block.
   build();return true;
  }
  legs=0;return false;
 }
 // Distances along the way are measured with the corners cut round.
 static constexpr float saved(){return 2*Corner-Corner*RoadPi*.5f;}
 void build(){
  float at=0;
  for(int k=0;k<legs;k++){leg[k].from=at;at+=leg[k].length-(leg[k].turn?saved():0);}
  length=at;gates=0;
  for(int k=0;k<legs;k++){
   const Leg& l=leg[k];const float u=std::sin(l.dir),v=std::cos(l.dir);
   auto put=[&](float along){
    if(gates>=mostGates)return;
    gate[gates++]={l.x+u*along,l.z+v*along,l.dir,l.from+along,l.turn};
   };
   // One a little way into every street, one in the middle of long ones.
   if(k)put(48.f);
   if(l.length>520)put(l.length*.5f+(k?24.f:0.f));
   if(k==legs-1)put(l.length);
  }
  for(int k=0;k<gates;k++)gate[k].at=std::min(gate[k].at,length);
 }
 // A point on the way: at metres from the start, side metres to its right.
 Pose pose(float at,float side)const{
  int k=0;
  while(k+1<legs&&at>=leg[k+1].from+Corner)k++;
  // Inside a corner the point belongs to the arc between two streets.
  for(int e=std::max(0,k-1);e<=k&&e<legs;e++){
   const Leg& l=leg[e];if(!l.turn)continue;
   const float open=l.from+l.length-Corner;
   const float arc=Corner*RoadPi*.5f,t=at-open;
   if(t<0||t>arc)continue;
   const float u=std::sin(l.dir),v=std::cos(l.dir),s=float(l.turn),phi=t/Corner;
   // Centre of the arc: beside the end of this street, on the inside.
   const float ex=l.x+u*(l.length-Corner),ez=l.z+v*(l.length-Corner);
   const float cx=ex+v*Corner*s,cz=ez-u*Corner*s,R=Corner-s*side,a=l.dir+s*phi;
   return {cx-std::cos(a)*R*s,cz+std::sin(a)*R*s,rad(a),s/std::max(4.f,R)};
  }
  const Leg& l=leg[k];const float along=at-l.from,u=std::sin(l.dir),v=std::cos(l.dir);
  return {l.x+u*along+v*side,l.z+v*along-u*side,rad(l.dir),0};
 }
 float toCorner(float at)const{
  for(int k=0;k<legs;k++)if(leg[k].turn){const float o=leg[k].from+leg[k].length-Corner;if(o>at)return o-at;if(at<o+Corner*RoadPi*.5f)return 0;}
  return 1e6f;
 }
 // ---- Pace -------------------------------------------------------------
 static float pull(const DriveProfile& car,float v,float dt){
  return car.production()?car.throttle(v,dt,0):advance(v,car.top,dt*car.accel*1.35f);
 }
 static float bendSpeed(int model,float side,int turn){
  const float R=Corner-turn*side;
  return std::sqrt(Chassis::grips[std::clamp(model,0,15)]*.60f*std::max(6.f,R));
 }
 void drive(Rival& r,const DriveProfile& car,int model,float dt,float lead,const Game* g){
  const float corner=toCorner(r.at),stop=std::min(16.f,car.braking*.55f);
  float slow=1e6f;int turn=0;
  for(int k=0;k<legs;k++)if(leg[k].turn){
   const float o=leg[k].from+leg[k].length-Corner;
   if(o+Corner*RoadPi*.5f>r.at){turn=leg[k].turn;break;}
  }
  if(turn){const float vc=bendSpeed(model,r.side,turn)*r.skill;slow=std::sqrt(vc*vc+2*stop*corner);}
  // A touch of patience and haste keeps the field together.
  const float mood=1.f+std::clamp(lead/450.f,-.10f,.09f);
  float top=std::min(slow,car.top*(.80f+.20f*r.skill))*mood;
  if(g){
   // Go round slower cars, or wait behind them.
   const Pose p=pose(r.at,r.side);const float u=std::sin(p.dir),v=std::cos(p.dir);
   bool busy[2]={false,false};float gap[2]={1e6f,1e6f},pace[2]={0,0};
   static constexpr float lanes[2]={Game::Inner,Game::Outer};
   for(int i=0;i<g->slots;i++){
    const auto& e=g->cars[i];if(e.type)continue;
    const float X=e.x-p.x,Z=e.z-p.z,along=X*u+Z*v,side=X*v-Z*u+r.side;
    if(along<-7||along>14.f+r.speed*1.5f)continue;
    for(int k=0;k<2;k++)if(std::abs(side-lanes[k])<2.4f&&along<gap[k]){busy[k]=true;gap[k]=along;pace[k]=e.speed*std::cos(e.dir-p.dir);}
   }
   const int now=r.aim>4.6f?1:0;
   if(corner>30.f&&busy[now]&&gap[1-now]>gap[now]+12.f)r.aim=lanes[1-now];
   const int in=r.side>4.f?1:0;
   if(busy[in]&&gap[in]>0)top=std::min(top,std::max(0.f,pace[in])+std::max(0.f,gap[in]-7.f)*.9f);
  }
  if(turn&&corner<90.f&&corner>5.f)r.aim=turn>0?Game::Inner:Game::Outer;  // Out wide before a corner.
  r.braking=r.speed>top+.6f;
  const float was=r.speed;
  r.speed=r.braking?std::max(top,r.speed-stop*dt):std::min(top,r.speed+(pull(car,r.speed,dt)-r.speed)*(.90f+.10f*r.skill));
  const float move=std::clamp((r.aim-r.side)*2.2f,-5.f,5.f)*std::min(1.f,r.speed/9.f);
  r.side+=move*dt;
  const Pose p=pose(r.at,r.side);
  r.at+=r.speed*dt/(p.bend?std::max(.4f,(Corner-(p.bend>0?1.f:-1.f)*r.side)/Corner):1.f);
  r.yaw=std::atan2(move,std::max(6.f,r.speed));
  r.wide=(r.speed-was)/std::max(dt,1e-4f);
 }
 // How long a good drive takes in this car, with empty streets.
 float ideal(int model){
  const DriveProfile& car=driveProfiles[std::clamp(model,0,15)];
  Rival r;r.skill=1;float t=0;
  while(r.at<length&&t<900){drive(r,car,model,1/30.f,0,nullptr);t+=1/30.f;}
  return t;
 }
 // ---- An event -----------------------------------------------------------
 bool begin(Game& g,int k,uint32_t number,int city,int hardness,int model){
  *this=Race{};kind=k;seed=number;tier=std::clamp(hardness,0,4);
  const int blocks=k==Versus?9+2*tier:k==Delivery?8+tier:7+tier;
  if(!lay(city,routed()?std::min(blocks,18):3)){kind=None;return false;}
  g.cruise=true;g.setTraffic(k==Passing?2:k==Versus?0:1);
  const Pose p=pose(58.f,k==Versus?Game::Outer:Game::Inner);
  g.teleport(p.x,p.z,p.dir,0,0);g.model=model;g.speed=0;g.parked=true;
  clearGrid(g);
  if(routed()){par=ideal(model);}
  if(k==Versus){
   rivals=3;Rng r{number*77u+5u};
   static constexpr float at[]={58.f,68.f,68.f},side[]={Game::Inner,Game::Outer,Game::Inner};
   for(int i=0;i<3;i++){
    auto& c=rival[i];c.at=at[i];c.side=c.aim=side[i];
    c.skill=.80f+.045f*tier+.045f*i;
    do c.model=1+int(r.next()*11)%11;while(c.model==model||(i&&c.model==rival[0].model)||(i>1&&c.model==rival[1].model));
   }
   limit=par*2.2f+20;
  }else if(k==Sprint){gold=par*1.10f+2;silver=par*1.24f+3;bronze=par*1.48f+4;limit=bronze;}
  else if(k==Delivery){limit=par*(1.75f-.06f*tier)+6;gold=90;silver=65;bronze=1;}
  else if(k==Drift){limit=60;const float f=1.f+.28f*tier;bronze=300*f;silver=700*f;gold=1200*f;}
  else{limit=90;const float f=1.f+.30f*tier;bronze=1500*f;silver=4000*f;gold=8000*f;}
  count=3.6f;state=Grid;progress=58;place=rivals+1;
  follow(g);
  return true;
 }
 static void clearGrid(Game& g){
  for(auto& e:g.cars)if(!e.type&&std::hypot(e.x-g.x,e.z-g.z)<95.f){e=Entity{};e.hp=-3.f;}
 }
 void end(){*this=Race{};}
 void follow(const Game& g){slide=g.driftScore;passes=g.nearMiss.passes;impacts=g.impacts;faults=g.faults;gained=0;}
 void result(bool won){
  state=won?Won:Lost;finish=clock;
  for(auto& r:rival)if(!r.done)r.done=-1;
 }
 // The player's input is let through only once the lights are out.
 bool held()const{return state==Grid;}
 void tick(Game& g,float dt){
  if(!active()||!(dt>0))return;
  if(state==Grid){
   count-=dt;clearGrid(g);follow(g);
   if(count<=0){count=0;state=Running;}
   return;
  }
  clock+=dt;
  const DriveProfile& car=driveProfiles[std::clamp(g.model,0,15)];
  if(routed())gatesPassed(g);
  if(state!=Running)return;
  for(int i=0;i<rivals;i++){
   auto& r=rival[i];
   if(!r.done){drive(r,car,g.model,dt,progress-r.at,&g);for(int j=0;j<i;j++)apart(r,rival[j],dt);if(r.at>=length)r.done=clock;}
   else if(r.speed>0){r.speed=std::max(0.f,r.speed-7.f*dt);r.at=std::min(r.at+r.speed*dt,length+60.f);}
   touch(g,r);
  }
  place=1;for(int i=0;i<rivals;i++)if(rival[i].at>progress)place++;
  // Points: every overtake and every finished slide, as the drive counts them.
  if(g.nearMiss.passes!=passes){
   if(kind==Passing)score+=std::max(0.f,g.nearMiss.gain);
   passes=g.nearMiss.passes;
  }
  if(kind==Drift){
   // A slide that ends in a crash is worth half.
   if(g.driftScore<slide&&slide>40.f)score+=g.impacts==impacts?slide:slide*.5f;
   slide=g.driftScore;
  }
  if(g.impacts!=impacts){
   if(kind==Delivery){cargo=std::max(0.f,cargo-std::clamp(g.impactPower*(g.faults==faults?.35f:.85f),2.f,26.f));score=cargo;}
   impacts=g.impacts;faults=g.faults;
  }
  if(kind==Delivery&&cargo<=0){medal=0;result(false);return;}
  if(clock>=limit){
   if(kind==Drift||kind==Passing){
    // A slide that is still going when time runs out counts as well.
    if(kind==Drift&&slide>40.f)score+=slide;
    medal=score>=gold?3:score>=silver?2:score>=bronze?1:0;result(medal>0);
   }else{medal=0;result(false);}
  }
 }
private:
 void gatesPassed(Game& g){
  // Progress: up to the next gate, minus the streets still between.
  const Gate& q=gate[next];
  const float dx=std::abs(q.x-g.x),dz=std::abs(q.z-g.z);
  progress=std::clamp(q.at-(dx+dz),next?gate[next-1].at-40.f:0.f,length);
  if(dx*dx+dz*dz>Sight*Sight)return;
  if(++next<gates)return;
  next=gates-1;progress=length;
  if(kind==Versus){
   place=1;for(int i=0;i<rivals;i++)if(rival[i].done>0)place++;
   medal=std::max(0,4-place);result(medal>0);
  }else if(kind==Sprint){medal=clock<=gold?3:clock<=silver?2:clock<=bronze?1:0;result(medal>0);}
  else{score=cargo;medal=cargo>=gold?3:cargo>=silver?2:1;result(true);}
 }
 // Rivals give each other room.
 static void apart(Rival& r,Rival& o,float dt){
  const float along=o.at-r.at,side=o.side-r.side;
  if(std::abs(along)>6.5f||std::abs(side)>2.2f)return;
  if(along>0){r.speed=std::max(0.f,r.speed-18.f*dt);if(std::abs(side)<.5f)r.aim=r.side>4.6f?Game::Inner:Game::Outer;}
  else o.speed=std::max(0.f,o.speed-18.f*dt);
 }
 void touch(Game& g,Rival& r){
  const Pose p=pose(r.at,r.side);
  if(std::hypot(p.x-g.x,p.z-g.z)>6.f||!g.loose||!g.rolling)return;
  Entity e;e.type=0;e.x=p.x;e.z=p.z;e.dir=p.dir;e.speed=r.speed;e.lane=e.target=r.side;
  g.collide(e);
  if(e.wreck<=0)return;
  const float u=std::sin(p.dir),v=std::cos(p.dir),X=e.x-p.x,Z=e.z-p.z;
  r.at=std::max(0.f,r.at+X*u+Z*v);r.side=std::clamp(r.side+X*v-Z*u,.6f,8.f);
  r.speed=std::max(0.f,e.kx*u+e.kz*v);
 }
};
}
