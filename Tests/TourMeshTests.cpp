// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/TourMeshTests.cpp -o TourMeshTests
#include "TourMesh.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <string>
using namespace ND;
namespace {
int variants=0,finishCount=0;
size_t maximum[4]={};
bool same(const V& a,const V& b){
 return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.nx==b.nx&&a.ny==b.ny&&a.nz==b.nz&&a.rgb==b.rgb&&a.kind==b.kind;
}
void check(Tour& t,int part,int theme,bool detailed){
 std::vector<V> v,again;
 float x0=0,z0=0,x1,z1,angle;
 tourMesh(t,part,v,x0,z0,theme);
 assert(!v.empty()&&v.size()<=61440&&v.size()%3==0);
 maximum[theme]=std::max(maximum[theme],v.size());++variants;
 t.pose(part*200.f,0,x1,z1,angle);
 assert(x0==x1&&z0==z1);
 float low=1.e9f,high=-1.e9f;
 int road=0,water=0,finish=0,lanterns=0,peaks=0,glass=0;
 for(auto& p:v){
  assert(std::isfinite(p.x+p.y+p.z+p.nx+p.ny+p.nz));
  if(p.kind==2){
   ++road;
   assert(p.y==0&&std::abs(p.nx)==10&&p.nz==1);
   low=std::min(low,p.ny);high=std::max(high,p.ny);
   float distance=std::clamp(p.ny,0.f,float(t.length));
   t.pose(distance,p.nx,x1,z1,angle);
   x1+=std::sin(angle)*(p.ny-distance);
   z1+=std::cos(angle)*(p.ny-distance);
   assert(std::abs(x1-x0-p.x)<.03f&&std::abs(z1-z0-p.z)<.03f);
  }else{
   float len=p.nx*p.nx+p.ny*p.ny+p.nz*p.nz;
   assert(std::abs(len-1)<.00015f);
   water+=p.kind==12;
   finish+=p.rgb==0xfafceb;
   lanterns+=p.kind==26;
   peaks+=p.kind==18;
   glass+=p.kind==1;
  }
 }
 float start=std::max(part*200-140.f,-t.leadIn);
 float end=std::min(part*200+760.f,std::ceil((t.length+t.runOut)/4.f)*4);
 assert(road==3*(end-start)&&low==start&&high==end);
 assert(water==((theme==1||theme==2)?6:0));
 assert(lanterns>0);
 bool reached=t.length<=part*200+756;
 assert(reached==(finish>0));
 finishCount+=reached;
 if(!detailed)return;
 assert(peaks>0);
 if(theme==0||theme==3)assert(glass>0);
 tourMesh(t,part,again,x1,z1,theme);
 assert(x1==x0&&z1==z0&&again.size()==v.size()&&std::equal(v.begin(),v.end(),again.begin(),same));
 // No trunk, rail, building or boulder may stand on a lane, including
 // when a return leg passes through the same visible window.
 std::vector<TourDetail::P> roadPoints;
 for(int i=int(start);i<=end;i+=2){
  float s=std::clamp(float(i),0.f,float(t.length));
  t.pose(s,0,x1,z1,angle);
  roadPoints.push_back({x1-x0+(i-s)*std::sin(angle),0,z1-z0+(i-s)*std::cos(angle)});
 }
 for(const auto& p:v){
  if(p.y<.05f||p.y>3.4f)continue;
  for(auto& q:roadPoints){
   float u=p.x-q.x,w=p.z-q.z;
   if(u*u+w*w<9.38f*9.38f){
    std::fprintf(stderr,"Near-lane vertex: theme %d part %d kind %u at %.2f %.2f %.2f, lane %.2f %.2f\n",
     theme,part,p.kind,p.x,p.y,p.z,q.x,q.z);
    std::abort();
   }
  }
 }
}
void route(const std::vector<float>& path){
 Tour t;assert(t.load(path));
 int last=int(t.length/200);
 for(int part:{0,1,last/2,last})if(part<=last)for(int k=0;k<4;++k)check(t,part,k,true);
}
void asset(const char* name,int theme,float reference){
 namespace fs=std::filesystem;
 auto folder=fs::path(__FILE__).parent_path().parent_path()/"Preview"/"assets";
 std::ifstream file(folder/(std::string(name)+".json"));assert(file);
 std::string text((std::istreambuf_iterator<char>(file)),{});
 auto key=text.find("\"coordinates\":[");assert(key!=std::string::npos);
 const char* p=text.c_str()+text.find('[',key)+1;
 std::vector<float> path;
 double lon=0,lat=0,scale=6371008.8*3.141592653589793/180.;
 while(*p=='['){
  char* next=nullptr;
  double x=std::strtod(p+1,&next);assert(*next==',');
  double z=std::strtod(next+1,&next);assert(*next==']');
  if(path.empty()){lon=x;lat=z;}
  path.push_back(float((x-lon)*scale*std::cos((z+lat)*3.141592653589793/360.)));
  path.push_back(float((z-lat)*scale));
  p=next+1;if(*p==',')++p;
 }
 Tour t;assert(t.load(path)&&std::abs(t.length-reference)<reference*.005f);
 float x,z,a;
 t.pose(0,0,x,z,a);assert(x==0&&z==0);
 t.pose(t.length,0,x,z,a);
 assert(std::hypot(x-path[path.size()-2],z-path.back())<.01f);
 std::vector<V> mesh;float radius=1e6f,gap=1e6f,advance=1e6f;
 // Check both offset edges including the non-driving approach and apron.
 // Two metres per cross section; distant sections must not share a lane.
 TourDetail::Scene scene(t,mesh,0,0,0,theme);
 std::vector<TourDetail::Station> points;
 for(int i=-int(t.leadIn);i<=std::ceil((t.length+t.runOut)/4)*4;i+=2){
  auto b=scene.station(float(i));
  if(!points.empty()){
   auto a=points.back();
   radius=std::min(radius,2.f/std::max(.000001f,std::abs(rad(a.yaw()-b.yaw()))));
   for(float side:{-10.f,10.f}){
    auto f=a.point(side,0),q=b.point(side,0);
    advance=std::min(advance,(q.x-f.x)*a.s+(q.z-f.z)*a.c);
   }
  }
  for(int j=int(points.size())-20;j>=std::max(0,int(points.size())-450);j--)
   gap=std::min(gap,std::hypot(points[j].x-b.x,points[j].z-b.z));
  points.push_back(b);
 }
 std::printf("%s %.1fm radius %.2fm separation %.2fm min edge progress %.2fm\n",name,t.length,radius,gap,advance);
 std::fflush(stdout);
 assert(radius>12&&gap>22&&advance>.2f);
 check(t,0,theme,true);check(t,int(t.length/200),theme,true);
 Game g;g.setTraffic(3);t.start(g);
 for(int k=0;k<450;k++){
  t.tick(g,1/60.f,0,true,false);
  for(int j=0;j<g.slots;j++){
   auto& car=g.cars[j];
   assert((car.speed>0)==(car.lane>0));
   t.pose(t.at+car.previous,car.lane,x,z,a);
   assert(std::abs(rad(car.dir-a))<.003f);
  }
 }
}
}
int main(){
 auto start=std::chrono::steady_clock::now();
 asset("coast",1,19325.2f);asset("lake",2,6772.45f);asset("taipei",0,5006.43f);
 route({0,0,0,3000});
 route({0,0,0,300,235,300,259,76,38,76,52,330,-72,420});
 route({0,0,0,382,44,436,80,354,80,52,0,0});
 route({115000,103000,114697,102925,114697,102760,114860,102250});
 route({0,0,230,0});
 Tour t;assert(t.load({0,0,0,120000}));
 for(int i=0;i<=600;i+=11)check(t,i,i%4,false);
 check(t,600,1,true);
 auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 for(auto n:maximum)std::printf("%zu ",n);
 std::printf("max vertices. %d route windows checked, %d finish gates in %.2fs.\n",variants,finishCount,elapsed);
}

