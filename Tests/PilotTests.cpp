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
 // To a place by air: there, and round it, without a touch.
 {int there=0,hits=0;float top=0,near=0;for(int s=0;s<4;s++){auto g=make(0,0);g->realStand(-1400,-1700,.6f);g->body.u=80;g->alt=400;g->airborne=true;for(int i=0;i<120;i++)g->step(H,0,true,false,false);
   g->pilotStart((s*5+6)%int(c.places.size()));for(int i=0;i<120*150&&g->automatic;i++){g->pilot(H,false,false);top=std::max(top,g->body.u);}there+=g->arrivals>0;hits+=g->impacts;near=std::max(near,std::hypot(g->goalX-g->x,g->goalZ-g->z));}
  std::printf("by air to places: %d of 4, top %.0f km/h, at most %.0f m off at the end, %d touches\n",there,top*3.6f,near,hits);CHECK(there==4&&hits==0&&near<1500);}
}
