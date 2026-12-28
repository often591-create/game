// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/WetnessTests.cpp -o wetness
// Wetting, drying and the water thrown by tyres.
#include "../Preview/Spray.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static int dries(int weather,float light,bool pools){
 Wetness w;w.soak=w.fill=1;int t=0;
 while((pools?w.fill:w.soak)>0&&t<9000){const float a=w.soak,b=w.fill;w.tick(1,0,Weather::coverage(weather,0),light);CHECK(w.soak<=a&&w.fill<=b);t++;}
 return t;
}
int main(){
 // Sun dries faster than cloud, cloud faster than night, film before pools.
 CHECK(dries(1,1,false)<dries(2,1,false)&&dries(2,1,false)<dries(2,0,false));
 CHECK(dries(1,1,false)<dries(1,1,true)&&dries(1,0,false)<dries(1,0,true));
 CHECK(dries(1,1,false)>45&&dries(1,1,true)<400);
 Wetness r;for(int i=0;i<60;i++)r.tick(1,1,1,1);CHECK(r.soak>.95f&&r.fill>.9f);
 for(int a=0;a<256;a+=5)for(int b=0;b<256;b+=15)for(int c=0;c<256;c+=15){
  const float v=Wetness::pack(a/255.f,b/255.f,c/255.f);const int n=int(v);
  CHECK(n%256==a&&n/256%256==b&&n/65536==c);
 }
 // Puddles only shrink as the level falls, and never outlive the water.
 Wetness low,high;low.fill=.5f;high.fill=.7f;
 for(int i=0;i<20000;i++){
  const float x=(i%141)*.7f,z=(i/141)*1.3f,o=(i%19)-9.f;
  CHECK(low.depth(x,z,o)<=high.depth(x,z,o));CHECK(Wetness{}.depth(x,z,o)==0);
 }
 auto g=std::make_unique<Game>();auto s=std::make_unique<Spray>();std::vector<V> out;
 g->reset();g->cruise=true;g->trafficLevel=2;g->teleport(2,-1280,0);
 int wet=0,dry=0;float top=0;size_t most=0;
 for(int pass=0;pass<2;pass++){
  Wetness w;w.soak=w.fill=pass?0.f:1.f;s->clear();
  for(int i=0;i<60*40;i++){
   g->loose=(i/600)%2;g->step(1/60.f,i%300<20?.3f:0,true,false,false);
   s->tick(*g,*g,w,1/60.f,false);
   out.clear();s->draw(out,1u<<20,g->x-8*std::sin(g->angle),3.2f,g->z-8*std::cos(g->angle));
   CHECK(out.size()%6==0);most=std::max(most,out.size());
   for(const auto& v:out){CHECK(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.y>0&&v.y<14);if(!pass)top=std::max(top,v.y);}
   (pass?dry:wet)+=int(out.size());
   // Never more than the room that is left in the buffer.
   out.clear();s->draw(out,601,g->x,3.2f,g->z);CHECK(out.size()<=600);
  }
 }
 std::printf("spray: up to %zu vertices, highest %.1f m, dry road %d\n",most,top,dry);
 CHECK(wet>100000&&dry==0&&top>.8f);
 std::printf("Wetness checks passed.\n");
}
