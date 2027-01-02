#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include <map>
#include <set>
// Lamps and trees of the real city that can be brought down. Every tile tells
// where they stand and which of its triangles are theirs. When one breaks its
// triangles are emptied, and a copy of it falls over, lies there, and is gone.
namespace ND {
struct Toppled {
 struct Range {uint32_t first,count;};
 struct Prop {float x,y,z;bool tree;uint32_t seed;float a,b,c;std::vector<Range> parts;};
 struct Falling {std::vector<V> mesh;float x,y,z,dx,dz,angle=0,rate=0,age=0,rest=1.5f,slide=0;};
 std::array<std::vector<Prop>,Stream::base[1]> tiles;
 std::vector<Game::Stand> stands;std::vector<std::pair<int,int>> where; // Slot and index of each.
 std::set<std::pair<int,int>> gone;std::vector<Falling> falling;bool stale=true;
 static std::pair<int,int> key(float x,float z){return {int(std::lround(x*4)),int(std::lround(z*4))};}
 // Called with the mesh while it is still in ordinary memory.
 void list(int slot,const std::vector<V>& v,float ox,float oz){
  auto& out=tiles[slot];out.clear();std::map<std::pair<int,int>,int> seen;stale=true;
  for(size_t i=0;i+2<v.size();i+=3){
   if(!(v[i].kind&Real::Level::Foot))continue;
   const bool tree=(v[i].kind&0xffu)==9;const uint32_t level=v[i].kind&0x1700u;size_t end=i+3;
   while(end<v.size()&&!(v[end].kind&Real::Level::Foot)&&(v[end].kind&0x1700u)==level&&(tree||(v[end].kind&0xffu)<=3||(v[end].kind&0xffu)==26))end+=3;
   const float x=ox+v[i].x,z=oz+v[i].z;auto k=key(x,z);auto at=seen.find(k);
   if(at==seen.end()){at=seen.emplace(k,int(out.size())).first;out.push_back({x,v[i].y,z,tree,v[i].rgb,v[i].nx,v[i].ny,v[i].nz,{}});}
   out[at->second].parts.push_back({uint32_t(i),uint32_t(end-i)});i=end-3;
  }
 }
 static void empty(V* tile,const Prop& p,float ox,float oz){
  const V nothing{p.x-ox,p.y-1.f,p.z-oz,0,0,1,0,0};for(const auto& r:p.parts)for(uint32_t i=0;i<r.count;i++)tile[r.first+i]=nothing;
 }
 void gather(const Stream::Set& live){
  if(!stale)return;stale=false;stands.clear();where.clear();
  for(const auto& t:live.chunks)if(!t.lod&&t.count)for(size_t i=0;i<tiles[t.slot].size();i++){
   const auto& p=tiles[t.slot][i];if(gone.count(key(p.x,p.z)))continue;
   Game::Stand s;s.x=p.x;s.y=p.y;s.z=p.z;s.tree=p.tree;s.size=p.tree?p.a:7.6f;s.r=p.tree?.035f*p.a:.085f;stands.push_back(s);where.push_back({t.slot,int(i)});
  }
 }
 void fell(const Prop& p,const Game::Stand& s){
  gone.insert(key(p.x,p.z));if(gone.size()>4000)gone.erase(gone.begin());
  Falling f;f.x=p.x;f.y=p.y;f.z=p.z;f.dx=s.dx;f.dz=s.dz;f.rate=std::min(3.4f,.5f+s.push*.09f);f.slide=s.push>5.f?std::min(26.f,s.push*.85f):0.f; // Carried along on the bonnet.
  f.rest=p.tree?1.32f:1.55f;
  Real::Painter q{f.mesh,p.x,p.z};if(p.tree)Real::tree(q,{p.x,p.y,p.z},p.a,p.seed,2);else Real::lamp(q,{p.x,p.y,p.z},p.a,p.b,p.c*.5f,p.seed!=0);
  for(auto& v:f.mesh)v.y-=p.y;
  if(!p.tree)for(auto& v:f.mesh)if(v.kind==26){v.kind=0;v.rgb=0x33363a;} // The light goes out.
  if(falling.size()>=14)falling.erase(falling.begin());falling.push_back(std::move(f));
 }
 void tick(float dt){
  for(auto& f:falling){
   f.age+=dt;
   if(f.slide>.1f){f.x+=f.dx*f.slide*dt;f.z+=f.dz*f.slide*dt;f.slide*=std::exp(-2.3f*dt);const auto g=Real::city().ground(f.x,f.z,f.y+.8f,1.5f);f.y+=(g.y-f.y)*std::min(1.f,dt*10.f);}
   if(f.angle<f.rest||f.rate<0){f.rate+=dt*(3.1f*std::sin(f.angle)+.2f);f.angle+=f.rate*dt;if(f.angle>=f.rest){f.angle=f.rest;f.rate=f.rate>.7f?-.22f*f.rate:0.f;}}
  }
  while(!falling.empty()&&falling.front().age>14.f)falling.erase(falling.begin());
 }
 // eyeX, eyeZ, s, c: the camera and where it looks. What fell between it and
 // the car is left out, like standing trees in Visibility.h.
 void draw(std::vector<V>& out,size_t room,float eyeX,float eyeZ,float sa,float ca)const{
  for(size_t k=falling.size();k-->0;){
   const auto& f=falling[k];{const float X=f.x-eyeX,Z=f.z-eyeZ,on=X*sa+Z*ca;if(on>-8.f&&on<9.4f&&std::abs(X*ca-Z*sa)<4.2f)continue;}
   if(out.size()+f.mesh.size()>room)break;
   const float s=std::sin(f.angle),c=std::cos(f.angle),sink=std::max(0.f,f.age-11.f)*.5f;
   for(V v:f.mesh){
    // Turned about its foot, in the plane it falls in.
    const float on=v.x*f.dx+v.z*f.dz,x=v.x-on*f.dx,z=v.z-on*f.dz,a=on*c+v.y*s,h=v.y*c-on*s;v.x=f.x+x+a*f.dx;v.z=f.z+z+a*f.dz;v.y=f.y+std::max(h,.02f)-sink;
    const float n=v.nx*f.dx+v.nz*f.dz,nx=v.nx-n*f.dx,nz=v.nz-n*f.dz,m=n*c+v.ny*s,u=v.ny*c-n*s;v.nx=nx+m*f.dx;v.nz=nz+m*f.dz;v.ny=u;out.push_back(v);
   }
  }
 }
};
}
