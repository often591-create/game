#pragma once
#include "DriveVertex.h"
#include "DrawPlan.h"
#include <algorithm>
#include <cstdlib>

namespace ND {
// Only the raster draw list changes. Keep the vertex stream and all offsets
// intact for BLAS construction, reflection hit lookups and shadows.
struct Visibility {
 // See levelled() in RealMesh.h.
 struct Level {static constexpr uint32_t Near=0x100,Mid=0x200,Far=0x400,Foot=0x800,Thin=0x1000;};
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
 // Land: ground and hills, Wall: of houses, Town: such walls beyond 700 m. Far is added to the others.
 enum Material : uint8_t { Mixed, Land, Wall, Town, Solid, Road, Water, Far=8 };
 static constexpr float TownFrom=700.f;
 // Where pixels may share their shading: whatever begins farther off than this, in metres. Zero: nowhere.
 float coarse=0;
 static Material material(unsigned kind){
  switch(kind){
   case 2:case 10:case 11:case 31:return Road;
   case 12:return Water;
   case 36:case 40:return Land;
   case 35:return Wall;
   case 4:case 5:case 7:return Mixed;
   default:return Solid;
  }
 }
 struct Mesh {
  static constexpr unsigned step=72;
  // near and far: the distance range, from the foot at x and z, at which a
  // level of detail is drawn. Everything else is drawn at any distance.
  struct Block { Bounds bounds; unsigned vertices; Material family; float x=0,z=0,near=0,far=0; };
  // An upright wall of a building in the real city, at any angle, and whether
  // it goes on from the wall before it.
  struct Panel { float x0,z0,x1,z1,low,high; bool joined; };
  static constexpr float Fine=46.f,Coarse=125.f,Sparse=210.f; // Every other tree deep in the woods.
  std::vector<Block> blocks;
  std::vector<Bounds> walls;
  std::vector<Panel> panels;
  unsigned size=0;
  // Which levels each tree got before its tile was full.
  std::vector<std::array<float,3>> held;
  bool has(float x,float z,uint32_t level)const{
   const std::array<float,3> key{x,z,float(level)};return std::binary_search(held.begin(),held.end(),key);
  }
  void levels(const std::vector<V>& v,unsigned all){
   held.clear();for(unsigned i=size;i<all;i+=3)if(v[i].kind&Level::Foot)held.push_back({v[i].x,v[i].z,float(v[i].kind&(Level::Near|Level::Far))});
   std::sort(held.begin(),held.end());
  }
  void build(const std::vector<V>& v){
   blocks.clear();walls.clear();panels.clear();
   size=unsigned(v.size());const unsigned all=size;
   for(unsigned i=0;i<all;i+=3)if(v[i].kind&(Level::Near|Level::Far)){size=i;break;}
   levels(v,all);
   // Flat material is taken from the provoking vertex. Never split a triangle.
   const V* foot=nullptr;
   for(unsigned i=0;i<all;){
    const uint32_t level=v[i].kind&(Level::Near|Level::Mid|Level::Far|Level::Thin);
    if(v[i].kind&Level::Foot)foot=&v[i];
    Material family=material(v[i].kind&0xff);
    unsigned end=i+3;
    while(end<all&&end!=size&&end<i+step&&material(v[end].kind&0xff)==family&&(v[end].kind&0x1f00)==level)end+=3;
    end=std::min(end,all);
    const bool empty=(v[i].kind&Level::Foot)&&end>i+3;
    Block b{Bounds::of(v.data()+i+(empty?3:0),end-i-(empty?3:0)),end-i,family};
    if(level&&foot){
     b.x=foot->x;b.z=foot->z;const bool fine=has(b.x,b.z,Level::Near),coarse=has(b.x,b.z,Level::Far);
     b.near=level==Level::Mid?fine?Fine:0.f:level==Level::Far?Coarse:0.f;
     b.far=level==Level::Mid?coarse?Coarse:1e9f:level==Level::Near?Fine:level==Level::Thin?Sparse:1e9f;
    }
    blocks.push_back(b);
    i=end;
   }
   // The walls of houses: two triangles between two upright edges.
   for(unsigned i=0;i+5<size;i+=3){
    const V* p=v.data()+i;if(p->kind!=35||p[3].kind!=35)continue;
    if(p[0].x!=p[1].x||p[0].z!=p[1].z||p[2].x!=p[5].x||p[2].z!=p[5].z||p[0].x!=p[3].x||p[0].y!=p[3].y||p[0].z!=p[3].z||
       p[2].x!=p[4].x||p[2].y!=p[4].y||p[2].z!=p[4].z||p[1].y!=p[2].y||p[0].y!=p[5].y)continue;
    Panel q{p[0].x,p[0].z,p[2].x,p[2].z,p[0].y,p[1].y,false};
    if(!panels.empty()){const auto& o=panels.back();q.joined=o.x1==q.x0&&o.z1==q.z0&&o.low==q.low&&o.high==q.high;}
    panels.push_back(q);i+=3;
   }
   // Only accept exact opaque rectangles with the two triangles emitted
   // by Mesh.h. Never infer coverage from a building's bounding box.
   for(size_t i=0;i+5<size;i+=3){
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
 void begin(){wallCount=count=outside=hidden=0;screened=false;}
 // A coarse picture of the nearest house walls. A cell only counts when one
 // front covers all of it, and holds the furthest point of that front, so what
 // is found behind it cannot be seen. Neighbouring walls of a house are drawn
 // as one, or every corner would leave a slit.
 static constexpr int Columns=256,Rows=96;
 std::array<float,Columns*Rows> front{};bool screened=false;
 std::vector<Mesh::Panel> strip;
 void screens(const View& v,const Mesh& mesh,float tx,float tz){
  if(mesh.panels.empty())return;
#ifdef HOST_VIEW
  if(std::getenv("OPEN"))return;
#endif
  if(!screened){screened=true;front.fill(0);}
  size_t i=0;const size_t n=mesh.panels.size();
  while(i<n){
   // One house: a closed ring of joined walls. Then its runs that face us.
   size_t end=i+1;while(end<n&&mesh.panels[end].joined)end++;
   strip.clear();
   for(size_t k=i;k<end;k++){
    auto q=mesh.panels[k];q.x0+=tx-v.x;q.x1+=tx-v.x;q.z0+=tz-v.z;q.z1+=tz-v.z;
    // Corners run clockwise from above: outside is to the left of the wall.
    const bool faces=(q.z1-q.z0)*q.x0-(q.x1-q.x0)*q.z0>0;
    if(!faces){run(v);continue;}
    strip.push_back(q);
   }
   run(v);i=end;
  }
 }
 void run(const View& v){
  if(strip.empty())return;
  const float low=strip[0].low-v.y,high=strip[0].high-v.y;const size_t n=strip.size();
  // Along the run: the ratio across the screen and one over the depth.
  struct P {float u,w;};static thread_local std::vector<P> line;line.clear();
  auto flush=[&]{
   if(line.size()>1){
    if(line.front().u>line.back().u)std::reverse(line.begin(),line.end());
    const float scale=Columns/(2*v.horizontal);
    const float a=(line.front().u+v.horizontal)*scale,b=(line.back().u+v.horizontal)*scale;
    const int c0=std::max(0,int(std::ceil(a+.02f))),c1=std::min(Columns,int(std::floor(b-.02f)));size_t k=0;
    auto at=[&](float u,size_t& s){while(s+2<line.size()&&line[s+1].u<u)s++;const auto& p=line[s];const auto& q=line[s+1];return p.w+(q.w-p.w)*sat((u-p.u)/std::max(1e-6f,q.u-p.u),0.f,1.f);};
    for(int c=c0;c<c1;c++){
     const float u0=c/scale-v.horizontal,u1=(c+1)/scale-v.horizontal;
     float w0=at(u0,k),w1=w0;size_t m=k;const float e=at(u1,m);w0=std::min(w0,e);w1=std::max(w1,e);
     for(size_t s=k+1;s<=m;s++){w0=std::min(w0,line[s].w);w1=std::max(w1,line[s].w);}
     const float top=high*(high>0?w0:w1),bottom=low*(low>0?w1:w0);
     const float step=(v.up+v.down)/Rows;
     const int r0=std::max(0,int(std::ceil((bottom+v.down)/step+.02f))),r1=std::min(Rows,int(std::floor((top+v.down)/step-.02f)));
     for(int r=r0;r<r1;r++){float& f=front[size_t(c)*Rows+r];f=std::max(f,w0);}
    }
   }
   line.clear();
  };
  constexpr float Clip=1.f;
  for(size_t i=0;i<n;i++){
   const auto& q=strip[i];
   float d0=q.x0*v.sa+q.z0*v.ca,s0=q.x0*v.ca-q.z0*v.sa,d1=q.x1*v.sa+q.z1*v.ca,s1=q.x1*v.ca-q.z1*v.sa;
   if(d0<Clip&&d1<Clip){flush();continue;}
   const bool in=d0>=Clip,out=d1>=Clip;
   if(!in){flush();const float t=(Clip-d0)/(d1-d0);s0+=t*(s1-s0);d0=Clip;}
   if(!out){const float t=(Clip-d1)/(d0-d1);s1+=t*(s0-s1);d1=Clip;}
   if(line.empty())line.push_back({s0/d0,1/d0});
   line.push_back({s1/d1,1/d1});
   if(!out)flush();
  }
  flush();strip.clear();
 }
 // Whether a box in camera space lies behind the walls everywhere it shows.
 bool behind(const View& v,float near,float far,float left,float right,float low,float high)const{
  if(!screened||near<4.f)return false;
  const float scale=Columns/(2*v.horizontal),step=(v.up+v.down)/Rows,w=1.f/(near-.35f);
  const float u0=std::min(left/near,left/far),u1=std::max(right/near,right/far),h0=std::min(low/near,low/far),h1=std::max(high/near,high/far);
  const int c0=std::max(0,int(std::floor((u0+v.horizontal)*scale-.02f))),c1=std::min(Columns-1,int(std::floor((u1+v.horizontal)*scale+.02f)));
  const int r0=std::max(0,int(std::floor((h0+v.down)/step-.02f))),r1=std::min(Rows-1,int(std::floor((h1+v.down)/step+.02f)));
  if(c0>c1||r0>r1)return false;
  // The top is where most things stick out, so look there first.
  for(int c=c0;c<=c1;c++)if(front[size_t(c)*Rows+r1]<=w)return false;
  for(int c=c0;c<=c1;c++)for(int r=r0;r<r1;r++)if(front[size_t(c)*Rows+r]<=w)return false;
  return true;
 }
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
  return behind(v,near,far,left,right,low,high)?Hidden:Keep;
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
 // One change of pipeline per family instead of one per tile and object.
 void sort(unsigned from){
  std::array<unsigned,16> at;at.fill(from);
  for(unsigned i=from;i<count;i++)for(unsigned f=families[i]+1u;f<16;f++)at[f]++;
  const auto was=commands;const auto kind=families;
  for(unsigned i=from;i<count;i++){const unsigned to=at[kind[i]]++;commands[to]=was[i];families[to]=kind[i];}
 }
 bool add(const View& v,const Mesh& mesh,float tx,float tz,DrawPlan::Command d){
  if(mesh.size!=d.vertexCount)return false;
  // A short stretch that need not be drawn costs less than a draw of its own.
  unsigned i=0,gap=0,out=0;constexpr unsigned Bridge=360;
  for(auto& b:mesh.blocks){
   if(b.far>0){
    const float x=b.x+tx-v.x,z=b.z+tz-v.z,d=x*x+z*z;
    // A tree right at the camera, or between it and the car, would cover the
    // car with a few huge leaves. It keeps its shadow.
    bool inWay=false;if(d<104.f){const float X=b.x+tx-v.x,Z=b.z+tz-v.z,on=X*v.sa+Z*v.ca,aside=X*v.ca-Z*v.sa;inWay=on>-3.f&&on<9.4f&&std::abs(aside)<3.4f-.28f*std::max(0.f,on-5.f);}
    if(inWay||d<b.near*b.near||d>=b.far*b.far){i+=b.vertices;gap=Bridge+1;out=0;continue;}
   }
   const Result seen=classify(v,b.bounds,tx,tz);
   Material family=b.family;
   if((coarse>0||family==Wall)&&seen==Keep){
    const float X=std::max({b.bounds.x0+tx-v.x,v.x-b.bounds.x1-tx,0.f}),Y=std::max({b.bounds.y0-v.y,v.y-b.bounds.y1,0.f}),Z=std::max({b.bounds.z0+tz-v.z,v.z-b.bounds.z1-tz,0.f});
    const float away=X*X+Y*Y+Z*Z;if(family==Wall&&away>TownFrom*TownFrom)family=Town;if(coarse>0&&away>coarse*coarse)family=Material(family+Far);}
   if(seen==Keep){
    if(gap&&gap<=Bridge&&count&&families[count-1]==family&&commands[count-1].firstInstance==d.firstInstance&&
       commands[count-1].firstVertex+commands[count-1].vertexCount+gap==d.firstVertex+i){
     commands[count-1].vertexCount+=gap;outside-=out;hidden-=gap-out;
    }
    gap=out=0;
   }else if(count&&((families[count-1]&7)==b.family||b.family==Wall&&(families[count-1]&7)==Town)){gap+=b.vertices;out+=seen==Outside?b.vertices:0;}
   else gap=Bridge+1; // Another pipeline draws what lies between.
   if(!append(seen,d.firstVertex+i,b.vertices,d.firstInstance,family))return false;
   i+=b.vertices;
  }
  return true;
 }
};
}
