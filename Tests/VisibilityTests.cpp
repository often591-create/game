#include "../Preview/Mesh.h"
#include "../Preview/Visibility.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace ND;
using Vis=Visibility;
static void clipping(){
 Vis q;
 Vis::View view{0,2,0,0,1,1,-.154f};
 assert(q.classify(view,{-1,0,-12,1,4,-1})==Vis::Outside);
 assert(q.classify(view,{-1,0,-1,1,4,1})==Vis::Keep);
 assert(q.classify(view,{12,0,9,15,1,11})==Vis::Outside);
 assert(q.classify(view,{10,0,9,15,1,11})==Vis::Keep);
 assert(q.classify(view,{-1,25,9,1,30,11})==Vis::Outside);
 Batch batch;
 box(batch,0,5,12,12,10,4,0x123456,1);
 std::vector<V> mesh;
 emit(batch,mesh);
 Vis::Mesh m;m.build(mesh);
 assert(m.walls.size()==2);
 for(auto& w:m.walls)q.cover(view,w,0,0);
 assert(q.classify(view,{-1,1,30,1,5,32})==Vis::Hidden);
 assert(q.classify(view,{-1,1,30,19,5,32})==Vis::Keep);
 assert(q.classify(view,{-1,1,30,1,28,32})==Vis::Keep);
 assert(q.classify(view,{-1,1,8,1,5,9})==Vis::Keep);
 assert(q.classify(view,{-1,1,10,1,5,11})==Vis::Keep);
 q.begin();
 assert(q.classify(view,{-1,1,30,1,5,32})==Vis::Keep);
 for(unsigned i=0;i<Vis::limit;i++)assert(q.append(Vis::Keep,6*i,3));
 assert(!q.append(Vis::Keep,999999,3));
 // Broken quads cannot occlude.
 mesh.resize(3);m.build(mesh);assert(m.walls.empty());
}
static void silhouettes(){
 std::mt19937 gen(41);
 auto r=[&](float size){return size*float(gen()%10001)*.0001f;};
 int rejected=0;
 for(int i=0;i<50000;i++){
  Vis q;
  Vis::View v{r(8)-4,2,0,r(1.6f)-.8f,1.6f,2,r(.9f)-.45f};
  float plane=5+r(44),w=4+r(31),height=6+r(18);
  q.cover(v,{-w,0,plane,w,height,plane},0,0);
  float x=r(260)-130,y=r(130)-25,z=r(210)-20;
  Vis::Bounds b{x,y,z,x+r(10),y+r(16),z+r(7)};
  auto result=q.classify(v,b);
  if(result==Vis::Keep)continue;
  rejected+=result==Vis::Hidden;
  for(float X:{b.x0,b.x1})for(float Y:{b.y0,b.y1})for(float Z:{b.z0,b.z1}){
   double dx=X-v.x,dy=Y-v.y,dz=Z-v.z;
   double d=dx*v.sa+dz*v.ca,u=dx*v.ca-dz*v.sa;
   if(result==Vis::Outside)
    assert(d<=0||std::abs(u)>v.horizontal*d||dy>v.up*d||dy< -v.down*d);
   else{
    // Independently intersect each eye-to-corner ray with the real wall.
    double t=plane/dz;
    assert(t>0&&t<1&&std::abs(v.x+t*dx)<w&&v.y+t*dy>0&&v.y+t*dy<height);
   }
  }
 }
 assert(rejected>100);
}
int main(){
 clipping();silhouettes();
 uint64_t input=0,outside=0,hidden=0;
 unsigned frames=0,peak=0,over=0,levelled=0;
 for(int coord:{0,1,-47,82,199,-200}){
  auto job=Stream::Cache<V>::prepare({},coord,coord,generateMesh,0,0);
  auto& live=job.view;
  std::array<Vis::Mesh,Stream::base[3]> bounds;
  // Which level of a tree is drawn depends on the distance. Here every vertex
  // is accounted for, so leave the levels out and keep what all distances share.
  for(auto& item:job.writes){
   auto& m=item.second;const auto n=Stream::shared(m,0);bool close=false;
   for(size_t k=n;k<m.size();k++)close|=(m[k].kind&0x100u)!=0,assert(m[k].kind&0x100u);
   levelled+=close;m.resize(n);for(auto& p:m)p.kind&=0xffu;
   bounds[live.chunks[item.first].slot].build(m);
  }
  DrawPlan plan;plan.reset(live);
  for(int i=0;i<72;i++){
   float yaw=i*6.2831853f/72;
   Vis::View v{8,3,112,yaw,1.69f,2.2f,0};
   plan.prepare({v.x,v.z,v.sa,v.ca,v.horizontal});
   Vis q;
   for(unsigned j=0;j<plan.count();j++){
    auto& t=live.chunks[plan.tileIndex(j)];
    assert(t.offset()==plan.data()[j].firstVertex);
    for(auto& w:bounds[t.slot].walls)q.cover(v,w,live.dx(t),live.dz(t));
   }
   bool ok=true;
   for(unsigned j=0;j<plan.count();j++){
    auto& t=live.chunks[plan.tileIndex(j)];
    input+=t.count;
    if(ok)ok=q.add(v,bounds[t.slot],live.dx(t),live.dz(t),plan.data()[j]);
   }
   frames++;if(!ok){over++;continue;}
   outside+=q.outside;hidden+=q.hidden;peak=std::max(peak,q.count);
   unsigned old=0,now=q.outside+q.hidden;
   for(unsigned j=0;j<plan.count();j++)old+=plan.data()[j].vertexCount;
   for(unsigned j=0;j<q.count;j++){
    const auto& d=q.commands[j];
    now+=d.vertexCount;
    bool found=false;
    for(auto& item:job.writes){
     const auto& tile=live.chunks[item.first];
     unsigned start=d.firstVertex-tile.offset();
     if(start>=item.second.size())continue;
     assert(start%3==0 && d.vertexCount%3==0 && start+d.vertexCount<=item.second.size());
     for(unsigned k=start;k<start+d.vertexCount;k+=3){
      unsigned m=item.second[k].kind;
      bool road=m==2||m==10||m==11;
      bool reflective=road||m==4||m==5||m==7||m==12;
      assert((q.families[j]==Vis::Road)==road);
      assert((q.families[j]>=Vis::Land&&q.families[j]<=Vis::Solid)==!reflective);
     }
     found=true;break;
    }
    assert(found);
   }
   assert(old==now);
  }
 }
 assert(outside>input/10&&hidden&&over==0&&levelled>10);
 printf("%u views, %llu coarse vertices, outside %.2f%%, occluded %.2f%%, peak %u draws, %u fallbacks\n",
  frames,(unsigned long long)input,100.*outside/input,100.*hidden/input,peak,over);
}
