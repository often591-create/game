// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/WalkersTests.cpp -o walkers
// People stay on the pavement, move smoothly and never cost more than allowed.
#include "../Preview/Walkers.h"
#include "../Preview/Storm.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 auto g=std::make_unique<Game>();g->reset();Walkers::Person p[Walkers::most];std::vector<V> out;
 int seen=0;size_t most=0;
 for(auto at:{std::pair<float,float>{2,-1280},{1002,-566},{28752,300},{-22498,20100},{2,32600}}){
  g->teleport(at.first,at.second,0);g->setTime(18.8f,false);
  std::map<uint32_t,std::pair<float,float>> last;
  for(int f=0;f<600;f++){
   const double clock=1000+f/60.;
   const int n=Walkers::gather(*g,*g,clock,0,1,std::sin(g->angle),std::cos(g->angle),p,Walkers::most);
   CHECK(n>=0&&n<=Walkers::most);seen=std::max(seen,n);
   std::map<uint32_t,std::pair<float,float>> now;
   for(int i=0;i<n;i++){
    float off,road,half;roadAt(p[i].x,p[i].z,off,road,half,0,0);
    CHECK(std::isfinite(p[i].x+p[i].z+p[i].dir)&&std::abs(off)>half+1.2f);
    auto old=last.find(p[i].key);
    if(old!=last.end())CHECK(std::hypot(old->second.first-p[i].x,old->second.second-p[i].z)<.06f);
    now[p[i].key]={p[i].x,p[i].z};
    out.clear();Walkers::draw(p[i],out);CHECK(out.size()%3==0);CHECK(out.size()<=Walkers::cost(p[i].range));most=std::max(most,out.size());
    for(const auto& v:out)CHECK(std::isfinite(v.x)&&v.y>-.05f&&v.y<2.9f&&std::hypot(v.x-p[i].x,v.z-p[i].z)<1.2f);
   }
   last=now;
  }
 }
 std::printf("up to %d people, %zu vertices each\n",seen,most);CHECK(seen>=10);
 // A night in the rain is quieter than an evening, and out of town nobody walks.
 CHECK(Walkers::crowd(3,1)<Walkers::crowd(19,0)*.5f);
 g->teleport(2,15000,0);CHECK(Walkers::gather(*g,*g,5,0,1,0,1,p,Walkers::most)==0);
 Storm s;int flicker=0;bool bright=false;float gap=99,least=99;
 for(int i=0;i<60*900;i++){const int was=s.strikes;s.tick(1/60.f,1);gap+=1/60.f;if(s.strikes!=was){least=std::min(least,gap);gap=0;}const float f=s.flash();CHECK(f>=0&&f<=1);if(f>.2f&&!bright){flicker++;bright=true;}else if(f<.05f)bright=false;}
 CHECK(s.strikes>15&&s.strikes<80&&least>10.f&&flicker<=s.strikes*3);
 const int dry=s.strikes;for(int i=0;i<60*300;i++)s.tick(1/60.f,.3f);CHECK(s.strikes==dry&&s.flash()==0);
 std::printf("Walkers checks passed.\n");
}
