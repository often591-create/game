// Weapons, damage and what they score, on the old map and in the real city.
#include "../Preview/Mesh.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1/60.f;
int main(){
 (void)&generateMesh;
 {std::ifstream f("Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});CHECK(Real::city().load(d.data(),d.size()));}
 auto fresh=[](bool city,int seed){
  auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=2;
  if(city){const auto& q=Real::Places[seed%13];g->teleport(q[0],q[1],q[2],Real::Region,0);if(q[4]>0)g->realStand(q[0],q[1],q[2]);}
  else g->teleport(2,1500.f+seed*730.f,0);
  for(int i=0;i<20;i++){g->loose=true;g->step(H,0,true,false,false);}
  return g;
 };
 // One car ahead: rounds stop it, and so does a rocket. Without weapons nothing happens to it.
 for(int city=0;city<2;city++)for(int way=0;way<3;way++){
  auto g=fresh(city,7);for(auto& e:g->cars){e=Entity{};e.hp=-999;}
  auto& e=g->cars[0];const float s=std::sin(g->angle),c=std::cos(g->angle);e.type=0;e.x=g->x+s*40;e.z=g->z+c*40;e.dir=g->angle;e.speed=5;e.pace=1;e.lane=e.target=2;
  if(city){int k;float t;CHECK(Real::city().nearest(e.x,g->alt,e.z,e.edge,k,t));e.y=g->alt;e.back=std::cos(Real::city().heading(e.edge,k)-g->angle)<0;float run=0;const auto& r=Real::city().edges[e.edge];for(int q=0;q<k;q++)run+=std::hypot(Real::city().at(r,q+1).x-Real::city().at(r,q).x,Real::city().at(r,q+1).z-Real::city().at(r,q).z);e.along=e.back?g->realLength(e.edge)-run:run;e.lane=g->realLane(r,0);e.target=0;}
  g->armed=way>0;g->trigger=way==1;g->launch=way==2;bool burnt=false;float most=0;int gone=0;
  for(int i=0;i<150;i++){g->loose=true;g->step(H,0,false,false,false);burnt|=g->cars[0].harm>=50;most=std::max(most,g->nearMiss.pending);gone=g->kills;CHECK(std::isfinite(g->x+g->z+g->body.u));}
  if(way&&!(burnt&&gone>=1&&most>0))std::printf("city %d way %d burnt %d kills %d harm %.1f at %.0f,%.0f me %.0f,%.0f ang %.2f shots %d slots %d type %d edge %d\n",city,way,burnt,gone,g->cars[0].harm,g->cars[0].x,g->cars[0].z,g->x,g->z,g->angle,g->shots,g->slots,g->cars[0].type,g->cars[0].edge);
  if(way)CHECK(burnt&&gone>=1&&most>0&&g->blasts>0);else CHECK(!burnt&&gone==0&&g->shots==0&&g->blasts==0);
  CHECK(g->health==100&&g->dented==0);
 }
 // Damage only with the switch on. A car that is finished comes back whole.
 for(int city=0;city<2;city++)for(int on=0;on<2;on++){
  auto g=fresh(city,3);g->fragile=on;int broken=0;float low=100;bool back=false;
  for(int i=0;i<40*60;i++){if(i%50==0)g->knock(18.f,std::sin(g->angle+i),std::cos(g->angle+i));const bool was=g->stall>0;g->loose=true;g->step(H,.2f*std::sin(i*.01f),true,false,false);low=std::min(low,g->health);broken=g->stalls;if(was&&g->stall<=0){back=true;CHECK(g->health==100&&g->dented==0);}}
  std::printf("city %d damage %d: lowest %.0f, finished %d times\n",city,on,low,broken);
  if(on)CHECK(low==0&&broken>0&&back);else CHECK(low==100&&broken==0&&g->dented==0);
 }
 // What stands beside the street in the real city: fast enough it breaks, slowly
 // it stops the car, and either way nobody ends up inside it.
 for(int tree=0;tree<2;tree++)for(float v:{2.f,6.f,14.f,30.f}){
  auto g=fresh(true,7);for(auto& e:g->cars){e=Entity{};e.hp=-999;}g->fragile=true;const float s=std::sin(g->angle),c=std::cos(g->angle);
  std::vector<Game::Stand> list(1);auto& t=list[0];t.x=g->x+s*9;t.z=g->z+c*9;t.y=g->alt;t.tree=tree;t.r=tree?.19f:.085f;t.size=tree?5.4f:7.6f;g->stands=&list;
  g->body=Chassis{};g->body.car=g->model;g->body.u=g->speed=v;const bool breaks=v>(tree?13.3f:3.2f);
  for(int i=0;i<400;i++){g->loose=true;g->step(H,0,i<200&&v<7&&g->body.u<v,false,false);if(!t.gone){const float X=t.x-g->x,Z=t.z-g->z,f=std::abs(X*std::sin(g->angle)+Z*std::cos(g->angle)),r=std::abs(X*std::cos(g->angle)-Z*std::sin(g->angle));CHECK(f>1.9f||r>.8f);}}
  std::printf("%s at %.0f m/s: %s, health %.0f\n",tree?"tree":"lamp",v,t.gone?"down":"stands",g->health);
  if(breaks)CHECK(t.gone);if(v>13&&!breaks)CHECK(!t.gone);if(v<3&&tree)CHECK(!t.gone);
 }
 // Wild minutes with everything on: nothing breaks, nobody is stuck, wrecks go away.
 int kills=0,blasts=0;double km=0;
 for(int seed=0;seed<16;seed++){
  auto g=fresh(seed%2,seed);g->armed=true;g->fragile=seed%4<2;Rng r{uint32_t(seed*97+3)};CarMotion m;float s=0;int burning=0;
  for(int i=0;i<60*60;i++){
   if(i%30==0)s=(r.next()*2-1)*(r.next()<.7f?.15f:.8f);g->trigger=r.next()<.5f;g->launch=r.next()<.1f;
   const float x=g->x,z=g->z;const auto rx=g->regionX;const int was=g->rescued;g->loose=true;g->step(H,s,true,false,false);m.tick(*g,H,s);
   CHECK(std::isfinite(g->x+g->z+g->alt+g->body.u+g->lift+g->health));CHECK(g->health>=0&&g->health<=100);
   if(rx==g->regionX&&was==g->rescued)km+=std::hypot(g->x-x,g->z-z)/1000;
   CHECK(g->nearMiss.gain>=0);burning=0;for(auto& e:g->cars)burning+=e.type==0&&e.harm>=50;CHECK(burning<60);
  }
  kills+=g->kills;blasts+=g->blasts;
 }
 std::printf("%.1f km of fighting, %d kills, %d explosions\n",km,kills,blasts);CHECK(kills>40&&km>10);
 // The squares in the middle of the towns are open ground up to their buildings,
 // walls there and in the real city give way, and nobody is ever stuck for good.
 {
  int holes=0,runs=0,inside=0;float longest=0,lowest=1,highest=0;
  for(int seed=0;seed<48;seed++){
   const bool city=seed%6==5;auto g=std::make_unique<Game>();Rng r{uint32_t(seed*131+7)};
   if(city)g=fresh(true,seed%13);
   else{
    g->reset();g->cruise=g->loose=true;g->trafficLevel=1;const auto& t=WorldDetail::planFor(0,0).cities[seed%4];const float wide=seed%4==0?230.f:480.f;
    g->teleport(t.x+250.f*std::round((r.next()-.5f)*2*wide/250.f)+2.f,t.z+(r.next()-.5f)*2*wide,0);
   }
   g->fragile=true;float still=0,steer=0;const int before=g->broke;
   for(int i=0;i<60*60;i++){
    if(i%70==0)steer=(r.next()-.5f)*2.2f;
    const bool back=still>1.5f;g->loose=true;g->step(H,back?-steer:steer,!back,back,false);
    CHECK(std::isfinite(g->x+g->z+g->body.u+g->heading)&&g->health>=0&&g->health<=100);
    still=g->body.pace()<.6f&&g->stall<=0?still+H:back&&still<4.f?still+H:0.f;longest=std::max(longest,still);
    if(!city){inside+=WorldDetail::landmark(g->x,g->z,g->regionX,g->regionZ);const float h=g->height(g->x,g->z);if(WorldDetail::landmark(g->x,g->z,g->regionX,g->regionZ)){lowest=std::min(lowest,h);highest=std::max(highest,h);}}
    for(const auto& b:g->breaches)if(b.age<1e3f&&b.w>0)CHECK(std::isfinite(b.x+b.y+b.z)&&b.w>.8f&&b.w<8.f&&b.h>.8f&&b.h<6.f&&std::abs(std::hypot(b.nx,b.nz)-1.f)<.01f&&b.y>b.floor);
   }
   holes+=g->broke-before;runs++;
  }
  std::printf("%d drives, %d broken walls, %.0f min on squares, height %.2f to %.2f, longest standstill %.1f s\n",runs,holes,inside/3600.f,lowest,highest,longest);
  CHECK(holes>40&&inside>3600&&longest<12.f);
 }
 // Traffic that is driven through never slows the player, and none means none.
 for(int city=0;city<2;city++)for(int how=1;how<3;how++){
  auto g=fresh(city,7);g->fragile=true;g->trafficLevel=2;g->ignore(how,false);int seen=0,met=0;const int before=g->impacts;
  if(how==1){auto& e=g->cars[0];const float s=std::sin(g->angle),c=std::cos(g->angle);e=Entity{};e.type=0;e.x=g->x+s*18;e.z=g->z+c*18;e.dir=g->angle;e.speed=.01f;e.pace=0;e.hp=0;if(city){int k;float t;CHECK(Real::city().nearest(e.x,g->alt,e.z,e.edge,k,t));e.y=g->alt;}}
  for(int i=0;i<60*12;i++){g->loose=true;g->step(H,0,i<200,false,false);seen+=g->slots;for(int k=0;k<g->slots;k++)met+=g->cars[k].type==0&&std::hypot(g->cars[k].x-g->x,g->cars[k].z-g->z)<1.8f;}
  std::printf("city %d ignoring %d: %d car frames, %d inside another car, %d knocks\n",city,how,seen,met,g->impacts-before);
  if(how==2)CHECK(seen==0);else CHECK(seen>0);
  if(how==1&&!city)CHECK(met>0&&g->impacts==before&&g->health==100);
  g->ignore(0,false);for(int i=0;i<30;i++){g->loose=true;g->step(H,0,false,false,false);}CHECK(g->slots>0);
 }
 // Even at full speed no wall finishes a car that was whole, and it mends.
 {auto g=fresh(false,2);g->fragile=true;g->knock(60.f,0,1);CHECK(g->health>=50&&g->health<70);for(int i=0;i<60*40;i++){g->loose=true;g->quiet=1;g->body.u=0;g->step(H,0,false,true,false);if(g->impacts>1)break;}CHECK(g->health>50);}
 std::puts("combat ok");
}
