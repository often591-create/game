#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include <cmath>
#include <vector>

// People on the pavements. Nobody is simulated: where somebody is follows
// from the clock and a number for each stretch of pavement, so the same
// people are met again on the way back, and an empty street costs nothing.
struct Walkers {
 static constexpr int most=64;
 static constexpr float Block=250.f,From=19.f,Reach=212.f,Far=92.f;
 struct Person {float x,z,dir,range,step;uint32_t key;bool walking,phone,umbrella;};
 // How busy the pavements are at this hour, 0 to 1.
 static float crowd(float hour,float rain){
  auto hump=[&](float at,float wide){float d=std::remainder(hour-at,24.f);return std::exp(-d*d/(wide*wide));};
  const float base=.12f+.46f*hump(8.3f,1.6f)+.42f*hump(12.5f,2.2f)+.70f*hump(18.8f,2.6f)+.34f*hump(21.8f,2.4f)+.26f*hump(15.f,4.f);
  return std::min(1.f,base)*(1.f-.42f*rain);
 }
 // g: the drive, in straight road coordinates. sa, ca: where the camera looks.
 static int gather(const ND::Game& g,const ND::Game& view,double clock,float rain,float light,float sa,float ca,Person* out,int room){
  if(g.real()||ND::WorldDetail::district(g.x,g.z,g.regionX,g.regionZ)<0||room<=0)return 0;
  const float busy=crowd(g.hour,rain);int n=0;
  constexpr int slots=30;
  const int ci=int(std::round(g.x/Block)),cj=int(std::round(g.z/Block));
  for(int axis=0;axis<2;axis++)for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int side:{-1,1}){
   // A stretch of pavement: along z for axis 0, along x for axis 1.
   const int line=(axis?cj:ci)+i,tile=int(std::floor((axis?g.x:g.z)/Block))+j;
   const float across=line*Block-(axis?g.z:g.x);
   if(std::abs(across)>Far+14)continue;
   const float mx=axis?tile*Block+125.f:line*Block,mz=axis?line*Block:tile*Block+125.f;
   if(ND::WorldDetail::district(mx,mz,g.regionX,g.regionZ)<0||!ND::drivable(mx,mz,g.regionX,g.regionZ))continue;
   for(int k=0;k<slots;k++){
    const uint32_t key=ND::WorldDetail::hash(line*2+axis,tile*2+(side>0),uint32_t(k)+811u+uint32_t(g.regionX*31+g.regionZ*17));
    if(float(key%1000)*.001f>busy)continue;
    const float pace=1.05f+.55f*float(key>>10&63)/63.f,phase=float(key>>16&1023)/1024.f;
    const bool still=(key>>26)%6==0;
    // There and back again, turning at the corners.
    double t=still?phase:std::fmod(phase+clock*pace/(2*Reach),1.0);
    const bool back=t>.5;const float u=From+Reach*float(back?2-2*t:2*t);
    const bool inner=(key>>27)%3==0;   // Along the shop windows.
    float lane=(inner?16.2f:11.95f)+.95f*float(key>>4&15)/15.f;
    // A car on the pavement: step aside towards the shops, sooner than it comes.
    const float wide=std::abs((axis?g.z:g.x)-line*Block),ahead=std::abs((axis?g.x:g.z)-(tile*Block+u));
    if(wide<21.f&&ahead<26.f&&((axis?g.z:g.x)-line*Block)*side>0){
     const float d=g.angle-(axis?ND::Quarter:0.f),half=.97f*std::abs(std::cos(d))+2.08f*std::abs(std::sin(d)),edge=wide+half;
     const float near=ND::sat((26.f-ahead)/18.f),soon=near*near*(3-2*near),safe=std::min(edge+.75f,17.3f);
     // Whoever is on the shop side of the car stays there; others go to the kerb.
     if(wide>lane&&edge>13.f)lane-=std::max(0.f,lane-std::max(10.5f,wide-half-.75f))*soon;
     else if(edge>10.f&&lane<safe)lane+=(safe-lane)*soon*ND::sat((edge-10.f)/.6f);
    }
    float x=axis?tile*Block+u:line*Block+side*lane,z=axis?line*Block+side*lane:tile*Block+u;
    float dir=(axis?ND::Quarter:0.f)+(back?ND::RoadPi:0.f);
    if(still)dir=axis?(side>0?ND::RoadPi:0.f):(side>0?-ND::Quarter:ND::Quarter);   // Looks at the street.
    if(std::abs(x-g.x)>Far||std::abs(z-g.z)>Far)continue;
    ND::Bends::pose(x,z,dir,g.regionX,g.regionZ);
    const float X=x-view.x,Z=z-view.z,range=std::hypot(X,Z),depth=X*sa+Z*ca,lateral=X*ca-Z*sa;
    if(range>Far||depth<-9.f||std::abs(lateral)>(depth+14.f)*1.5f)continue;
    Person p{x,z,dir,range,still?0.f:float(std::fmod(clock*pace*1.32+phase*9,1.0)),key,!still,(key>>20)%(light<.35f?3:6)==0,rain>.12f&&(key>>23)%8!=0};
    // Keep the nearest when there are too many.
    if(n<room)out[n++]=p;
    else{int far=0;for(int q=1;q<n;q++)if(out[q].range>out[far].range)far=q;if(p.range<out[far].range)out[far]=p;}
   }
  }
  return n;
 }
 static constexpr size_t cost(float range){return range<34.f?620:range<62.f?330:180;}
 static void draw(const Person& p,std::vector<ND::V>& out){
  static constexpr uint32_t coat[]={0x2b3a52,0x7a2e35,0x3f5b46,0xc9b38c,0x1f2328,0xb8562f,0x5a4a78,0xd8d5cc,0x31697a,0xc98f2b};
  static constexpr uint32_t legs[]={0x232a38,0x3b4a63,0x2a2522,0x54534f,0x1b1d22};
  static constexpr uint32_t hair[]={0x1a1412,0x3a241a,0x0f0f12,0x6b4a2c,0x8a8580};
  static constexpr uint32_t skin[]={0xe0b392,0xc8936c,0x9a6a48,0xf0c8a8};
  static constexpr uint32_t dome[]={0xd7373f,0x2f6fd0,0xf2c230,0x20252e,0x3aa77a,0xe67fae,0xe8ecef,0x7a4fc4};
  const uint32_t k=p.key;const float tall=.93f+.15f*float(k>>7&15)/15.f;
  const float s=std::sin(p.dir),c=std::cos(p.dir),ground=.125f;
  const int lod=p.range<34.f?0:p.range<62.f?1:2;
  // One box in the walker's own frame, tilted around the side axis.
  auto part=[&](float x,float y,float z,float w,float h,float d,uint32_t col,uint32_t mat=0,float tilt=0){
   const float ct=std::cos(tilt),st=std::sin(tilt);
   auto put=[&](float a,float b,float e,float nx,float ny,float nz){
    const float Y=b*ct-e*st,E=b*st+e*ct,lx=x+a,ly=(y+Y)*tall,lz=z+E;
    const float ny2=ny*ct-nz*st,nz2=ny*st+nz*ct;
    out.push_back({p.x+lx*c+lz*s,ground+ly,p.z+lz*c-lx*s,col,nx*c+nz2*s,ny2,nz2*c-nx*s,mat});
   };
   const float a=w*.5f,b=h*.5f,e=d*.5f;
   auto quad=[&](float nx,float ny,float nz,float ux,float uy,float uz,float vx,float vy,float vz){
    static constexpr float q[6][2]={{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}};
    for(auto& i:q)put((nx+ux*i[0]+vx*i[1])*a,(ny+uy*i[0]+vy*i[1])*b,(nz+uz*i[0]+vz*i[1])*e,nx,ny,nz);
   };
   quad(1,0,0, 0,0,1, 0,1,0);quad(-1,0,0, 0,0,-1, 0,1,0);quad(0,0,1, -1,0,0, 0,1,0);quad(0,0,-1, 1,0,0, 0,1,0);quad(0,1,0, 1,0,0, 0,0,-1);
  };
  const uint32_t top=coat[k%10],low=legs[(k>>3)%5],head=hair[(k>>5)%5],face=skin[(k>>9)%4];
  const float swing=p.walking?.46f*std::sin(p.step*6.2831853f):0.f,bob=p.walking?.018f*std::abs(std::cos(p.step*6.2831853f)):0.f;
  const bool skirt=(k>>12)%5==0;
  if(lod==2){
   part(0,.42f,0,.26f,.84f,.20f,low);part(0,1.12f,0,.40f,.58f,.23f,top);part(0,1.56f,0,.19f,.25f,.21f,head);
  }else{
   for(int side:{-1,1}){
    const float a=swing*side;
    part(side*.095f,.86f-.41f*std::cos(a)+bob,.41f*std::sin(a),.135f,.84f,.16f,skirt?face:low,0,-a);
    if(!lod)part(side*.095f,.05f+(p.walking?.05f*std::max(0.f,-a):0.f),.80f*std::sin(a)+.05f,.12f,.09f,.27f,0x15161a);
   }
   if(skirt)part(0,.74f+bob,0,.38f,.34f,.28f,low);
   part(0,1.13f+bob,0,.36f,.58f,.22f,top);
   if(!lod)part(0,1.45f+bob,0,.12f,.10f,.12f,face);
   part(0,1.555f+bob,p.phone?.035f:0.f,.175f,.23f,.195f,face);
   part(0,1.625f+bob,p.phone?.01f:-.025f,.20f,.14f,.21f,head);
   if((k>>14)%4==0)part(0,1.13f+bob,-.17f,.30f,.42f,.15f,coat[(k>>17)%10]);  // A rucksack.
   for(int side:{-1,1}){
    const bool holds=side>0&&(p.umbrella||p.phone);
    if(holds)part(side*.235f,1.20f+bob,.13f,.09f,.10f,.34f,top);
    else{const float a=-swing*side*.8f;part(side*.245f,1.36f-.27f*std::cos(a)+bob,.27f*std::sin(a),.09f,.56f,.11f,top,0,-a);}
   }
   if(p.phone&&!p.umbrella)part(.20f,1.27f+bob,.32f,.075f,.14f,.012f,0xbfe6ff,3,-.35f);
  }
  if(p.umbrella){
   const float x0=.17f,z0=.12f,y0=1.98f+bob,r=.60f;const uint32_t shade=dome[(k>>13)%8];
   if(lod<2)part(x0,1.62f+bob,z0,.022f,.82f,.022f,0x30343a);
   const int ribs=lod?6:8;
   auto rim=[&](int i,float h,float R,float& X,float& Y,float& Z){const float a=i*6.2831853f/ribs;const float lx=x0+R*std::cos(a),lz=z0+R*std::sin(a);X=p.x+lx*c+lz*s;Y=ground+h*tall;Z=p.z+lz*c-lx*s;};
   for(int i=0;i<ribs;i++){
    float A[3],B[3],C[3];rim(0,y0+.24f,0,A[0],A[1],A[2]);rim(i,y0,r,B[0],B[1],B[2]);rim(i+1,y0,r,C[0],C[1],C[2]);
    const float a=(i+.5f)*6.2831853f/ribs,lx=std::cos(a)*.37f,lz=std::sin(a)*.37f,nx=lx*c+lz*s,nz=lz*c-lx*s;
    const uint32_t tone=(i&1)&&(k>>19)%3==0?0xf1f3f4:shade;
    for(auto* q:{A,C,B})out.push_back({q[0],q[1],q[2],tone,nx,.93f,nz,14});
    for(auto* q:{A,B,C})out.push_back({q[0],q[1]-.004f,q[2],tone,-nx,-.93f,-nz,14});
   }
  }
 }
};
