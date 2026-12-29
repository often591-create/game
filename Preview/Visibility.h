#pragma once
#include "DriveVertex.h"
#include "DrawPlan.h"
#include <algorithm>

namespace ND {
// Only the raster draw list changes. Keep the vertex stream and all offsets
// intact for BLAS construction, reflection hit lookups and shadows.
struct Visibility {
 struct Bounds {
  float x0,y0,z0,x1,y1,z1;
  static Bounds of(const V* p,unsigned n){
   Bounds b{p->x,p->y,p->z,p->x,p->y,p->z};
   for(unsigned i=1;i<n;i++){
    b.x0=std::min(b.x0,p[i].x);b.x1=std::max(b.x1,p[i].x);
    b.y0=std::min(b.y0,p[i].y);b.y1=std::max(b.y1,p[i].y);
    b.z0=std::min(b.z0,p[i].z);b.z1=std::max(b.z1,p[i].z);
   }
   return b;
  }
 };
 // Classes are only used after clipping. The prepass and RT acceleration
 // structures consume the same original triangles and instance offsets.
 enum Material : uint8_t { Mixed, Solid, Road };
 static Material material(unsigned kind){
  switch(kind){
   case 2:case 10:case 11:case 31:return Road;
   case 4:case 5:case 7:case 12:return Mixed;
   default:return Solid;
  }
 }
 struct Mesh {
  static constexpr unsigned step=72;
  struct Block { Bounds bounds; unsigned vertices; Material family; };
  std::vector<Block> blocks;
  std::vector<Bounds> walls;
  unsigned size=0;
  void build(const std::vector<V>& v){
   blocks.clear();walls.clear();
   size=unsigned(v.size());
   // Flat material is taken from the provoking vertex. Never split a triangle.
   for(unsigned i=0;i<size;){
    Material family=material(v[i].kind);
    unsigned end=i+3;
    while(end<size&&end<i+step&&material(v[end].kind)==family)end+=3;
    end=std::min(end,size);
    blocks.push_back({Bounds::of(v.data()+i,end-i),end-i,family});
    i=end;
   }
   // Only accept exact opaque rectangles with the two triangles emitted
   // by Mesh.h. Never infer coverage from a building's bounding box.
   for(size_t i=0;i+5<v.size();i+=3){
    const V* p=v.data()+i;
    if(p->kind>1||p[0].x!=p[3].x||p[0].y!=p[3].y||p[0].z!=p[3].z||
       p[2].x!=p[4].x||p[2].y!=p[4].y||p[2].z!=p[4].z)continue;
    auto vertical=[](const V& a,const V& b){return a.x==b.x&&a.z==b.z;};
    // Cyclic axes in emit(): on X faces the first edge is vertical,
    // on Z faces the second edge is vertical.
    if(!((vertical(p[0],p[1])&&vertical(p[5],p[2])&&p[0].y==p[5].y&&p[1].y==p[2].y)||
         (vertical(p[0],p[5])&&vertical(p[1],p[2])&&p[0].y==p[1].y&&p[5].y==p[2].y)))continue;
    if(std::abs(p[0].y-p[2].y)<5.f)continue;
    if(p[0].x!=p[2].x&&p[0].z!=p[2].z)continue;
    if(std::abs(p[0].x-p[2].x)+std::abs(p[0].z-p[2].z)<5.f)continue;
    walls.push_back(Bounds::of(p,6));
   }
  }
 };
 struct Rect {float left,right,bottom,top,back;};
 struct View {
  float x,y,z,sa,ca,horizontal,up,down;
  // Ratios are in camera space, before the focal length and lens shift.
  // Use the shader's yaw, including steering, instead of the chase axis.
  View(float X,float Y,float Z,float yaw,float focal,float aspect,float shift):
   x(X),y(Y),z(Z),sa(std::sin(yaw)),ca(std::cos(yaw)),horizontal(aspect/focal),
   up((1.f-.154f-shift)/focal),down((1.f+.154f+shift)/focal){}
 };
 static constexpr unsigned maxWalls=8,limit=3072;
 std::array<Rect,maxWalls> covers{};
 unsigned wallCount=0,count=0,outside=0,hidden=0;
 std::array<DrawPlan::Command,limit> commands{};
 std::array<Material,limit> families{};
 void begin(){wallCount=count=outside=hidden=0;}
 // The projection of a vertical rectangle is a trapezoid. Intersect
 // both upright edges' Y intervals to get a strictly interior rectangle.
 void cover(const View& v,const Bounds& b,float tx,float tz){
  auto edge=[&](float x,float z){
   x+=tx-v.x;z+=tz-v.z;
   float d=x*v.sa+z*v.ca;
   if(d<1.f||d>100.f)return Rect{};
   float u=(x*v.ca-z*v.sa)/d;
   return Rect{u,u,(b.y0-v.y)/d,(b.y1-v.y)/d,d};
  };
  auto a=edge(b.x0,b.z0),c=edge(b.x1,b.z1);
  if(!a.back||!c.back)return;
  const float pad=.004f;
  Rect r{std::min(a.left,c.left)+pad,std::max(a.left,c.left)-pad,
         std::max(a.bottom,c.bottom)+pad,std::min(a.top,c.top)-pad,std::max(a.back,c.back)};
  if(r.right<=r.left||r.top<=r.bottom||r.right< -v.horizontal||r.left>v.horizontal||
     r.bottom>v.up||r.top< -v.down)return;
  // Keep the largest useful screens. This budget cannot discard geometry.
  auto area=[&](const Rect& q){
   return (std::min(q.right,v.horizontal)-std::max(q.left,-v.horizontal))*
          (std::min(q.top,v.up)-std::max(q.bottom,-v.down));
  };
  if(wallCount<maxWalls)covers[wallCount++]=r;
  else{
   auto small=std::min_element(covers.begin(),covers.end(),[&](auto a,auto b){return area(a)<area(b);});
   if(area(*small)<area(r))*small=r;
  }
 }
 enum Result { Keep,Outside,Hidden };
 Result classify(const View& v,const Bounds& b,float tx=0,float tz=0)const{
  float x=(b.x0+b.x1)*.5f+tx-v.x,z=(b.z0+b.z1)*.5f+tz-v.z;
  float dx=(b.x1-b.x0)*.5f,dz=(b.z1-b.z0)*.5f;
  float depth=x*v.sa+z*v.ca,side=x*v.ca-z*v.sa;
  float span=dx*std::abs(v.sa)+dz*std::abs(v.ca);
  float width=dx*std::abs(v.ca)+dz*std::abs(v.sa);
  // Expand to cover differences in CPU/GPU trigonometry and clip rounding.
  float near=depth-span-.08f,far=depth+span+.08f;
  float left=side-width-.08f,right=side+width+.08f;
  float low=b.y0-v.y-.08f,high=b.y1-v.y+.08f;
  if(far<=0||left>far*v.horizontal||right< -far*v.horizontal||
     low>std::max(near*v.up,far*v.up)||high< -std::max(near*v.down,far*v.down))return Outside;
  // No division, no previous-frame data. All corners must lie behind
  // the wall and strictly inside its silhouette, with a D32 depth gap.
  for(unsigned i=0;i<wallCount;i++){
   const auto& r=covers[i];
   if(near>r.back+4.f&&left>std::max(r.left*near,r.left*far)&&right<std::min(r.right*near,r.right*far)&&
      low>std::max(r.bottom*near,r.bottom*far)&&high<std::min(r.top*near,r.top*far))return Hidden;
  }
  return Keep;
 }
 bool append(Result result,unsigned first,unsigned vertices,unsigned instance=0,Material family=Mixed){
  if(result==Outside){outside+=vertices;return true;}
  if(result==Hidden){hidden+=vertices;return true;}
  if(count&&families[count-1]==family&&commands[count-1].firstInstance==instance&&
     commands[count-1].firstVertex+commands[count-1].vertexCount==first){
   commands[count-1].vertexCount+=vertices;
   return true;
  }
  if(count==limit)return false;
  families[count]=family;
  commands[count++]={vertices,1,first,instance};
  return true;
 }
 bool add(const View& v,const Mesh& mesh,float tx,float tz,DrawPlan::Command d){
  if(mesh.size!=d.vertexCount)return false;
  unsigned i=0;
  for(auto& b:mesh.blocks){
   if(!append(classify(v,b.bounds,tx,tz),d.firstVertex+i,b.vertices,d.firstInstance,b.family))return false;
   i+=b.vertices;
  }
  return true;
 }
};
}
