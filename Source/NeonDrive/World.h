#pragma once
#include "WorldTypes.h"

// Positions are local metres rebased every 100 km. Road geometry continues
// across province edges, while scenery depends on the full province address.
// Sampling never reads a loaded tile, so physics can run ahead of I/O.
namespace ND {
constexpr float Tile=250.f;
namespace WorldDetail {
constexpr float halfPi=1.5707963268f;
constexpr float size=50000.f;
constexpr float pitch=1250.f;
constexpr float ring=43750.f;
inline float local(float p){
 if(p>=-size&&p<size)return p;
 p=std::fmod(p,2*size);
 return p>=size?p-2*size:p< -size?p+2*size:p;
}
struct District {float x,z,r;uint32_t sign,base;};
constexpr District cities[]={
 {0,0,5000,0xff3477,0x263155},
 {28750,0,2500,0x44f6ff,0x204359},
 {-22500,20000,2500,0xff9f40,0x48393d},
 {0,32500,2500,0xb2dfff,0x384862}
};
enum Region {Downtown,Harbour,AlpineCity,NorthernCity,Sea,Coast,Alpine,Desert,Fields};
inline uint32_t hash(int i,int j,uint32_t k=0){
 uint32_t a=uint32_t(i)*0x9e3779b1u ^ uint32_t(j)*0x85ebca6bu ^ (k+1u)*0xc2b2ae35u;
 a^=a>>16;a*=0x7feb352du;a^=a>>15;a*=0x846ca68bu;return a^(a>>16);
}
// Mix both halves of both signed coordinates before reducing the seed for
// the 32-bit scene generator. Unsigned arithmetic also handles INT64_MIN.
inline uint64_t scramble(uint64_t x){
 x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
 x=(x^(x>>27))*0x94d049bb133111ebULL;
 return x^(x>>31);
}
inline uint64_t province(int64_t x,int64_t z){
 if(!x&&!z)return 0;
 return scramble(scramble(uint64_t(x)+0x9e3779b97f4a7c15ULL)^
                 scramble(uint64_t(z)+0x72e06f35b9d14f21ULL))|1;
}
// Topology, in integer multiples of the 1.25 km connecting roads. The
// placement ranges leave the coast, city buffers and named stops clear.
struct Plan {
 District cities[8]{};
 int cityCount=4,passX=-30000,passZ=0;
 uint32_t passRows[7]{};
 explicit Plan(int64_t rx=0,int64_t rz=0){
  for(int i=0;i<4;i++)cities[i]=WorldDetail::cities[i];
  uint64_t key=province(rx,rz);
  if(!key){
   for(auto& row:passRows)row=(1u<<20)-1u;
   passRows[5]&=~(1u<<14); // the home alpine city
   return;
  }
  cityCount=8;
  auto draw=[&](int lo,int hi){
   key+=0x9e3779b97f4a7c15ULL;
   return lo+int(scramble(key)%uint64_t(hi-lo+1));
  };
  auto place=[&](int i,int x,int z,int r){
   const auto& model=WorldDetail::cities[i%4];
   cities[i]={x*pitch,z*pitch,r*pitch,model.sign,model.base};
  };
  // Draws are sequenced explicitly: compilers may evaluate arguments in
  // different orders. Android, desktop and map planning need identical IDs.
  auto randomTown=[&](int i,int x0,int x1,int z0,int z1,int r){
   int x=draw(x0,x1);
   int z=draw(z0,z1);
   place(i,x,z,r);
  };
  int downtown=draw(3,5);
  randomTown(0,1-downtown,downtown-1,-10,10,downtown);
  int harbour=draw(1,3);
  randomTown(1,25-harbour,25-harbour,-32,32,harbour);
  randomTown(2,-32,-18,-24,24,draw(1,3));
  randomTown(3,-7,7,19,32,draw(2,3));
  randomTown(4,-10,13,-33,-24,1);
  randomTown(5,12,16,-14,17,1);
  randomTown(6,-31,-15,30,36,1);
  randomTown(7,-34,-19,-35,-30,1);
  // Select a different subset and density of the mountain connectors.
  // Reject the entire 1.25 km cell if it intersects an urban interior.
  int density=draw(29,78),selected=0;
  for(int x=-45000;x<=-20000;x+=5000)for(int z=-45000;z<=45000;z+=5000){
   bool overlap=false;
   for(auto& city:cities){
    if(x+pitch>city.x-city.r&&x<city.x+city.r&&z+pitch>city.z-city.r&&z<city.z+city.r){
     overlap=true;break;
    }
   }
   if(overlap||draw(0,99)>=density)continue;
   passRows[(x+50000)/5000]|=1u<<((z+50000)/5000);
   ++selected;
   if(draw(1,selected)==1){passX=x;passZ=z;}
  }
  if(!selected){
   passX=-45000;passZ=0;
   passRows[1]=1u<<10;
  }
 }
 bool hasPass(int x,int z)const{
  if(x< -50000||x> -20000||z< -50000||z>45000||x%5000||z%5000)return false;
  return (passRows[(x+50000)/5000]&(1u<<((z+50000)/5000)))!=0;
 }
 int cityAt(float x,float z)const{
  for(int i=0;i<cityCount;i++)
   if(std::abs(x-cities[i].x)<=cities[i].r&&std::abs(z-cities[i].z)<=cities[i].r)return i;
  return -1;
 }
};
// A traveller approaching a corner needs four provinces at once. Parity
// gives each a separate per-thread cache slot, with no locks or heap work.
inline const Plan& planFor(int64_t rx,int64_t rz){
 struct Slot {int64_t x=0,z=0;Plan value;};
 static thread_local Slot cache[4];
 auto& s=cache[(uint64_t(rx)&1u)+2*(uint64_t(rz)&1u)];
 if(s.x!=rx||s.z!=rz){s.value=Plan(rx,rz);s.x=rx;s.z=rz;}
 return s.value;
}
// Resolve the neighbouring province before sampling. The first crossing
// needs no floating-point division, including the positive half-open edge.
inline void resolve(float& p,int64_t& index){
 if(p>=-size&&p<size)return;
 if(p>=size&&p<3*size){p-=2*size;index=int64_t(uint64_t(index)+1);return;}
 if(p< -size&&p>=-3*size){p+=2*size;index=int64_t(uint64_t(index)-1);return;}
 float q=local(p);
 if(std::abs(p)<1.e22f)index=int64_t(uint64_t(index)+uint64_t(int64_t(std::round((double(p)-q)/(2*size)))));
 p=q;
}
inline int district(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);return planFor(rx,rz).cityAt(x,z);
}
inline Region region(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 int i=planFor(rx,rz).cityAt(x,z);
 if(i>=0)return Region(i%4);
 return x>=31250?Sea:x>=25000?Coast:x< -15000?Alpine:z< -15000?Desert:Fields;
}
inline bool switchback(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 return x<=-20000&&std::floor(x)==x&&std::floor(z)==z&&planFor(rx,rz).hasPass(int(x),int(z));
}
inline float passOrigin(float p){return std::floor(p/5000.f)*5000.f;}
inline bool junction(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 if(planFor(rx,rz).cityAt(x,z)>=0)return true;
 if(std::fmod(x,pitch)!=0)return false;
 if(std::fmod(z,pitch)==0)return true;
 const float o=passOrigin(z);
 return passOrigin(x)==x&&switchback(x,o,rx,rz)&&(z-o==250||z-o==1000);
}
// Return distance to the closest centreline and its horizontal heading.
// Grid lines cross at fixed spacing. Rural roads continue through the city
// boundaries. Local streets stop at the enclosing highway.
inline void nearest(float x,float z,float& lateral,float& a,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 const Plan& plan=planFor(rx,rz);
 float spacing=plan.cityAt(x,z)>=0?Tile:pitch;
 lateral=x-std::round(x/spacing)*spacing;a=0;
 auto take=[&](float d,float dir){if(std::abs(d)<std::abs(lateral)){lateral=d;a=dir;}};
 take(std::round(z/spacing)*spacing-z,halfPi);
 if(!(x< -18750&&std::isfinite(z)))return;
 const float bx=passOrigin(x),bz=passOrigin(z);
 if(!plan.hasPass(int(bx),int(bz)))return;
 const float u=x-bx,v=z-bz;
 if(u>=1250||v>=1250)return;
 if(u<=1000){take(250-v,halfPi);take(v-1000,-halfPi);}
 if(u>=250&&u<=1000){take(v-500,-halfPi);take(750-v,halfPi);}
 // Semicircular turns have tangent sign +,-,+ along the traversal.
 for(int k=0;k<3;k++){
  float side=k==1?-1.f:1.f;
  float dx=u-(k==1?250:1000),dz=v-(375+250*k);
  if(dx*side<0)continue;
  float dist=side*(std::sqrt(dx*dx+dz*dz)-125.f);
  if(std::abs(dist)<std::abs(lateral))take(dist,std::atan2(-dz*side,dx*side));
 }
}
}
inline void roadAt(float x,float z,float& offset,float& angle,float& halfWidth,int64_t rx=0,int64_t rz=0){
 halfWidth=10.f;
 WorldDetail::nearest(x,z,offset,angle,rx,rz);
}
inline bool drivable(float x,float z,int64_t rx=0,int64_t rz=0){
 float d,a;WorldDetail::nearest(x,z,d,a,rx,rz);return std::abs(d)<=9.f;
}
namespace WorldDetail {
#include "Pavement.h"
// Coordinated scenery colours per 2.5 km sector. Each palette keeps the
// major landmark colour visible against its surrounding vegetation.
struct Palette {
 uint32_t meadow,leaf,leaf2,desert,mountain,rock,sea,glass,beacon;
};
constexpr Palette palettes[]={
 {0x576e41,0x254b44,0x356252,0xb58258,0x375e48,0x7d808c,0x175c82,0x263155,0xff3477},
 {0x8a7543,0xb64326,0xed9c35,0xe7aa68,0x756653,0x846657,0x155976,0x4e3043,0xffad35},
 {0x396256,0x247056,0x569b6c,0xb4966c,0x325647,0x628483,0x127b81,0x1e4654,0x34ffd0},
 {0x68734b,0xb26083,0xe694ae,0xc98170,0x4c5b57,0x866278,0x284a7e,0x403453,0xff69aa},
 {0x90a9aa,0x587783,0xc3d4df,0xc7b595,0x80919f,0x607485,0x225676,0x293e60,0x7aeaff},
 {0x797741,0x839038,0xd5b14a,0xaa684e,0x485649,0x5c595b,0x23496b,0x3e354b,0xe4ff57},
 {0x5b637e,0x586cac,0xa980c3,0x916359,0x404c60,0x6b6683,0x254783,0x332851,0xbd81ff}
};
#include "Plaza.h"
#include "Harbour.h"
#include "Highland.h"
#include "Northern.h"
#include "Neighbourhood.h"
#include "Countryside.h"
struct Generator {
 Batch& b;
 float X,Z;
 int lod,budget;
 Region type;
 uint32_t seed,provinceSeed,sector;
 int64_t rx,rz;
 int district(float x,float z)const{return WorldDetail::district(x,z,rx,rz);}
 bool junction(float x,float z)const{return WorldDetail::junction(x,z,rx,rz);}
 void nearest(float x,float z,float& d,float& a)const{WorldDetail::nearest(x,z,d,a,rx,rz);}
 const Palette& palette()const{return palettes[sector?1+(sector>>5)%6:0];}
 void put(float x,float y,float z,float w,float h,float d,uint32_t col,uint32_t m=0,float a=0,float tilt=0){
  if((int)b.size()<budget)box(b,x,y,z,w,h,d,col,m,a,tilt);
 }
 // u increases along a street and r to its right. Both horizontal and
 // vertical segments use identical cross-sections at chunk boundaries.
 void deck(float x,float z,bool east){
  const float trim0=junction(x,z)?10.f:0.f,trim1=junction(x+(east?Tile:0),z+(east?0:Tile))?10.f:0.f;
  const float L=Tile-trim0-trim1,mid=trim0+.5f*L;
  put(x+(east?mid:0),-.1f,z+(east?0:mid),east?L:20,.20f,east?20:L,0x212b41,east?10:2);
 }
 void furnish(float x,float z,bool east){
  float heading=east?halfPi:0;
  bool urban=district(x+(east?125:0),z+(east?0:125))>=0;
  bool bridge=x+(east?125:0)>31250;
  bool highway=std::abs(east?z:x)==ring;
  auto add=[&](float u,float r,float height,float w,float h,float d,uint32_t c,uint32_t kind=0,float slope=0.f){
   put(x+(east?u:r),height,z+(east?-r:u),w,h,d,c,kind,heading,slope);
  };
  uint32_t ink=0x34383d,white=0xffedc6;
  for(int s:{-1,1}){
   uint32_t tint=s>0?(sector?palette().beacon:rose):ice;
   if(bridge||highway||urban){
    float mid=125.f,len=228.f;
    if(!junction(x,z)){mid-=5.5f;len+=11.f;}
    if(!junction(x+(east?Tile:0),z+(east?0:Tile))){mid+=5.5f;len+=11.f;}
    // In town the kerb reaches the paving behind it, without a gap.
    // A kerb that cars can climb is as low as a real one, with the light in it.
    // Where fields begin behind it, too. Only water keeps the high one.
    const float beyondX=x+(east?125.f:s*125.f),beyondZ=z+(east?-s*125.f:125.f);
    const bool low=urban&&(walkable(beyondX,beyondZ,rx,rz)||WorldDetail::region(beyondX,beyondZ,rx,rz)>=Coast);
    add(mid,(urban?10.785f:10.6f)*s,low?KerbTop-.355f:.195f,urban?1.47f:1.1f,.71f,len,urban?0x7d7f7d:0x676b6e);
    if(lod<2)add(mid,10.03f*s,low?.112f:.474f,.057f,low?.086f:.071f,len,tint,3);
   }
   if(lod==2)continue;
   int count=lod==1?2:urban?8:highway||bridge?5:3;
   // Loose gravel, then trodden earth, between the asphalt and the grass.
   if(!lod&&!urban&&!bridge&&!highway&&(type==Fields||type==Coast||type==Alpine)){
    float mid=125.f,len=228.f;
    add(mid,10.72f*s,-.02f,1.25f,.066f,len,0x7f786b,14);
    add(mid,11.66f*s,-.03f,.75f,.076f,len,0x737552,14);
   }
   for(int j=0;j<count;j++){
    float u=(j+.5f)*Tile/count;
    if(urban||bridge||highway){
     add(u,10.84f*s,4,.22f,8,.24f,ink);
     if(lod==0)add(u,9.53f*s,8,2.85f,.19f,.34f,0x4b5056);
     add(u,9.36f*s,7.89f,2.48f,.09f,.29f,white,26);
    }else{
     add(u,10.87f*s,.53f,.21f,1.15f,.21f,0xc3bad2);
     add(u,10.87f*s,1.19f,.22f,.17f,.22f,0xffb147,3);
     // Uncut verge between the gravel shoulder and the field.
     if(lod==0&&(type==Fields||type==Coast||type==Alpine))for(int k=0;k<7;k++){
      const float at=u+(k-3)*11.7f,out=12.1f+1.9f*float(hash(j*7+k,s+2,seed)%100)*.01f;
      add(at,out*s,.10f,2.6f,.30f,8.6f,k%3?0x71853c:0x8d9148,9);
     }
    }
   }
  }
  if(lod==2){
   if(bridge){
    for(int side:{-1,1}){
     add(125,12.f*side,20,2.1f,51,2.4f,0x8398ad);
     for(int dir:{-1,1})
      add(125+54.f*dir,11.5f*side,22.7f,.29f,.36f,std::hypot(44.f,108.f),ice,3,-dir*std::atan2(44.f,108.f));
    }
    add(125,0,16,25,1.3f,2.35f,0x8b96a5);
   }
   return;
  }
  if(bridge){
   // Cable-stayed spans. Keep both towers and stays outside the road.
   for(int side:{-1,1}){
    add(125,12.f*side,20,2.1f,51,2.4f,0x8398ad);
    add(125,12.f*side,45.8f,2.25f,.45f,2.5f,rose,3);
    add(125,12.f*side, -.4f,4.8f,4.f,9.f,ink);
    for(int k=0;k<(lod==0?6:2);k++){
     float reach=108.f-16*k,height=44.f-3*k;
     for(int dir:{-1,1})
      add(125+.5f*dir*reach,11.5f*side,height*.5f+.7f,.11f,.13f,std::hypot(height,reach),k?0xc9ccd7:ice,k?0:3,-dir*std::atan2(height,reach));
    }
   }
   add(125,0,16,25,1.3f,2.35f,0x8b96a5);
   add(125,0,15.24f,24,.16f,2.4f,ice,3);
  }
  if(lod||!(urban||highway))return;
  if(!bridge&&(highway||((seed>>(east?3:0))&3)!=0)){
   for(int side:{-1,1})add(168,10.78f*side,4.6f,.51f,9.2f,.51f,ink);
   add(168,0,9.22f,22,.55f,.56f,ink);
   for(int j:{-1,1}){
    add(168,j*4.88f,8.03f,8.62f,2.39f,.33f,highway?0x155c58:0x1d415e);
    add(168,j*4.88f,6.81f,8.62f,.084f,.38f,ice,3);
    for(int offset:{-1,1}){
     add(168+offset*.18f,j*4.88f,8.44f,5.52f,.18f,.037f,white,3);
     add(168+offset*.18f,j*4.88f,7.81f,3.24f,.14f,.037f,white,3);
    }
   }
  }
  if(junction(x,z)){
   // Low crossing bars and signals visible on approach.
   for(int j=0;j<12;j++)add(14,-8.25f+j*1.5f,.012f,.65f,.024f,2.6f,0xced6d5);
   if(urban)for(int s:{-1,1}){
    // Intersection lights share a clock with queue simulation. Thin lenses
    // face the two approaches, and the support stays clear of traffic.
    add(12.8f,s*11.8f,3.6f,.23f,7.2f,.23f,ink);
    add(12.8f,s*8.52f,7.1f,6.74f,.19f,.2f,ink);
    add(12.8f,s*5.3f,6.02f,.99f,2.38f,.44f,0x101322);
    const uint32_t lens[]={0xff1722,0xffb223,0x29ffa4};
    for(unsigned k=0;k<3;k++)
     add(12.8f,s*5.3f,6.74f-k*.72f,.588f,.563f,.496f,lens[k],20u+(east?3u:0u)+k);
   }
  }
 }
 // Four tangents and three equal-radius bends. Assign each tangent to
 // its south grid line; each semicircle fits in a single corner tile.
 void mountainRoute(bool extras){
  float x=passOrigin(X),z=passOrigin(Z);
  if(!switchback(x,z,rx,rz))return;
  int i=int((X-x)/Tile),j=int((Z-z)/Tile);
  if(i>4||j>4)return;
  if(j>0&&i<4&&(i>0||j==1||j==4)){
   float a=i==0?10.f:0.f;
   if(!extras)put(X+(Tile+a)*.5f,-.1f,Z,Tile-a,.20f,20,0x212b41,10);
   else if(lod!=2)for(int s:{-1,1}){
    put(X+(Tile+a)*.5f,.58f,Z+s*10.47f,Tile-a,.43f,.27f,0x60647a);
    put(X+(Tile+a)*.5f,.81f,Z+s*10.47f,Tile-a,.08f,.29f,s>0?ice:sun,3);
   }
  }
  for(int k=0;k<3;k++){
   const int side=k==1?-1:1,row=1+k;
   if(i!=(k==1?0:4)||j!=row)continue;
   float cx=x+(k==1?250:1000),cz=z+row*250+125;
   constexpr int steps=16;
   float half=halfPi/steps;
   for(int index=0;index<steps;index++){
    float t=(index+.5f)*2*half,dx=side*std::sin(t),dz=-std::cos(t),a=side*(halfPi-t);
    if(!extras){
     // Chord error below 0.61 m leaves a continuous 18 m driving strip.
     float radius=125*std::cos(half);
     put(cx+dx*radius,-.1f+.001f*(index%2),cz+dz*radius,20,.2f,2*135*std::tan(half),0x212b41,2,a);
    }else if(lod<2){
     float radius=135.65f*std::cos(half);
     put(cx+dx*radius,.68f,cz+dz*radius,.31f,.63f,26.92f,0x676374,0,a);
     put(cx+dx*radius,1.03f,cz+dz*radius,.33f,.094f,26.92f,sun,3,a);
     if(!lod){
      put(cx+dx*radius,1.6f,cz+dz*radius,.31f,1.64f,.34f,0x34323a,0,a);
      put(cx+dx*radius,2.29f,cz+dz*radius,.46f,.43f,.48f,0xff4d2c,3,a);
     }
    }
   }
  }
 }
 // Buildings are generated in two passes. Every distance sees the same
 // silhouette before the budget is used for near-building trim and lights.
 void urbanScene(){
  int cityIndex=district(X+125,Z+125);
  District city=planFor(rx,rz).cities[cityIndex];
  switch(type){
   case Downtown:     if(plaza(*this,city.x,city.z))return;break;
   case Harbour:      if(harbour(*this,city.x,city.z))return;break;
   case AlpineCity:   if(highland(*this,city.x,city.z))return;break;
   case NorthernCity: if(northern(*this,city.x,city.z))return;break;
   default:break;
  }
  uint32_t skyline=hash(cityIndex,51,provinceSeed);
  if(provinceSeed){
   const auto& tint=palettes[1+(skyline>>12)%6];
   city.sign=tint.beacon;city.base=tint.glass;
  }
  const float radius=std::hypot(X+125-city.x,Z+125-city.z)/city.r;
  const float centre=1.f-sat(radius*.93f);
  // Keep the original spires at their district addresses. Elsewhere the
  // neighbourhood controls the parcel plan as well as the street frontage.
  const auto districtStyle=architecture(X,Z,provinceSeed);
  if(districtStyle!=Towers&&!(sector&&X==city.x&&std::fmod(Z-city.z,pitch)==0)){
   neighbourhood(*this,districtStyle,city,centre);
   return;
  }
  constexpr uint32_t glass[]={0x233956,0x17334c,0x3c3659,0x273a4e,0x292641,0x254559,0x462e49};
  constexpr uint32_t accent[]={0x54efe8,0xe37eff,0xffcd67,0x68baff,0xec487c};
  const bool focal=X==city.x&&Z==city.z;
  struct Lot {float x,z,w,d,h;uint32_t face,light,style;};
  Lot lots[16];
  Rng r{seed};
  for(int j=0;j<16;j++){
   int col=j%4,row=j/4;
   float x=X+42+55*col+r.next()*3-1.5f,z=Z+42+55*row+r.next()*3-1.5f;
   float w=29+r.next()*16,d=28+r.next()*17;
   float s=r.next(),height=11.f+(28.f+centre*centre*(type==Downtown?206.f:134.f))*s*s;
   if(sector){
    // Dense financial districts alternate with low, wide terrace blocks.
    float tower=.73f+float((skyline>>17)%53)*.01f;
    if((sector&4)&&!focal){tower*=.68f;w+=2;d+=1;}
    height*=tower;
   }
   if(type==AlpineCity)height*=.75f;
   uint32_t style=uint32_t(r.next()*6);
   if(focal&&j==0){height=type==Downtown?272.f:196.f;w=d=38;style=6+uint32_t(type);}
   bool localBeacon=sector&&X==city.x&&std::fmod(Z-city.z,pitch)==0&&j==0;
   if(localBeacon){
    height=focal?187.f+skyline%118:101.f+(seed>>3)%88;
    w=d=36;style=6+(seed>>11)%7;
   }
   uint32_t face=r.next()<.5f?city.base:glass[int(r.next()*7)];
   uint32_t light=r.next()<.44f?city.sign:accent[int(r.next()*5)];
   lots[j]={x,z,w,d,height,face,light,style};
   bool garden=height<15&&style==5;
   if(garden)put(x,1.7f,z,27,4,27,0x3c6b3a,9);
   else{
    float body=height;
    if(lod==2){
     if(style==0||style==3)body*=1.16f;
     if(style==1)body+=w*.27f;
     if(style==4)body+=6;
     if(style>=6){
      put(x,height+25,z,25,51,25,face,1);
      put(x,height+51,z,21,2,21,city.sign,3);
      put(x,height+74,z,style==9?23:3,46,style==9?23:3,0xb9e8ff,14);
     }
    }
    put(x,body*.5f-.1f,z,w,body+.2f,d,face,1);
   }
  }
  if(lod==2)return;
  put(X+125,.013f,Z+125,227,.22f,227,type==Harbour?0x7d8482:0x84827d);
  for(auto& p:lots){
   float x=p.x,z=p.z,w=p.w,d=p.d,h=p.h;
   uint32_t l=p.light,style=p.style;
   if(h<15&&style==5){
    for(int a:{-1,1})for(int bside:{-1,1}){
     put(x+12*a,2.3f,z+12*bside,.8f,5,.8f,0x533937);
     put(x+12*a,7,z+12*bside,8,9,8,0x47803f,9);
    }
    continue;
   }
   if(style>=6){
    // District beacons: stepped skyline, twin masts, pagoda and ice spire.
    for(int k=0;k<3;k++){
     float width=30-7.f*k,top=h+17*k;
     put(x,top+8.5f,z,width,17,width,p.face,1);
     put(x,top+16.5f,z,width+2.f,1.f,width+2.f,city.sign,3);
    }
    if(style==8)for(int k=0;k<6;k++)put(x,h*.15f*(k+1),z,49,7,49,0xa1432d,14);
    if(style==10){
     for(int k:{-1,1})put(x+6*k,h+71,z,4,41,10,p.face,1);
     put(x,h+92,z,23,4,14,city.sign,3);
    }else if(style==11){
     for(int k=0;k<6;k++)put(x,h+54+k*6,z,16-k,6,16-k,k%2?p.face:city.sign,k%2?1:3,k*.32f);
    }else if(style==12){
     put(x,h+72,z,22,43,22,city.sign,15);
     put(x,h+54,z,16,8,16,p.face,1);
    }else if(style==9)put(x,h+78,z,23,54,23,0xb9e8ff,14);
    else for(int a:{-1,1}){
     put(x+5*a,h+73,z,1.2f,45,1.2f,0x7898ac);
     put(x+5*a,h+95,z,1.4f,3,1.4f,rose,3);
    }
   }else if(style==0||style==3){
    put(x,h+.08f*h,z,w*.73f,h*.16f,d*.73f,p.face,1);
    if(style==3)put(x,h*1.16f,z,w*.75f,.48f,d*.75f,l,3);
   }else if(style==1){
    put(x,h+w*.27f,z,w,w*.54f,d,0x59749a,14);
   }else if(style==4){
    put(x,h+3,z,w*.96f,6,d*.96f,0x262b46);
    put(x,h+5.65f,z,w,.7f,d,l,3);
   }
   if(style%2==0||h>90)
    put(x,h-.62f,z,w+.36f,.65f,d+.36f,l,3);
   if(lod==0){
    // Shopfronts sit behind the sidewalk. High-rises have independent
    // facade ribs and mechanical penthouses to break up the street canyon.
    put(x,3.1f,z,w+3,6.2f,d+3,0x17263b,1);
    put(x,6.18f,z,w+3.25f,.26f,d+3.25f,l,3);
    put(x,3.6f,z,w+4.5f,.38f,d+4.5f,0x536784);
    if(style!=1&&style<6){
     float roof=h*((style==0||style==3)?1.16f:1.f)+(style==4?6.f:0.f);
     put(x,roof+1.48f,z,w*.33f,3,d*.35f,0x45506b);
     if(style==2||style==5){
      put(x,roof+5.9f,z,.44f,10,.44f,0x50617d);
      put(x,roof+11,z,.55f,.53f,.55f,rose,3);
     }
    }
    for(int a:{-1,1}){
     put(x+a*w*.492f,h*.5f,z-a*d*.492f,1.06f,h,1.06f,0x55698d);
     if(style==3||style>=6)put(x+a*w*.5f,h*.56f,z-a*d*.5f,.6f,h*.84f,.6f,l,3);
    }
    if(h>24&&(z-Z<50||z-Z>192)){
     float dir=z-Z<50?-1.f:1.f;
     put(x,12,z+dir*(d*.5f+.4f),w*.66f,7,.7f,0x141833);
     put(x,10,z+dir*(d*.5f+.8f),w*.59f,.24f,.11f,l,3);
     put(x,12.7f,z+dir*(d*.5f+.8f),w*.41f,1.48f,.11f,l,3);
    }
   }
  }
  if(!lod)for(int k=0;k<8;k++)for(int s:{-1,1}){
   float u=29+27.f*k;
   put(X+125+s*110,2.2f,Z+u,.36f,4.4f,.36f,0x4a3637);
   put(X+125+s*110,5.88f,Z+u,5,6.4f,5,seed+k&1?0x4f7a38:0x3e6b3b,9);
  }
 }
 bool clearsRoad(float x,float z,float radius)const{
  float dist,dir;nearest(x,z,dist,dir);
  return std::abs(dist)>12+radius;
 }
 void turbine(float x,float z,float scale){
  float h=scale*60.f;
  put(x,h*.5f-.42f,z,2*scale,h+.5f,2*scale,0xded6d0);
  put(x,h,z,6*scale,2.42f*scale,2.42f*scale,0xe6e5db);
  put(x,h+1.44f*scale,z,.76f,.53f,.76f,rose,3);
  for(int k=0;k<3;k++){
   float a=(k+float(seed%431)/431.f)*2.094395102f;
   float reach=12*scale;
   put(x+3*scale,h+reach*std::sin(a),z+reach*std::cos(a),.49f*scale,1.14f*scale,2*reach,0xeae8db,0,0,a);
   if(!lod)put(x+3*scale,h+reach*1.95f*std::sin(a),z+reach*1.95f*std::cos(a),.51f*scale,1.16f*scale,scale,0xcc4646,0,0,a);
  }
 }
 void seascape(){
  Rng r{seed};
  float x=X+90+r.next()*70,z=Z+90+r.next()*70;
  if(seed%13u==0){
   turbine(x,z,1.15f);
  }else if(seed%23u==0){
   // Container vessel, bridge and running lights
   put(x,1.2f,z,18,4,109,0x9f3527);
   put(x,4.86f,z,19,4.89f,110,0x243753);
   put(x,12,z-42,16,12,13,0xd8c5ac);
   put(x,18.52f,z-42,21,3.8f,14.1f,0x465978,1);
   put(x,20.58f,z-42,22,.38f,16,0xefe0c7);
   put(x,23,z-42,.38f,6,.38f,0x445665);
   put(x,26,z-42,.54f,.74f,.54f,rose,3);
   constexpr uint32_t cargo[]={0x458e9d,0xad4a31,0xd29532,0xdad1ba,0x345a6e};
   for(int c=-1;c<2;c++)for(int row=0;row<6;row++){
    float h=3+3*int(r.next()*4);
    put(x+5.65f*c,7.3f+h*.5f,z+row*13.5f-25,5.41f,h,13,cargo[int(r.next()*5)]);
   }
  }else if(seed%4==0){
   float s=.78f+r.next()*.82f;
   put(x,.37f,z,5*s,2*s,17*s,0xe2e1de);
   put(x,1.1f*s,z,5.1f*s,.31f*s,17.1f*s,0x23578f);
   put(x,10*s,z,.21f,21*s,.21f,0xc0c8cf);
   put(x,10.6f*s,z+3.1f*s,.14f,18*s,6*s,seed&16?0xffd19c:0xd2e8fb,14,0,-.32f);
   put(x,20.7f*s,z,.31f,.39f,.31f,0xffdb7c,3);
  }
  if(!lod&&seed%3u==0){
   float bx=X+42,bz=Z+42;
   put(bx,.61f,bz,1.3f,2.6f,1.3f,0xea5837,13);
   put(bx,2,bz,.3f,.34f,.3f,sun,3);
  }
 }
 void building(float x,float z){
  if(type==Coast&&(seed&4)){
   // An alternating red and white light station and lantern balcony.
   for(int j=0;j<5;j++){
    float w=11-j*1.2f;
    put(x,3.6f+j*7.4f,z,w,7.42f,w,j%2==1?0xba4535:0xe4e6d6);
   }
   put(x,37,z,9,.8f,9,0x284353);
   put(x,39.4f,z,5,4.2f,5,0xffdf85,3);
   put(x,43.5f,z,10,4.2f,10,0xd03d36,13);
   if(!lod)for(int s:{-1,1})for(int t:{-1,1})
    put(x+s*2.65f,39.4f,z+t*2.65f,.33f,4.2f,.33f,0x33404d);
  }else if(type==Coast){
   // Crescent resort with stepped terraces.
   for(int i=-2;i<=2;i++){
    float h=24-5*std::abs(i);
    put(x+14*i,h*.5f-.07f,z+3*i*i,14,h+.34f,25,0xb5d5d7,1);
    put(x+14*i,h+.17f,z+3*i*i,14.6f,.44f,26,0xf3e0cd);
    if(!lod)for(int n=1;n*3<h;n++)
     put(x+14*i,3.f*n,z+3*i*i,14.3f,.32f,26.5f,n%2?ice:0xffdf99,n%2?3:0);
   }
  }else if(type==Desert){
   put(x,7,z,10,16,10,0x866456);
   put(x,15,z,14,.47f,14,0xad7643);
   put(x,22,z,1.1f,14,1.1f,0x626373);
   put(x,29,z,1.36f,1.22f,1.36f,rose,3);
   for(int j=0;j<6;j++){
    float a=j*1.04719755f;
    put(x+18*std::sin(a),1.63f,z+18*std::cos(a),.92f,3.8f,.92f,0x6d5550);
    put(x+18*std::sin(a),4.5f,z+18*std::cos(a),9,.47f,6,0x2a5276,0,0,.5f);
   }
  }else{
   // Farm or timber lodge.
   float h=type==Alpine?11:6;
   put(x,h*.5f,z,31,h+.3f,18,type==Alpine?0x6c463c:0xe1cbb2,1);
   put(x,h+2.8f,z,44,6.3f,29,type==Alpine?0xcbddea:0x994937,14);
   put(x+11,h+3.6f,z,2,8,2,0x7e5148);
   if(!lod)for(int side:{-1,1}){
    put(x,h*.47f,z+side*10,32,.43f,3.6f,0x835743);
    for(int k=-3;k<=3;k++)put(x+4.7f*k,h*.23f,z+side*11,.34f,h*.46f,.34f,0x62463d);
   }
  }
 }
 void mountain(float x,float z,float radius,float h,float yaw){
  float w=radius*1.86f,d=radius*1.55f;
  uint32_t stone=h>90?palette().rock:sector?palette().mountain:0x445953;
  put(x,h*.5f-2,z,w,h,d,stone,13,yaw);
  if(h>68){
   float f=sat((h-58.f)*.003f,.11f,.42f);
   put(x,h*(1-.5f*f)-1.93f,z,w*f+1.1f,h*f,d*f+1.1f,0xe7eef6,13,yaw);
  }
  if(lod<2)for(int j=0;j<4;j++){
   float a=yaw+1.5708f*j;
   float u=x+.48f*radius*std::sin(a),v=z+.48f*radius*std::cos(a);
   put(u,h*.17f-1,v,radius*.76f,h*.5f,radius*.59f,0x565865,15,yaw+.43f*j);
  }
 }
 void plant(float x,float z,float h,uint32_t variant){
  if(type==Desert){
   h*=.47f;
   put(x,h*.5f-.08f,z,.49f,h,.51f,0x43694a);
   if(!lod)for(int s:{-1,1}){
    float y=h*(s<0?.37f:.53f);
    put(x+s*.44f,y,z,1.22f,.27f,.32f,0x477647);
    put(x+s*.88f,y+h*.14f,z,.34f,h*.35f,.34f,0x477647);
   }
   return;
  }
  put(x,h*.3f-.11f,z,.053f*h,h*.61f,.05f*h,type==Coast?0x885f40:0x523e33);
  if(type==Alpine){
   put(x,h*.62f,z,.49f*h,h*.88f,.49f*h,variant&1?palette().leaf:palette().leaf2,19);
   if(!lod)put(x,h*.87f,z,.36f*h,h*.61f,.36f*h,0x38836b,19);
  }else if(type==Coast){
   for(int j=0;j<(lod?2:4);j++)
    put(x,h*.61f,z,.12f*h,.068f*h,.74f*h,variant&1?0x5a8a3c:0x4b7d3f,9,j*1.5708f+.01f*variant,.26f);
  }else{
   constexpr uint32_t hues[]={0x54793d,0x406845,0x34835c,0xcb8249,0x97a853};
   uint32_t tint=sector&&variant%5?(variant%2?palette().leaf:palette().leaf2):hues[variant%5];
   if(sector&&(sector&8)&&variant%3){
    put(x,h*.77f,z,h*.53f,h*1.13f,h*.53f,tint,19,.01f*variant);
   }else put(x,h*.71f,z,h*.69f,h*.82f,h*.71f,tint,9,.01f*variant);
  }
 }
 // On the long north/south and east/west runs the sector selects a
 // roadside landmark as well as the mile at which it comes into view.
 bool scenicStop(){
  if(!sector)return false;
  int col=int((X+size)/Tile)%10,row=int((Z+size)/Tile)%10;
  bool north=col%5==0&&(row==1+int((sector>>9)%8)||(Z==-49750&&X==0));
  bool east=row%5==0&&col==1+int((sector>>15)%8);
  if(!north&&!east)return false;
  float x=X+(north?81.f:125.f),z=Z+(north?125.f:81.f);
  if(!clearsRoad(x,z,65))return false;
  const auto& pal=palette();
  uint32_t light=pal.beacon,base=pal.glass;
  float h=58.f+float((seed>>3)%70);
  int choice=int((seed>>12)%7);
  if(choice==0){
   // A lit observation wheel. The same contact points anchor spokes,
   // the rim and cabins even on lower-detail tiles.
   float a=north?halfPi:0.f,r=31+(seed%13);
   for(int s:{-1,1})
    put(x+(north?s*9:0),.58f*r,z+(north?0:s*9),2.6f,2.6f,r*1.32f,base,0,a,-s*1.09f);
   int n=lod==2?10:18;
   float centre=r+7.f;
   put(x,centre,z,7,7,7,light,15);
   for(int k=0;k<n;k++){
    float t=k*4*halfPi/n,mid=t+2*halfPi/n;
    auto radial=[&](float angle,float offset,float len,float w,uint32_t c,int kind,float tilt){
     float u=offset*std::cos(angle),v=offset*std::sin(angle);
     put(x+(north?u:0),centre+v,z+(north?0:u),w,w,len,c,kind,a,tilt);
    };
    radial(mid,r*std::cos(2*halfPi/n),2*r*std::sin(2*halfPi/n)+.35f,1.13f,light,3,mid+halfPi);
    if(lod<2){
     radial(t,r*.5f,r,.48f,0xbed5db,0,t);
     radial(t,r,3.8f,3.8f,k%2?base:light,k%2?1:3,0);
    }else if(!(k%2))radial(t,r*.5f,r,.67f,0xbed5db,0,t);
   }
  }else if(choice==1){
   // Layered temple roofs surrounded by stone lanterns.
   for(int k=0;k<6;k++){
    float w=43-k*5.f;
    put(x,k*11+5,z,w,12,w,base,1);
    put(x,k*11+13,z,(w+12)*1.4f,9,(w+12)*1.4f,0xae4232,14,.785398f);
    put(x,k*11+8.5f,z,w+12,.4f,w+12,light,3);
   }
   put(x,73,z,3,19,3,0xffbd60,13);
  }else if(choice==2){
   // A lookout with stacked cantilevered observation decks.
   put(x,h*.5f-.1f,z,8,h,8,0xc8c6ba);
   put(x,h,z,50,19,50,base,15);
   for(int i=0;i<4;i++){
    float width=23+5*i;
    put(x,h+i*5,z,width,4.85f,width,base,1,.21f*i);
    put(x,h+i*5+2.25f,z,width+1,.6f,width+1,light,3,.21f*i);
   }
   put(x,h+33,z,1.5f,33,1.5f,0xb0c7da);
   put(x,h+50,z,1.75f,1.7f,1.75f,rose,3);
  }else if(choice==3){
   // A balloon flight, with basket and burner beneath each envelope.
   for(int i=-1;i<=1;i++){
    float xx=x+29*i,zz=z-18*i,alt=h+23*(i+1);
    put(xx,alt,zz,29,37,29,i==1?0xf2854c:i==0?light:0x689aec,15);
    put(xx,alt-2,zz,28,6,28,0xffefd3,15);
    put(xx,alt-18,zz,2.2f,3,2.2f,sun,3);
    put(xx,alt-21,zz,4,3,4,0x684431);
   }
  }else if(choice==4){
   // Stone portal, with the span safely above every traffic vehicle.
   float xx=north?X:x,zz=north?z:Z,a=north?0:halfPi;
   for(int s:{-1,1}){
    float u=xx+(north?s*18:0),v=zz+(north?0:s*18);
    put(u,19,v,6,39,7,base,0,a);
    put(u,19,v,6.6f,2,8.1f,light,3,a);
    put(u,39,v,8,6,8,0xceb273,14,a);
   }
   put(xx,29,zz,49,5,7,0xb34d2b,0,a);
   put(xx,32,zz,55,1,8,light,3,a);
   put(xx,23,zz,41,1,5,0xbb9557,0,a);
  }else if(choice==5){
   for(int i=-2;i<=2;i++){
    float u=x+14*i,v=z+10*std::abs(i),height=h*(1-.27f*std::abs(i));
    put(u,height*.5f-.1f,v,13,height,18,base,1);
    put(u,height,v,14,1.9f,20,light,3);
    put(u,height+10,v,16,20,20,0x98bacc,14);
   }
  }else{
   // Observatory and tilted antenna array.
   put(x,11,z,52,23,52,base,1);
   put(x,22,z,54,1.5f,54,light,3);
   put(x,25,z,49,48,49,0xb7c5d4,15);
   for(int j=-1;j<=1;j++){
    float xx=x+34*j;
    put(xx,9,z+46,2.7f,19,2.7f,base);
    put(xx,21,z+46,26,6,26,0xdce7f4,15,.47f,-.7f);
    put(xx,26,z+50,.96f,.96f,14,light,3,.47f,.87f);
   }
  }
  return true;
 }
 void landscape(){
  if(type==Sea){seascape();return;}
  Rng r{seed^0xbe40862fu};
  bool feature=scenicStop();
  if(type==Fields&&!feature&&countryside(*this))return;
  bool estate=!feature&&(type==Coast?seed%4==0:seed%11==0)&&clearsRoad(X+125,Z+125,46);
  bool wind=!estate&&!feature&&(type==Fields||type==Desert)&&seed%(sector&&(sector&2)?6:14)==0;
  if(estate)building(X+125,Z+125);
  if(wind)turbine(X+125,Z+125,.8f+r.next()*.4f);
  // Low-frequency ridge bands connect adjacent tiles. Peaks are moved or
  // shrunk around the entire driving strip, including curved connectors.
  if(!feature&&(type==Alpine||type==Desert)){
   float phase=(provinceSeed%627)*.01f;
   float wave=.51f+.29f*std::sin(X*.002f+Z*.001f+phase)+.20f*std::cos(Z*.0036f-X*.0015f-phase);
   int peaks=type==Alpine?4:1+int(wave*3);
   for(int j=0;j<peaks;j++){
    float x=X+50+r.next()*150,z=Z+50+r.next()*150;
    float rad=33+r.next()*73;
    float h=(type==Alpine?65+wave*149:18+wave*47)*(.56f+.6f*r.next());
    float a=6.28f*r.next();
    float d,angle;nearest(x,z,d,angle);
    rad=std::min(rad,std::abs(d)-13);
    if(estate||wind)rad=std::min(rad,std::hypot(x-X-125,z-Z-125)-46.f);
    if(rad<16)continue;
    h=std::min(h,rad*2.7f);
    if(type==Alpine)mountain(x,z,rad,h,a);
    else{
     put(x,h*.21f-1,z,rad*1.51f,h*.74f,rad*1.36f,sector?palette().desert:0xb57340,15,a);
     if(h>26&&j==0){
      put(x,h*.39f-1,z,rad*.86f,h*.91f,rad*.66f,0x9e5036,17,a);
      put(x,h*.86f-1,z,rad*.94f,h*.09f,rad*.69f,0xda9056,17,a);
     }
    }
   }
  }else if(type==Fields&&!feature&&!estate&&!wind&&seed%3u==0){
   for(int n=0;n<5;n++)put(X+51+n*37,-.016f,Z+125,35,.04f,192,n%2?0x878244:0xa1984f,16);
   if(!lod)for(int n=0;n<12;n++){
    float x=X+41+161*r.next(),z=Z+42+166*r.next();
    put(x,.77f,z,3.5f,1.77f,2.2f,0xc6a257,0,.76f);
   }
  }
  int count=lod==2?5:lod==1?21:64;
  if(sector&&type==Fields&&(sector&16))count+=count/2;
  for(int j=0;j<count&&int(b.size())<budget-5;j++){
   float x=X+6+r.next()*238,z=Z+6+r.next()*238,h=7+r.next()*11;
   uint32_t variant=uint32_t(r.next()*61);
   if(sector&&type==Fields)h*=.74f+float((sector>>16)%14)*.06f;
   if(!clearsRoad(x,z,h*.41f))continue;
   if(feature&&std::hypot(x-X-111,z-Z-111)<112)continue;
   if((estate||wind)&&std::hypot(x-X-125,z-Z-125)<48)continue;
   if(type==Desert&&variant%3)put(x,.09f,z,h*.44f,h*.31f,h*.35f,0x9c6952,15,.33f*variant);
   else plant(x,z,h,variant);
  }
 }
 void run(int ix,int iz){
  const bool west=ix%5==0||district(X,Z+125)>=0;
  const bool south=iz%5==0||district(X+125,Z)>=0;
  constexpr uint32_t ground[]={0x303349,0x2d4454,0x524350,0x3f475c,0x175c82,0x8f9160,0x375e48,0xb58258,0x576e41};
  auto& pal=palette();
  uint32_t tint=type==Sea?pal.sea:type==Fields?pal.meadow:type==Alpine?pal.mountain:type==Desert?pal.desert:ground[int(type)];
  put(X+125,type==Sea?-.48f:-.21f,Z+125,250,.22f,250,tint,type==Sea?12:16);
  if(west)deck(X,Z,false);
  if(south)deck(X,Z,true);
  auto crossAt=[&](float x,float z){if(junction(x,z))put(x,-.1f,z,20,.2f,20,0x212b41,11);};
  crossAt(X,Z);
  mountainRoute(false);
  if(west)furnish(X,Z,false);
  if(south)furnish(X,Z,true);
  mountainRoute(true);
  if(type<=NorthernCity)urbanScene();else landscape();
 }
};
}
inline void generateTile(Batch& b,int ix,int iz,int lod,int64_t rx=0,int64_t rz=0){
 b.clear();
 if(ix< -200||iz< -200||ix>199||iz>199)return;
 lod=lod<0?0:lod>2?2:lod;
 int budget=lod==0?430:lod==1?130:28;
 if(b.capacity()<(size_t)budget)b.reserve(budget);
 uint64_t key=WorldDetail::province(rx,rz);
 uint32_t area=key?uint32_t(key>>32)|1u:0u;
 uint32_t sector=key?WorldDetail::hash((ix+200)/10,(iz+200)/10,area)|1u:0u;
 uint32_t tileSeed=WorldDetail::hash(ix,iz,uint32_t(key)^sector);
 WorldDetail::Generator gen{b,Tile*ix,Tile*iz,lod,budget,WorldDetail::region(Tile*ix+125,Tile*iz+125,rx,rz),tileSeed,area,sector,rx,rz};
 gen.run(ix,iz);
}
}
