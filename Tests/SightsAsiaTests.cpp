// The landmarks of Taiwan, Japan and South Korea: the table and the shapes of its kinds.
#include "../Preview/Mesh.h"
#include "../Source/NeonDrive/Sights.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("line %d: %s (%s)\n",__LINE__,#x,at);std::exit(1);}}while(0)
static constexpr Sights::Sight Rows[]={
#include "../Source/NeonDrive/SightsAsia.inc"
};
static size_t most=0,mostFar=0;static const char* mostName="";
static void shape(int kind,float a,float b,float h,const char* at){
 const float w=a*2,d=b*2,top=h*1.3f;
 for(int lod:{0,2}){
  std::vector<V> v;Real::Painter p{v,0,0};CHECK(Real::SightsAsia::shape(kind,p,0,0,0,w,d,0,top,lod));
  CHECK(!v.empty()&&v.size()%3==0&&v.size()<(lod?1800u:9000u));float x=0,z=0,y0=1e9f,y1=-1e9f;
  for(const auto& q:v){CHECK(std::isfinite(q.x+q.y+q.z+q.nx+q.ny+q.nz));x=std::max(x,std::abs(q.x));z=std::max(z,std::abs(q.z));y0=std::min(y0,q.y);y1=std::max(y1,q.y);}
  if(!(x<=w*1.12f+.5f&&z<=d*1.12f+.5f&&y1<=top*1.02f+.3f&&y1>top*.85f&&y0<=.01f))std::printf("%.2f %.2f of %.1f %.1f, %.2f to %.2f of %.1f, lod %d\n",x,z,w,d,y0,y1,top,lod);
  CHECK(x<=w*1.12f+.5f&&z<=d*1.12f+.5f);CHECK(y1<=top*1.02f+.3f&&y1>top*(lod?.85f:.9f));CHECK(y0<=.01f);
  if(lod)mostFar=std::max(mostFar,v.size());else if(v.size()>most){most=v.size();mostName=at;}
 }
}
int main(){
 constexpr int n=int(sizeof(Rows)/sizeof(Rows[0]));int kinds[101]={};
 for(int i=0;i<n;i++){
  const auto& s=Rows[i];const char* at=s.name;
  CHECK(std::isfinite(s.lon+s.lat+s.halfW+s.halfD+s.height+s.turn+s.clear));CHECK(s.lon>117&&s.lon<146&&s.lat>21&&s.lat<46);
  CHECK((s.kind>=1&&s.kind<=Real::MarkShaft)||(s.kind>=61&&s.kind<=100));CHECK(s.halfW>.5f&&s.halfW<200&&s.halfD>.5f&&s.halfD<200&&s.height>2&&s.height<700);
  CHECK(s.turn>=0&&s.turn<=360&&s.clear>5&&s.clear<300&&s.name[0]);
  for(int j=0;j<i;j++)CHECK(std::strcmp(s.name,Rows[j].name)&&(std::abs(s.lon-Rows[j].lon)>1e-5||std::abs(s.lat-Rows[j].lat)>1e-5));
  kinds[s.kind]++;if(s.kind>=61)shape(s.kind,s.halfW,s.halfD,s.height,s.name);
 }
 // Kinds the table does not use yet must stand as well.
 for(int k=61;k<=100;k++)if(!kinds[k])shape(k,12,10,40,"a plain size");
 const char* at="other kinds";std::vector<V> v;Real::Painter p{v,0,0};CHECK(!Real::SightsAsia::shape(60,p,0,0,0,9,9,0,9,0)&&!Real::SightsAsia::shape(21,p,0,0,0,9,9,0,9,0));
 std::printf("%d landmarks, most vertices %zu (%s), far %zu\n",n,most,mostName,mostFar);
}
