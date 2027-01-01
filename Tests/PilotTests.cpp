// The autopilot uses what the car can do: on the road, on the water, in the air.
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1/120.f;
int main(){
 std::ifstream f("Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});
 auto& c=Real::city();CHECK(c.load(d.data(),d.size())&&c.ready);
 auto make=[&](int model,int traffic){auto g=std::make_unique<Game>();g->model=model;g->reset();g->cruise=g->loose=true;g->trafficLevel=traffic;g->regionX=Real::Region;g->regionZ=0;return g;};
 // On the road: on and on, and to places, with and without traffic.
 for(int model:{0,3})for(int traffic:{0,2}){
  float best=0,sum=0,time=0;int there=0,tries=0,hits=0,flew=0,gave=0;
  for(int s=0;s<8;s++){const auto& a=c.places[size_t(s*3)%c.places.size()];auto g=make(model,traffic);g->realPlace(a[0],a[1],a[2]);const bool free=s>=5;g->pilotStart(free?-1:(s*4+7)%int(c.places.size()));tries+=!free;
   float top=0,way=0;int i=0,was=0;bool fl=false;for(;i<120*(free?90:900)&&g->automatic;i++){g->pilot(H,false,false);if(std::getenv("TR")&&(g->impacts!=was||(g->gliding&&!fl)||!g->automatic)){std::printf("    %.1fs %s v %.0f alt %.1f clear %.1f at %.0f %.0f steer %.2f bend %.0f\n",i*H,g->impacts!=was?"touch":g->gliding?"flies":"ends",g->body.u*3.6f,g->alt,g->clear,g->x,g->z,g->body.input,g->at<g->path.size()?g->bendAt(g->at)*3.6f:0);was=g->impacts;}fl=g->gliding;top=std::max(top,g->body.u);way+=std::max(0.f,g->body.u)*H;flew+=g->gliding;time+=H;}
   sum+=way;best=std::max(best,top);there+=g->arrivals;gave+=g->refusals;hits+=g->impacts;
   std::printf("  car %d traffic %d run %d: top %.0f, mean %.0f km/h, %d touches, %s\n",model,traffic,s,top*3.6f,way/(i*H)*3.6f,g->impacts,g->arrivals?"there":g->automatic?"on its way":"gave up");}
  std::printf("road, car %d, traffic %d: top %.0f, mean %.0f km/h, %d of %d there, %d touches, %d steps in the air\n",model,traffic,best*3.6f,sum/time*3.6f,there,tries,hits,flew);
  CHECK(there==tries&&hits<14&&best*3.6f>(model?240:560)&&sum/time*3.6f>(model?115:150));
 }
 // With the navigation on: along the way that the map shows, whichever way it faced
 // before, with the place given at the start or while it is already driving.
 {int there=0,tries=0,hits=0,turned=0;float off=0,all=0,far=0;
  for(int s=0;s<12;s++){const auto& a=c.places[size_t(s*3)%c.places.size()];const auto& b=c.places[size_t(s*5+8)%c.places.size()];auto g=make(0,s%2?2:0);g->realPlace(a[0],a[1],a[2]+(s%2?RoadPi:0.f));
   const float X=b[0]+150,Z=b[1]-90;if(std::hypot(X-g->x,Z-g->z)<2500)continue;tries++;
   if(s%3==0){g->pilotStart(-1);for(int i=0;i<120*8;i++)g->pilot(H,false,false);}else g->pilotStart(-1);
   Real::Guide map;float worst=0;int i=0,was=0;
   for(;i<120*700&&g->automatic;i++){if(i%24==0){map.to(X,Z);map.tick(g->x,g->alt,g->z,g->heading,g->gliding,.2f);if(map.whole&&map.way.size()<3&&std::hypot(X-g->x,Z-g->z)<760)g->pilotFree();else g->pilotTo(X,Z);}
    g->pilot(H,false,false);
    if(i>120*12&&map.at+1<map.way.size()&&!g->gliding){float d=1e9f;for(size_t m=map.at;m+1<map.way.size()&&m<map.at+14;m++){const auto&p=map.way[m],&q=map.way[m+1];const float vx=q.x-p.x,vz=q.z-p.z,t=sat(((g->x-p.x)*vx+(g->z-p.z)*vz)/std::max(1e-3f,vx*vx+vz*vz));d=std::min(d,std::hypot(g->x-p.x-t*vx,g->z-p.z-t*vz));}worst=std::max(worst,d);off+=d>12?H:0;}
    all+=H;was=g->impacts;}
   hits+=was;there+=g->arrivals;turned+=map.version>0;far=std::max(far,g->arrivals?std::hypot(X-g->x,Z-g->z):0.f);
   std::printf("  led %d: %s after %.0f s, %.0f m from the place, at most %.0f m off the way, %d touches\n",s,g->arrivals?"there":"not there",i*H,std::hypot(X-g->x,Z-g->z),worst,g->impacts);}
  std::printf("with the navigation: %d of %d there, %.1f of %.0f s off the way, %d touches\n",there,tries,off,all,hits);CHECK(tries>=6&&there==tries&&off<all*.02f);
  // New streets around it, as they come in while driving: still the same errand, at the height that was chosen.
  auto g=make(0,0);const auto& a=c.places[0];g->realPlace(a[0],a[1],a[2]);g->pilotTo(a[0]+4000,a[1]-900);for(int i=0;i<600;i++)g->pilot(H,false,false);g->cruiseHigh=900;const float X=g->goalX,Z=g->goalZ;g->realMoved(0,0,0);CHECK(g->automatic&&g->goal==Game::Guided&&g->goalX==X&&g->goalZ==Z&&g->cruiseHigh==900);g->pilot(H,false,false);CHECK(g->path.size()>2&&!g->openEnd);
  // Ended by hand far from the place: it drives on without one.
  g->pilotFree();g->pilot(H,false,false);CHECK(g->automatic&&g->goal<0&&g->openEnd);}
 // To a place beyond the map it goes as far as the streets lead, and never says that it is there.
 {const auto& a=c.places[0];auto g=make(0,0);g->realPlace(a[0],a[1],a[2]);const float X=a[0]-300000,Z=a[1]+40000,D=std::hypot(X-g->x,Z-g->z);g->pilotStart(-1);for(int i=0;i<120*200&&g->automatic;i++){if(i%24==0)g->pilotTo(X,Z);g->pilot(H,false,false);}
  const float came=D-std::hypot(X-g->x,Z-g->z);std::printf("beyond the map: %.0f m nearer, said to be there %d times\n",came,g->arrivals);CHECK(came>3000&&g->arrivals==0);}
 // By air to the place of the navigation, also when it was flying the other way.
 {auto g=make(0,0);g->realStand(-1400,-1700,.6f);g->body.u=80;g->alt=400;g->airborne=true;for(int i=0;i<120;i++)g->step(H,0,true,false,false);const float X=-9000,Z=-9000;g->pilotStart(-1);for(int i=0;i<120*10;i++)g->pilot(H,false,false);
  for(int i=0;i<120*90;i++){if(i%24==0)g->pilotTo(X,Z);g->pilot(H,false,false);}std::printf("by air with the navigation: %.0f m from the place\n",std::hypot(X-g->x,Z-g->z));CHECK(g->arrivals==1&&std::hypot(X-g->x,Z-g->z)<800);}
 // On the river.
 {float best=0;int n=0;for(int k=0;k<4000&&n<4;k++){const float X=c.x0+(k%80+.5f)*(c.X1()-c.x0)/80,Z=c.z0+(k/80+.5f)*(c.Z1()-c.z0)/50;bool wet=true;for(int q=0;q<8&&wet;q++)wet=c.terrain(X+200*std::sin(q*.785f),Z+200*std::cos(q*.785f))<-.5f;if(!wet)continue;k+=400;n++;
   auto g=make(0,0);g->realStand(X,Z,.5f);for(int i=0;i<240;i++)g->step(H,0,false,false,false);g->pilotStart(-1);float top=0,way=0;int dry=0;for(int i=0;i<120*90&&g->automatic;i++){g->pilot(H,false,false);top=std::max(top,g->body.u);way+=g->body.pace()*H;dry+=!g->boat();}
   best=std::max(best,top);std::printf("  water %.0f %.0f: top %.0f, mean %.0f km/h, %d touches, %.1f s off the water\n",X,Z,top*3.6f,way/90*3.6f,g->impacts,dry*H);CHECK(way/90*3.6f>330&&g->impacts==0&&dry*H<1);}
  std::printf("water: top %.0f km/h\n",best*3.6f);CHECK(n==4&&best*3.6f>395);}
 // In the air.
 {auto g=make(0,0);g->realStand(-1400,-1700,.6f);g->body.u=80;g->alt=400;g->airborne=true;for(int i=0;i<120;i++)g->step(H,0,true,false,false);CHECK(g->gliding);g->pilotStart(-1);float top=0;for(int i=0;i<120*150&&g->automatic;i++){g->pilot(H,false,false);top=std::max(top,g->body.u);if(i%(120*15)==0)std::printf("  air %d s: %.0f km/h at %.0f m\n",i/120,g->body.u*3.6f,g->high);}
  std::printf("air: top %.0f km/h, still flying %d\n",top*3.6f,int(g->gliding));CHECK(g->gliding&&top*3.6f>2000);
  // A height chosen by hand is kept.
  for(int i=0;i<120*25;i++)g->pilot(H,false,true);const float chosen=g->high;for(int i=0;i<120*20;i++)g->pilot(H,false,false);std::printf("height by hand: %.0f m, later %.0f m\n",chosen,g->high);CHECK(chosen<6000&&std::abs(g->high-chosen)<300+.2f*chosen);}
 // Kilometres of land are speed times the hours on the clock, high up and on the streets.
 for(int k=0;k<2;k++){auto g=make(0,0);if(k){const auto& a=c.places[0];g->realPlace(a[0],a[1],a[2]);}else{g->realStand(c.x0+1500,0,RoadPi/2);g->body.u=560;g->alt=7300;g->airborne=true;}
  g->pilotStart(-1);for(int i=0;i<120*6;i++)g->pilot(H,false,false);float was=g->hour;double gone=0,said=0,hours=0;
  for(int i=0;i<120*6;i++){const double X=g->sx,Z=g->sz;g->pilot(H,false,false);gone+=std::hypot(g->sx-X,g->sz-Z)/Real::Wide/1000;const float h=std::remainder(g->hour-was,24.f);was=g->hour;hours+=h;said+=g->body.pace()*3.6*h;}
  std::printf("way and clock: %.3f km in %.5f h, %.3f km by the speed, stretch %.2f\n",gone,hours,said,g->stretch);CHECK(g->linked()&&gone>.1&&std::abs(said/gone-1)<.05&&(k||g->stretch>1.9f));}
 // To a place by air: there, and round it, without a touch.
 {int there=0,hits=0;float top=0,near=0;for(int s=0;s<4;s++){auto g=make(0,0);g->realStand(-1400,-1700,.6f);g->body.u=80;g->alt=400;g->airborne=true;for(int i=0;i<120;i++)g->step(H,0,true,false,false);
   g->pilotStart((s*5+6)%int(c.places.size()));for(int i=0;i<120*150&&g->automatic;i++){g->pilot(H,false,false);top=std::max(top,g->body.u);}there+=g->arrivals>0;hits+=g->impacts;near=std::max(near,std::hypot(g->goalX-g->x,g->goalZ-g->z));}
  std::printf("by air to places: %d of 4, top %.0f km/h, at most %.0f m off at the end, %d touches\n",there,top*3.6f,near,hits);CHECK(there==4&&hits==0&&near<1500);}
}
