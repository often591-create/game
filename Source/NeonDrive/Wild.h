#pragma once
#include "Bends.h"
#include "TileSpace.h"
#include <vector>

// The open country beside the road. What stops a car is exactly what is
// drawn: the same boxes that make the picture, as they stand after the roads
// were bent. Nothing here is stored; tiles are made again when needed.
namespace ND { namespace Wild {
enum Shape:uint8_t {Wall,Round,Loose};
struct Thing {float x,z,hw,hd,s,c,top;Shape shape;};
struct Flat {float x,z,hw,hd,s,c,top;bool wet;};
struct Land {
 int ix=1<<20,iz=0;int64_t rx=0,rz=0;uint32_t used=0;
 std::vector<Thing> things;std::vector<Flat> flats;
};
// Coast, mountains, desert and fields. Not the sea and not a city.
inline bool country(float x,float z,int64_t rx,int64_t rz){
 return WorldDetail::region(std::floor(x/Tile)*Tile+125,std::floor(z/Tile)*Tile+125,rx,rz)>=WorldDetail::Coast;
}
// Anywhere a car may leave the road: also the blocks of a town, except the
// landmark squares.
inline bool open(float x,float z,int64_t rx,int64_t rz){
 return country(x,z,rx,rz)||WorldDetail::walkable(x,z,rx,rz);
}
// Roads with a barrier: the ring motorway, the bridges and the mountain pass.
inline bool fenced(float x,float z,int64_t rx,int64_t rz){
 WorldDetail::resolve(x,rx);WorldDetail::resolve(z,rz);
 const float ring=43750.f;
 if(std::abs(std::abs(x)-ring)<16.f||std::abs(std::abs(z)-ring)<16.f||x>31240.f)return true;
 if(x>-18750.f)return false;
 const float ox=WorldDetail::passOrigin(x+20.f),oz=WorldDetail::passOrigin(z+20.f);
 return x-ox<1270.f&&z-oz<1270.f&&WorldDetail::switchback(ox,oz,rx,rz);
}
inline bool onKerb(float x,float z,bool town){
 // Streets at the edge of a town belong to a country tile as well.
 const float a=std::abs(std::remainder(x,250.f)),b=std::abs(std::remainder(z,250.f));(void)town;
 return (a>10.f&&a<12.6f)||(b>10.f&&b<12.6f);
}
inline void build(Land& land){
 static thread_local Batch b;
 generateTile(b,land.ix,land.iz,0,land.rx,land.rz);Bends::roads(b,land.rx,land.rz,0);
 land.things.clear();land.flats.clear();
 const bool town=!country(land.ix*250.f+125,land.iz*250.f+125,land.rx,land.rz);
 for(const auto& o:b){
  const float low=o.y-.5f*o.h,high=o.y+.5f*o.h;
  // A harvested field carries the car on its stubble, not on the soil below.
  if(o.kind==16&&o.w>40.f&&o.d>40.f&&high<.1f&&high>-.09f){land.flats.push_back({o.x,o.z,.5f*o.w,.5f*o.d,std::sin(o.rot),std::cos(o.rot),high+.08f,false});continue;}
  // The planted mound of a square, and bales lying on their side.
  if(o.kind==9&&o.w>10.f&&o.d>10.f&&o.h>3.f&&low<.5f){land.things.push_back({o.x,o.z,.47f*o.w,.47f*o.d,std::sin(o.rot),std::cos(o.rot),high,Round});continue;}
  if(o.kind==17&&std::abs(o.slope)>.95f&&low<1.f&&high>.55f){land.things.push_back({o.x,o.z,.48f*std::max(o.w,o.h),.48f*o.d,std::sin(o.rot),std::cos(o.rot),high,Round});continue;}
  if(o.kind==2||o.kind==9||o.kind==10||o.kind==11||o.kind==16||o.kind==19||o.kind==18)continue;
  const float s=std::sin(o.rot),c=std::cos(o.rot);
  // Rows of seedlings and stubble pass between the wheels. Bunds are climbed.
  const float longest=std::max(o.w,o.d),narrow=std::min(o.w,o.d);
  const bool field=o.kind==0&&longest>40.f&&longest<80.f&&narrow<1.5f&&high<.9f;
  if(field&&high<.15f)continue;
  if(high<.35f||field){
   if(o.w*o.d>4.f&&high>-.09f&&o.kind!=14)land.flats.push_back({o.x,o.z,.5f*o.w,.5f*o.d,s,c,high,o.kind==12});
   continue;
  }
  if(low>1.25f||std::abs(o.slope)>.95f||o.kind==3||o.kind==12)continue;
  const float hw=.5f*o.w,hd=.5f*o.d;
  // Lamp posts, signals and sign gantries have rules of their own: posts().
  const bool bark=o.rgb==0x523e33||o.rgb==0x885f40;
  if(!bark&&std::max(hw,hd)<.27f&&high>4.5f&&onKerb(o.x-land.ix*250.f,o.z-land.iz*250.f,town))continue;
  if(o.kind==13||o.kind==15||o.kind==17){
   // Rocks and hills narrow towards the top. Take them at bumper height.
   const float up=sat((.5f-low)/std::max(.5f,o.h)),k=(o.kind==17?1.f:.90f)*(1.f-.55f*up);
   if(high>.55f)land.things.push_back({o.x,o.z,hw*k,hd*k,s,c,high,Round});
   continue;
  }
  const bool slight=std::min(hw,hd)<.16f&&high<1.9f&&std::max(hw,hd)<11.f;
  land.things.push_back({o.x,o.z,hw,hd,s,c,high,slight?Loose:Wall});
 }
}
inline const Land& at(int ix,int iz,int64_t rx,int64_t rz){
 static thread_local Land cache[16];static thread_local uint32_t clock=0;
 TileSpace::normalize(ix,rx);TileSpace::normalize(iz,rz);
 Land* oldest=cache;clock++;
 for(auto& l:cache){
  if(l.ix==ix&&l.iz==iz&&l.rx==rx&&l.rz==rz){l.used=clock;return l;}
  if(l.used<oldest->used)oldest=&l;
 }
 oldest->ix=ix;oldest->iz=iz;oldest->rx=rx;oldest->rz=rz;oldest->used=clock;build(*oldest);
 return *oldest;
}
// Tiles whose contents can reach this point, with the offset of each.
template<class F> void around(float x,float z,float reach,int64_t rx,int64_t rz,F&& visit){
 const int ix=int(std::floor(x/250.f)),iz=int(std::floor(z/250.f));
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
  const float lx=x-(ix+i)*250.f,lz=z-(iz+j)*250.f;
  if(lx<-reach||lx>250.f+reach||lz<-reach||lz>250.f+reach)continue;
  int tx=ix+i,tz=iz+j;int64_t ax=rx,az=rz;
  TileSpace::normalize(tx,ax);TileSpace::normalize(tz,az);
  visit(at(tx,tz,ax,az),(ix+i-tx)*250.f,(iz+j-tz)*250.f);
 }
}
// Height under a wheel, in drawn coordinates. wet: standing in a paddy.
inline float ground(float x,float z,int64_t rx,int64_t rz,bool* wet=nullptr){
 float top=-.10f;bool water=false;
 around(x,z,30.f,rx,rz,[&](const Land& l,float ox,float oz){
  for(const auto& f:l.flats){
   const float X=x-ox-f.x,Z=z-oz-f.z,a=X*f.c-Z*f.s,b=X*f.s+Z*f.c;
   if(std::abs(a)<f.hw&&std::abs(b)<f.hd&&f.top>=top){top=f.top;water=f.wet;}
  }
 });
 if(wet)*wet=water;
 return water?top-.10f:top;
}
// A disc against one thing: the depth, and the way out.
inline float touch(const Thing& t,float X,float Z,float r,float& nx,float& nz){
 const float a=X*t.c-Z*t.s,b=X*t.s+Z*t.c;float na,nb,depth;
 if(t.shape==Round){
  // An ellipse, taken as a circle in stretched space.
  const float A=t.hw+r,B=t.hd+r,q=std::sqrt(a*a/(A*A)+b*b/(B*B));
  if(q>=1.f)return 0;
  na=a/(A*A);nb=b/(B*B);const float n=std::hypot(na,nb);
  if(n<1e-7f){na=1;nb=0;}else{na/=n;nb/=n;}
  depth=(1.f-q)*std::min(A,B);
 }else{
  const float ca=sat(a,-t.hw,t.hw),cb=sat(b,-t.hd,t.hd),da=a-ca,db=b-cb,d=std::hypot(da,db);
  if(d>=r)return 0;
  if(d>1e-5f){na=da/d;nb=db/d;depth=r-d;}
  else{
   const float ea=t.hw-std::abs(a),eb=t.hd-std::abs(b);
   if(ea<eb){na=a<0?-1.f:1.f;nb=0;depth=ea+r;}else{na=0;nb=b<0?-1.f:1.f;depth=eb+r;}
  }
 }
 nx=na*t.c+nb*t.s;nz=nb*t.c-na*t.s;
 return depth;
}
}}
