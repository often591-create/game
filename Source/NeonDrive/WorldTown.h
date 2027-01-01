#pragma once
// How places look where the map only knows their streets: what stands along a
// street and behind it, by country and by how much of a town it is. Only rules
// and numbers; WorldBuild.h finds the room and puts the houses there. All is
// drawn from hashes of global coordinates, so the same spot always looks alike.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ND { namespace Atlas {
enum Country:uint8_t {China,Taiwan,Japan,Korea};
inline Country country(double lon,double lat){
 if((lon>=129.5&&lat<41.5)||(lon>=139.&&lat<46.)||(lon>122.9&&lat<31.)||(lon>129.1&&lat<34.75))return Japan;
 if(lat>32.9&&lat<38.6&&lon>124.5)return Korea;
 if(lon>119.3&&lon<122.2&&lat>21.7&&lat<25.5&&(lon>120.||lat<23.9))return Taiwan;
 return China;
}
// What an area of the map is for. 1 to 3 and above are also what Area holds.
enum Zone:uint8_t {Open,Green,Water,Homes,Trade,Works,Campus,Bare,Field,Sand,Lawn};
// What the ground is covered with, in City::cover: 1 woods and parks, 2 water,
// 3 fields, 4 sand, 5 yards of a town, 6 lawns without a wood on them.
enum Cover:uint8_t {Fields=3,Sands=4,Yards=5,Lawns=6};
constexpr int Blocks=8; // To a side of a tile: some 250 m each.
struct Block {
 float streets=0,shops=0;      // Kilometres and points of interest to the square kilometre.
 float houses=0,roofs=0;       // Those the map knows: how many, and square metres.
 float high=0,weight=0;        // Known heights, weighted.
 float c4=0,s4=0;              // Which way the streets run, a quarter turn being all the same.
 float town=0;bool mapped=false; // 0 open country, 1 the middle of a city.
 float tall()const{return weight>0?high/weight:0;}
 float turn()const{return std::hypot(c4,s4)>.02f?std::atan2(s4,c4)*.25f:0;}
};
// A seed whose house is drawn as flats with balconies, or as glass: the three
// bits that decide it in RealMesh.h, offices(), are turned until it fits.
inline uint32_t dress(uint32_t h,bool glass){
 constexpr uint8_t low[]={0,5,5,4,2,2,3,2,3,4}; // The last bits of Real::facades.
 for(uint32_t k=0;k<8;k++){const uint32_t s=(h&~(7u<<21))|((h>>21&7)^k)<<21,b=s<<4;if((((low[(b>>9)%10]^(b>>25&7))&6)==6)==glass)return s;}
 return h;
}
struct Dice {uint32_t r;float operator()(){r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;}};
constexpr float Storey=3.05f;
struct Front {float len=0,deep=0,height=0,gap=0,back=0;bool glass=false,stands=true;};
// One house of a street front. town and high as in Block, kind as in Edge.
inline Front front(Country land,float town,float high,int kind,bool village,uint32_t seed){
 Dice d{seed|1u};for(int i=0;i<3;i++)d();Front f;const float a=d(),b=d(),c=d(),e=d(),g=d();const bool main_=kind<=2;
 auto floors=[&](float n,float ground=1.2f){return std::floor(n)*Storey+ground;};
 if(land==China){
  if(town>.38f){ // Flats over shops; on the great streets a tower here and there.
   const float towers=main_?(high>40?.5f:.10f+.35f*town):.04f+.12f*town;
   if(a<towers){f={24+10*b,17+5*c,floors(17+16*c*(.5f+town)),10+12*e,7+6*g,town>.7f&&b<.45f,true};}
   else f={28+28*b,12+2.5f*c,floors(a>.85f?3:5+2.4f*c,1.8f),5+9*e*e,main_?7.f:4.5f,false,g<.93f};
  }else if(town>.16f||village)f={11+15*b,10+3*c,floors(1.6f+2.6f*c),1.5f+7*e*e,4.5f+2*g,false,g<(village?.9f:.72f)};
  else f={11+4*b,9+2*c,floors(1+1.7f*c),4+8*e,6+5*g,false,g<.72f};
 }else if(land==Korea){
  if(town>.38f){
   if(main_&&a<.16f+.3f*town)f={22+14*b,16+6*c,floors(8+14*c*(.4f+town)),6+8*e,5,b<.5f,true};
   else f={12+7*b,11+4*c,floors(main_?3.5f+4*c:3+1.9f*c),2+3.5f*e*e,3.5f,false,g<.92f};
  }else f={10+5*b,9+2*c,floors(1+1.8f*c),4+9*e,5+4*g,false,g<(village?.85f:.55f)};
 }else if(land==Taiwan){
  // Rows of narrow houses, wall to wall, every one of its own height.
  const bool block=main_&&town>.45f&&a<.15f+.35f*town;
  if(block)f={18+10*b,16+5*c,floors(7+9*c*(.5f+town)),2+4*e,4,false,true};
  else if(town>.2f||village)f={11+4*b,14+4*c,floors(2.6f+2.5f*c,1.6f),e<.16f?5+5*g:0,3.4f,false,g<.95f};
  else f={9+4*b,10+3*c,floors(1+2.3f*c),4+12*e,5+6*g,false,g<.5f};
 }else{
  if(main_&&town>.45f&&a<.25f+.5f*town)f={11+9*b,13+6*c,floors(4+9*c*(.35f+town)),1.5f+2*e,3,b>.7f,true};
  else f={8.5f+3*b,8+2.5f*c,floors(2+.35f*c,1.1f)+1.3f*d(),2.2f+3.4f*e*e,3.2f+1.6f*g,false,g<(town>.2f||village?.93f:.5f)};
 }
 return f;
}
// What fills the ground behind the streets: one thing to a block, in rows.
struct Estate {float len=0,deep=0,row=0,gap=0,height=0,wobble=0,keep=1,room=5;bool glass=false;explicit operator bool()const{return len>0;}};
inline Estate estate(Country land,const Block& b,uint8_t zone,uint32_t seed){
 Dice d{seed|1u};for(int i=0;i<3;i++)d();const float k=d(),u=d(),v=d(),t=b.town,high=b.tall();
 auto floors=[](float n){return std::floor(n)*Storey+1.5f;};
 const Estate none;
 if(zone==Works)return {42+26*u,22+14*v,46+16*v,12,8+4*u,1.5f,.85f,7};
 if(zone==Campus)return {42+18*u,14,40,22,floors(4+2*v),Storey,.72f,8};
 if(land==Taiwan||land==Japan)return none; // Their blocks are small: the street fronts fill them.
 if(t<.30f&&zone!=Homes&&zone!=Trade)return none;
 const Estate walkup{40+16*u,12,25.5f+3*v,7,floors(6),0,.96f,5},middling{32+8*u,14,40+5*v,13,floors(9+2.9f*v),Storey,.93f,6},
  tower{27+12*u,16.5f,56+8*v,25,floors(17+16*v),Storey*2,.92f,7},office{32+10*u,30,62,26,floors(14+26*v*t),9*Storey,.88f,9,true};
 if(land==Korea){
  const Estate slab{46+12*u,12.5f,50+7*v,11,floors(14+11*v),Storey,.94f,7},villas{13,11.5f,17,4,floors(3+1.9f*v),Storey,.9f,3.5f};
  return k<.46f?slab:k<.80f?villas:t>.75f&&k<.9f?office:none;
 }
 if(high>45&&t>.5f)return k<.45f?tower:k<.72f?office:k<.9f?middling:none;
 if(t>.78f)return k<.22f?walkup:k<.38f?middling:k<.76f?tower:k<.92f?office:none;
 if(t>.55f)return k<.34f?walkup:k<.54f?middling:k<.84f?tower:none;
 const Estate lanes{11.5f,10.5f,15.5f,2.6f,floors(2.5f+2.5f*v),Storey,.88f,3.5f}; // A village the city has grown around.
 return k<.36f?walkup:k<.52f?middling:k<.66f?tower:k<.78f?lanes:none;
}
// A village around its point on the map.
struct Village {float reach=0;Estate rows;};
inline Village village(Country land,double lat,int rank,uint32_t seed){
 Dice d{seed|1u};for(int i=0;i<3;i++)d();const float u=d(),v=d();Village q;
 q.reach=rank==2?190+120*u:rank==3?100+110*u:55+60*u;
 // In the north low houses in tight rows that face the sun, in the south taller and looser.
 if(land==China)q.rows=lat>32.5?Estate{13,8.5f,17+3*v,2.4f,Storey*1.35f,1.6f,.86f,3}:Estate{11.5f,10,17.5f+4*v,4.5f,Storey*2.6f,Storey,.74f,3};
 else if(land==Japan)q.rows={10.5f,8.5f,19,7,6.4f,1.2f,.6f,3};
 else q.rows={11,9.5f,17,5,Storey*1.9f,Storey,.66f,3};
 return q;
}
// How high a house is whose outline the map has but not its height. slim: how
// much longer than wide. high: what the houses around are known to be.
inline float guess(Country land,const Block& b,uint8_t zone,float area,float slim,uint32_t own,uint32_t estate_){
 const float u=float(own&1023)/1023.f,e=float(estate_>>4&1023)/1023.f,t=b.town;const bool taller=float(estate_>>16&255)<50+120*t+(b.tall()>40?60:0);
 if(zone==Works&&area>260)return 7.5f+4.5f*u;
 if((land==China||land==Korea)&&zone!=Campus&&t>.33f&&area>=240&&area<2000){
  if(land==Korea&&slim>2.2f&&area>420)return std::floor(13+12*e)*Storey+1.5f;
  if(land==China&&slim<2.6f&&area<1200&&taller)return std::floor(16+16*e+2*u)*Storey+1.5f;
  if(land==China)return std::floor(slim>2.2f?5.6f+1.3f*e:4+4*u)*Storey+1.8f;
 }
 const float h=area<130?(land==Japan?5.6f+2.6f*u:4.5f+u*5):area<260?6+u*(t>.5f?12:8):area<1500?9+u*u*(8+28*t):area<5000?9+u*14:7+u*7;
 return b.weight>3&&b.tall()>4?std::min(h,1.8f*b.tall()+4):h;
}
}}
