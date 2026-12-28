#pragma once
#include "TyreTrails.h"
#include "PipelineStore.h"
#include <cstdio>
#include <string>
#include <vector>

// Rubber the player has left anywhere in the world, kept between drives and
// between versions. The oldest marks make room for new ones, and rain wears
// them down slowly.
struct RoadMemory {
 struct Old {float x0,z0,x1,z1;int32_t rx,rz;float a0,a1;};
 static constexpr uint32_t magic=0x4e445242,version=1;
 static constexpr size_t most=9000;
 static constexpr int visible=1100;
 std::vector<Old> marks;std::vector<float> age;
 size_t next=0;bool dirty=false;
 // Three short pieces of each wheel become one long piece.
 TyreTrails::Mark first[2]{};int joined[2]{};float worn=0;

 void add(const TyreTrails::Mark& m,int wheel,int64_t rx,int64_t rz){
  auto& f=first[wheel];int& n=joined[wheel];
  if(n&&(std::hypot(m.x0-f.x1,m.z0-f.z1)>.05f)){put(f,rx,rz);n=0;}
  if(!n){f=m;n=1;return;}
  f.x1=m.x1;f.z1=m.z1;f.a1=m.a1;
  if(++n>=3){put(f,rx,rz);n=0;}
 }
 void put(const TyreTrails::Mark& m,int64_t rx,int64_t rz){
  if(m.a0+m.a1<.30f||std::abs(rx)>2000000000||std::abs(rz)>2000000000)return;
  const Old o{m.x0,m.z0,m.x1,m.z1,int32_t(rx),int32_t(rz),m.a0,m.a1};
  if(marks.size()<most){marks.push_back(o);age.push_back(0);}
  else{marks[next]=o;age[next]=0;next=(next+1)%most;}
  dirty=true;
 }
 void tick(float dt,float rain){
  for(auto& t:age)t=std::min(t+dt,60.f);
  worn+=dt*rain;
  if(worn>20.f){
   // An hour and a half of steady rain halves a mark.
   const float keep=std::exp(-worn/7800.f);worn=0;dirty=true;
   for(auto& m:marks){m.a0*=keep;m.a1*=keep;}
  }
 }
 void draw(std::vector<ND::V>& out,int64_t rx,int64_t rz,float eyeX,float eyeZ)const{
  int left=visible;
  for(size_t k=marks.size();k-->0&&left;){
   const auto& m=marks[(k+next)%marks.size()];
   if(m.rx!=rx||m.rz!=rz)continue;
   const float X=m.x1-eyeX,Z=m.z1-eyeZ,rr=X*X+Z*Z;
   if(rr>95.f*95.f)continue;
   // Takes over while the fresh, darker trail fades.
   const float in=ND::sat((age[(k+next)%marks.size()]-9.f)/6.f,0.f,1.f)*ND::sat((95.f-std::sqrt(rr))/25.f,0.f,1.f)*.62f;
   if(in<=0)continue;
   const float dx=m.x1-m.x0,dz=m.z1-m.z0,l=std::hypot(dx,dz);
   if(l<.05f||l>8.f)continue;
   const float nx=-dz/l*.12f,nz=dx/l*.12f;
   auto at=[&](int end,float e){out.push_back({(end?m.x1:m.x0)+nx*e,.0255f,(end?m.z1:m.z0)+nz*e,0,e,0,(end?m.a1:m.a0)*in,93});};
   at(0,-1);at(0,1);at(1,1);at(1,1);at(1,-1);at(0,-1);left--;
  }
 }
 struct Head {uint32_t magic,version,count,next;uint64_t sum;};
 bool save(const std::string& path){
  if(path.empty()||!dirty)return false;
  const std::string part=path+".part";
  FILE* f=fopen(part.c_str(),"wb");if(!f)return false;
  const auto* data=reinterpret_cast<const uint8_t*>(marks.data());const size_t bytes=marks.size()*sizeof(Old);
  const Head h{magic,version,uint32_t(marks.size()),uint32_t(next),bytes?ND::PipelineStore::digest(data,bytes):0};
  bool ok=fwrite(&h,sizeof(h),1,f)==1&&(!bytes||fwrite(data,1,bytes,f)==bytes);
  ok=!fclose(f)&&ok;
#ifdef _WIN32
  if(ok)remove(path.c_str());
#endif
  ok=ok&&!rename(part.c_str(),path.c_str());
  if(ok)dirty=false;else remove(part.c_str());
  return ok;
 }
 bool load(const std::string& path){
  FILE* f=path.empty()?nullptr:fopen(path.c_str(),"rb");
  if(!f)return false;
  Head h{};std::vector<Old> read;
  bool ok=fread(&h,sizeof(h),1,f)==1&&h.magic==magic&&h.version==version&&h.count<=most&&h.next<=h.count;
  if(ok){read.resize(h.count);ok=!h.count||fread(read.data(),sizeof(Old),h.count,f)==h.count;}
  fclose(f);
  if(ok&&h.count)ok=ND::PipelineStore::digest(reinterpret_cast<const uint8_t*>(read.data()),read.size()*sizeof(Old))==h.sum;
  if(!ok)return false;
  for(const auto& m:read)if(!std::isfinite(m.x0+m.x1+m.z0+m.z1+m.a0+m.a1))return false;
  marks=std::move(read);age.assign(marks.size(),60.f);next=h.count==most?h.next%most:0;dirty=false;
  return true;
 }
};
