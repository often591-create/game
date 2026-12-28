#pragma once
#include "World.h"
#include "RealCity.h"

// Connected roads use a smooth lateral displacement between two junctions.
// Its value and derivative vanish on the straight approaches. Coordinates
// along a road remain useful for routing, AI headway and collision detection.
namespace ND { namespace Bends {
struct Sample {
 float x=0,z=0,dx=0,dz=0;
 float heading(float a)const{
  if(!dx&&!dz)return a;
  float s=std::sin(a),c=std::cos(a);
  return std::atan2(s+dx*c,c+dz*s);
 }
};
inline int amplitude(int x,int z,bool east,int64_t rx,int64_t rz){
 if((!rx&&!rz)||Real::here(rx,rz)||x>=30000||x< -50000||x>=50000||z< -50000||z>=50000)return 0;
 int road=east?z:x;
 if(road==-50000||std::abs(road)==43750)return 0;
 const auto& plan=WorldDetail::planFor(rx,rz);
 int mx=x+(east?625:0),mz=z+(east?0:625);
 if(plan.cityAt(float(mx),float(mz))>=0)return 0;
 // Preserve the turn radii of the existing tight mountain loops.
 int px=int(WorldDetail::passOrigin(float(x))),pz=int(WorldDetail::passOrigin(float(z)));
 if(plan.hasPass(px,pz)&&x<=px+1250&&z<=pz+1250)return 0;
 const auto province=WorldDetail::province(rx,rz);
 uint32_t key=WorldDetail::hash(x/1250,z/1250,uint32_t(province)^uint32_t(province>>32)^(east?0xec4d32u:0x9643au));
 if(key%6==0&&road!=0)return 0;
 int magnitude=48+int((key>>5)%82);
 return (key&1)?magnitude:-magnitude;
}
inline Sample sample(float x,float z,int64_t rx,int64_t rz){
 Sample out;
 if(Real::here(rx,rz))return out;
 WorldDetail::resolve(x,rx);WorldDetail::resolve(z,rz);
 if(!rx&&!rz)return out;
 auto shift=[&](float along,float across,bool east,float& disp,float& gradient){
  int start=int(std::floor(along/1250.f))*1250;
  int lane=int(std::round(across/1250.f))*1250;
  float d=std::abs(across-float(lane));
  if(d>=590.f)return;
  float t=(along-start-30.f)/1190.f;
  if(t<=0||t>=1)return;
  int a=amplitude(east?start:lane,east?lane:start,east,rx,rz);
  if(!a)return;
  float decay=sat((590.f-d)/440.f);
  float peak=a*decay*decay*(3.f-2.f*decay);
  float u=t*(1-t);
  disp=16.f*peak*u*u;
  gradient=32.f*peak*u*(1-2*t)/1190.f;
 };
 shift(z,x,false,out.x,out.dx);shift(x,z,true,out.z,out.dz);
 return out;
}
inline float stretch(float x,float z,float a,int64_t rx,int64_t rz){
 const auto f=sample(x,z,rx,rz);
 if(!f.dx&&!f.dz)return 1.f;
 float s=std::sin(a),c=std::cos(a);
 return std::hypot(s+f.dx*c,c+f.dz*s);
}
inline void pose(float& x,float& z,float& angle,int64_t rx,int64_t rz){
 auto p=sample(x,z,rx,rz);x+=p.x;z+=p.z;angle=p.heading(angle);
}
inline void roads(Batch& scene,int64_t rx,int64_t rz,int lod){
 if(!rx&&!rz)return;
 const size_t count=scene.size();
 for(size_t i=0;i<count;i++){
  auto b=scene[i];
  if(b.rigidParts&&b.rigidParts<=count-i){
   // Move a whole building around the first part's pivot. Sampling the
   // road separately for its doors, walls and roof tears them apart.
   auto anchor=sample(b.x,b.z,rx,rz);
   float angle=std::atan(anchor.dx-anchor.dz);
   float c=std::cos(angle),s=std::sin(angle);
   for(size_t j=i;j<i+b.rigidParts;j++){
    auto& part=scene[j];
    float dx=part.x-b.x,dz=part.z-b.z;
    part.x=b.x+anchor.x+c*dx+s*dz;
    part.z=b.z+anchor.z+c*dz-s*dx;
    part.rot+=angle;
   }
   i+=b.rigidParts-1;
   continue;
  }
  if(b.kind==12||b.kind==16)continue; // Seamless base terrain.
  auto centre=sample(b.x,b.z,rx,rz);
  if(b.kind!=2&&b.kind!=10){
   scene[i].x+=centre.x;scene[i].z+=centre.z;
   if(b.w<34&&b.d<34)scene[i].rot=centre.heading(b.rot);
   continue;
  }
  if(b.rot!=0.f||(!centre.dx&&!centre.dz&&!centre.x&&!centre.z))continue;
  const bool east=b.kind==10;
  float span=east?b.w:b.d;
  int steps=std::max(1,int(std::ceil(span/(lod==0?15.625f:lod==1?25.f:50.f))));
  float inc=span/steps;
  float startX=b.x-(east?.5f*span:0),startZ=b.z-(east?0:.5f*span);
  auto last=sample(startX,startZ,rx,rz);
  for(int k=0;k<steps;k++){
   float u=startX+(east?inc*(k+1):0),v=startZ+(east?0:inc*(k+1));
   auto next=sample(u,v,rx,rz);
   float rise=east?next.z-last.z:next.x-last.x;
   float hyp=std::hypot(inc,rise);
   Box piece=b;
   piece.x=u-(east?inc*.5f:0)+(last.x+next.x)*.5f;
   piece.z=v-(east?0:inc*.5f)+(last.z+next.z)*.5f;
   piece.rot=std::atan2(east?-rise:rise,inc);
   // The overlap covers both shoulders on the outside of each bend.
   float overlap=lod==0?.55f:lod==1?.86f:1.71f;
   if(east)piece.w=hyp+overlap;else piece.d=hyp+overlap;
   piece.y+=.001f*(k%2);
   if(k)scene.push_back(piece);else scene[i]=piece;
   last=next;
  }
 }
}
}}
