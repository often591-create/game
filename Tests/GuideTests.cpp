// The way the navigation finds: it arrives, follows one-way streets, finds back after a
// wrong turn, and heads for a goal beyond the map.   ./t [city.bin]
#include "../Preview/Mesh.h"
#include "../Source/NeonDrive/Guide.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
using namespace ND;
static int failed=0;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);failed++;}}while(0)
int main(int n,char** v){
 auto& c=Real::city();{std::ifstream f(n>1?v[1]:"Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});CHECK(c.load(d.data(),d.size()));if(failed)return 1;}
 std::mt19937 r(5);auto pick=[&]{for(;;){const auto& e=c.edges[r()%c.edges.size()];if(e.kind<5&&!e.tunnel()&&e.count>3)return int(&e-&c.edges[0]);}};
 int there=0,tried=0,wrong=0,turns=0;double worst=0,sum=0;
 for(int q=0;q<120;q++){
  const auto&a=c.edges[pick()],&b=c.edges[pick()];const auto p=c.at(a,1),g=c.at(b,b.count/2);if(std::hypot(p.x-g.x,p.z-g.z)<800)continue;tried++;
  Real::Guide w;w.to(g.x,g.z);const float h=c.heading(int(&a-&c.edges[0]),1);const auto t=std::chrono::steady_clock::now();w.tick(p.x,p.y,p.z,h,false,.2f);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();worst=std::max(worst,ms);sum+=ms;
  if(!w.whole)continue;there+=std::hypot(w.way.back().x-g.x,w.way.back().z-g.z)<60.f;turns+=w.turn.in>=0;
  for(size_t i=0;i+1<w.way.size();i++){const auto&e=c.edges[w.way[i+1].edge];if(!e.oneway()||w.way[i].edge!=w.way[i+1].edge)continue;const float H=std::atan2(w.way[i+1].x-w.way[i].x,w.way[i+1].z-w.way[i].z);float best=9;for(int k=0;k+1<e.count;k++)if(std::hypot(c.at(e,k).x-w.way[i].x,c.at(e,k).z-w.way[i].z)<1)best=std::min(best,std::abs(std::remainder(H-c.heading(w.way[i+1].edge,k),6.2831853f)));if(best<9&&best>2.f){wrong++;break;}}
  // Along the way the rest only gets less, and the next turn comes nearer.
  float was=w.left+1;bool ok=true;for(size_t i=0;i+1<w.way.size()&&i<400;i+=3){const auto s=w.way[i],u=w.way[i+1];w.tick(s.x,s.y,s.z,std::atan2(u.x-s.x,u.z-s.z),false,.2f);ok&=w.left<was+30;was=w.left;}CHECK(ok);
 }
 std::printf("guide: %d of %d there, %d against a one-way street, %d with a turn, %.1f ms on average, %.1f at worst\n",there,tried,wrong,turns,sum/tried,worst);CHECK(there>tried*9/10&&wrong==0&&turns>tried/2);
 // Beyond the map: it leads far towards the goal.
 {int good=0,all=0;for(float a=0;a<6.28f;a+=.8f){const auto&e=c.edges[pick()];const auto p=c.at(e,1);Real::Guide w;const float X=p.x+std::sin(a)*200000,Z=p.z+std::cos(a)*200000;w.to(X,Z);w.tick(p.x,p.y,p.z,a,false,.2f);all++;CHECK(!w.whole);if(w.way.size()<2)continue;const auto q=w.way.back();good+=std::hypot(q.x-X,q.z-Z)<std::hypot(p.x-X,p.z-Z)-500.f;}
  std::printf("beyond the map: %d of %d lead on\n",good,all);CHECK(good>=all-2);}
 // A wrong turn: a new way after a moment.
 {const auto&a=c.edges[pick()],&b=c.edges[pick()];const auto p=c.at(a,1),g=c.at(b,1);Real::Guide w;w.to(g.x,g.z);w.tick(p.x,p.y,p.z,0,false,.2f);const auto o=c.at(c.edges[pick()],1);for(int i=0;i<40;i++)w.tick(o.x,o.y,o.z,0,false,.2f);CHECK(!w.way.empty()&&std::hypot(w.way[w.at].x-o.x,w.way[w.at].z-o.z)<80.f);}
 if(failed)return 1;std::puts("guide ok");return 0;
}
