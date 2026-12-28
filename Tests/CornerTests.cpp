#undef NDEBUG
#include "../Source/NeonDrive/CarMotion.h"
#include <cassert>
#include <cstdio>
using namespace ND;
// Cars keep to the right of their street, also while the player is cornering
// and after it, and the drawn car and camera never jump.
static bool wrongWay(const Game& g,const Entity& e){
 float off,a,half;roadAt(e.x,e.z,off,a,half,g.regionX,g.regionZ);
 const float facing=std::cos(e.dir+(e.speed<0?RoadPi:0.f)-a);
 if(std::abs(facing)<.9f)return false;
 if(facing<0)off=-off;
 if(std::abs(std::remainder(e.x,250.f))<14&&std::abs(std::remainder(e.z,250.f))<14)return false;
 return off<-.6f;
}
// With an ordinary approach at cruising speed, neither direction slows down.
static void pace(){
 for(int car=0;car<16;car++)for(int side:{-1,1})for(float lane:{2.f,6.f}){
  Game g;g.model=car;g.reset();g.setTraffic(0);g.teleport(1000+lane,-745,0);
  for(auto& e:g.cars)e.type=3,e.hp=-1e6f;
  g.speed=110/3.6f;float slowest=999;bool turned=false;
  for(int i=0;i<120*20&&!(turned&&g.radius<=0);i++){
   g.step(1/120.f,g.junction>0&&g.junction<92?float(side):0.f,false,false,false);
   slowest=std::min(slowest,g.speed*3.6f);turned|=g.radius>0;
  }
  assert(turned&&slowest>108.f);
 }
}
int main(){
 pace();
 long seen=0;int corners=0;float nose=0,view=0,roll=0,rate=0;
 for(int level=0;level<4;level++)for(int seed=0;seed<4;seed++){
  Game g;g.cruise=true;g.trafficLevel=level;g.hour=8.f+seed*4;
  g.teleport(seed==1?1002.f:2.f,seed==1?-566.f:-1280.f+seed*1750,0);
  CarMotion motion;motion.tick(g,0,0);
  Rng r{uint32_t(77+seed*13+level)};
  float steer=0,hold=0,body=g.angle,eye=g.angle,lean=0;bool gas=true;
  for(int f=0;f<60*400;f++){
   hold-=1/60.f;
   if(hold<=0){const float q=r.next();steer=q<.3f?-1.f:q<.6f?1.f:0.f;gas=r.next()<.45f;hold=.3f+3*r.next();}
   const bool arc=g.radius>0;
   g.step(1/60.f,steer,gas,false,false);
   if(g.radius>0&&!arc)corners++;
   motion.tick(g,1/60.f,steer);
   const float b=g.angle+g.slip,e=g.angle+g.look;
   nose=std::max(nose,std::abs(rad(b-body)));view=std::max(view,std::abs(rad(e-eye)));
   roll=std::max(roll,std::abs(g.lean-lean));rate=std::max(rate,std::abs(g.lean));
   body=b;eye=e;lean=g.lean;
   assert(std::isfinite(b+e+g.lean+g.dive+g.wheels)&&std::abs(g.wheels)<=.43f&&std::abs(g.dive)<.06f);
   for(int i=0;i<g.activeCount();i++)if(!g.cars[i].type){seen++;assert(!wrongWay(g,g.cars[i]));}
  }
 }
 std::setvbuf(stdout,nullptr,_IONBF,0);
 std::printf("Corners %d, car samples %ld, none on the wrong side. Per frame: nose %.3f, camera %.3f, roll %.4f rad (peak %.3f).\n",corners,seen,nose,view,roll,rate);
 assert(corners>100&&nose<.075f&&view<.05f&&roll<.012f);
}
