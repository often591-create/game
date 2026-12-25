#pragma once
#include "DriveVertex.h"
#include "Stream.h"
#include "Bends.h"
namespace ND {

static void emit(const Batch& batch,std::vector<V>& out){
 out.clear();out.reserve(batch.size()*36+3);
 for(const Box& b:batch){
  float s=sinf(b.rot),c=cosf(b.rot),k=sinf(b.slope),l=cosf(b.slope);
  auto point=[&](float x,float y,float z){float q=z*l-y*k;return std::array<float,3>{x*c+q*s,y*l+z*k,q*c-x*s};};
  const float sz[]={b.w*.5f,b.h*.5f,b.d*.5f};
  const float street=b.rgb==0x242f47?-1.f:1.f;
  if(b.kind>=13&&b.kind<=15){
   auto triangle=[&](auto a,auto b1,auto b2,uint32_t material){
    auto u=b1,v=b2;
    for(int h=0;h<3;h++){u[h]-=a[h];v[h]-=a[h];}
    float x=u[1]*v[2]-u[2]*v[1],y=u[2]*v[0]-u[0]*v[2],z=u[0]*v[1]-u[1]*v[0];
    float inv=1.f/std::max(1.e-8f,sqrtf(x*x+y*y+z*z));
    for(auto t:{a,b1,b2})out.push_back({t[0]+b.x,t[1]+b.y,t[2]+b.z,b.rgb,x*inv,y*inv,z*inv,material});
   };
   bool mountain=b.kind==13&&b.h>32&&b.w>20;
   if(mountain){
    // Broken ridges, with a shared base and an asymmetric summit.
    auto ring=[&](int i,int level){
     int j=i%10;float a=j*.62831853f+.112f*level;
     float r=(level==0?1.f:level==1?.732f:.352f)*(.84f+.16f*sinf(b.rot*35+j*137.f));
     float h=level==0?-1.f:level==1?-.31f+.18f*cosf(j*13.9f):.48f+.135f*sinf(j*47.f);
     return point((cosf(a)*r+.072f*level)*sz[0],h*sz[1],(sinf(a)*r-.056f*level)*sz[2]);
    };
    for(int i=0;i<10;i++){
     auto a=ring(i,0),d=ring(i+1,0);
     for(int k=1;k<=2;k++){
      auto b1=ring(i,k),c1=ring(i+1,k);
      triangle(a,b1,d,18);triangle(b1,c1,d,18);a=b1;d=c1;
     }
     triangle(a,point(.224f*sz[0],sz[1],-.172f*sz[2]),d,18);
    }
   }else if(b.kind==15){
    auto q=[&](int i,int side){
     float a=i*1.2566371f+.31415927f*side;
     float r=.89f+.09f*cosf(5.f+b.rot+.39f*(i%5)*side);
     return point(r*cosf(a)*sz[0],side*.467f*sz[1],r*sinf(a)*sz[2]);
    };
    for(int i=0;i<5;i++){
     auto a=q(i,-1),b1=q(i,1),d=q(i+1,-1),e=q(i+1,1);
     triangle(a,b1,d,15);triangle(b1,e,d,15);
     triangle(point(0,sz[1],0),e,b1,15);triangle(point(0,-sz[1],0),a,d,15);
    }
   }else{
    const int sides=b.kind==13?7:4;
    auto ring=[&](int i){
     float a=i*6.2831853f/sides;
     return point(cosf(a)*sz[0],-sz[1],sinf(a)*sz[2]);
    };
    for(int i=0;i<sides;i++)triangle(point(0,sz[1],0),ring(i+1),ring(i),b.kind);
   }
   continue;
  }
  for(int a=0;a<3;a++)for(float sign:{-1.f,1.f}){
   if((b.kind==2||b.kind==10||b.kind==11||b.kind==12||b.kind==16)&&(a!=1||sign<0))continue;
   float p[3]={};p[a]=sign;auto n=point(p[0],p[1],p[2]);p[a]*=sz[a];
   for(int j:{0,1,3,0,3,2}){
    int u=(a+1)%3,w=(a+2)%3;
    p[u]=(j&1?1:-1)*sz[u];p[w]=(j&2?1:-1)*sz[w];
    auto v=point(p[0],p[1],p[2]);
    if(b.kind==2)n={p[0],p[2]+b.z,street*sz[0]};
    if(b.kind==10)n={p[2],p[0]+b.x,street*sz[2]};
    // Media walls use the normal channel as panel-local UVs on the two lit faces.
    uint32_t material=b.kind;
    if(material>=28&&material<=30){
     if(a==0)n={sign*p[2]/b.d,p[1]/b.h,sign};
     else material=0;
    }
    out.push_back({v[0]+b.x,v[1]+b.y,v[2]+b.z,b.rgb,n[0],n[1],n[2],material});
   }
  }
 }
}

static void generateMesh(const Stream::TileRef& ref,std::vector<V>& out){
 Batch b; b.reserve(Stream::boxes[ref.lod]);
 generateTile(b,ref.x,ref.z,ref.lod,ref.rx,ref.rz);
 for(auto& v:b)if((v.kind==2||v.kind==10||v.kind==11)&&WorldDetail::district(v.x,v.z,ref.rx,ref.rz)>=0)
  v.rgb=0x242f47;
 Bends::roads(b,ref.rx,ref.rz,ref.lod);
 for(auto& obj:b){obj.x-=ref.x*Stream::width;obj.z-=ref.z*Stream::width;}
 // The shader adds a continuous snow line, so skip the old cone caps.
 b.erase(std::remove_if(b.begin(),b.end(),[](const Box& o){return o.kind==13&&o.rgb==0xe7eef6;}),b.end());
 emit(b,out);
 // An unbounded number of seeds can form unusually dense combinations.
 // If required, preserve every road and object but use <=36 vertices each.
 if(out.size()>size_t(Stream::tileVerts(ref.lod))){
  for(auto& obj:b){
   if(obj.kind==15)obj.kind=14;
   if(obj.kind==13&&obj.h>32&&obj.w>20)obj.kind=14;
  }
  emit(b,out);
 }
}
}
