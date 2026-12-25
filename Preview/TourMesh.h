#pragma once
#include "Tour.h"
#include "Mesh.h"

// Independent, deterministic scenery for a user-supplied route. All placements
// use route metres rather than the current camera or the streaming window.
namespace ND { namespace TourDetail {
constexpr size_t vertexLimit=61440;
struct P { float x,y,z; };
struct Station {
 float x,z,c,s;
 P point(float side,float h,float forward=0)const{
  return {x+side*c+forward*s,h,z-side*s+forward*c};
 }
 float yaw()const{return std::atan2(s,c);}
};
struct Scene {
 const Tour& tour;
 std::vector<V>& out;
 float originX,originZ,base;
 int theme,first,last;
 Batch objects;
 size_t pending=0;
 std::vector<Station> path;
 Scene(const Tour& route,std::vector<V>& vertices,float x,float z,float b,int kind):
  tour(route),out(vertices),originX(x),originZ(z),base(b),theme(kind){
  first=int(std::max(base-140.f,-tour.leadIn));
  last=int(std::min(base+760.f,std::ceil((tour.length+tour.runOut)/4.f)*4.f));
  objects.reserve(1350);path.reserve(361);
  // A safety margin beyond each visible end stabilizes placements on bends.
  for(int k=-105;k<=260;k++)path.push_back(station(base+k*4));
 }
 Station station(float distance)const{
  float x,z,a;
  const float d=std::clamp(distance,0.f,float(tour.length));
  tour.pose(d,0,x,z,a);
  const float c=std::cos(a),s=std::sin(a);
  return {(x-originX)+(distance-d)*s,(z-originZ)+(distance-d)*c,c,s};
 }
 // All opaque roadside objects are checked against the entire nearby
 // polyline. An intersecting return leg can occupy either side of this leg.
 bool free(P p,float radius)const{
  // 0.32 m includes the deviation between 4 m samples and the curved edge
  // of an exclusion disk of radius 10 m or larger.
  float gap=10.32f+radius;
  for(auto& k:path){
   float x=p.x-k.x,z=p.z-k.z;
   if(x*x+z*z<gap*gap)return false;
  }
  return true;
 }
 bool room(size_t n)const{return out.size()+pending+n<=vertexLimit;}
 void add(P p,float w,float h,float d,uint32_t color,uint32_t kind=0,float yaw=0,float tilt=0){
  size_t cost=kind==15?60:kind==14?12:kind==13?(h>32&&w>20?150:21):kind==12||kind==16?6:36;
  if(!room(cost))return;
  box(objects,p.x,p.y,p.z,w,h,d,color,kind,yaw,tilt);pending+=cost;
 }
 void tri(P a,P b,P c,uint32_t rgb,uint32_t kind,bool upward=false){
  P u{b.x-a.x,b.y-a.y,b.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
  P n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
  float len=n.x*n.x+n.y*n.y+n.z*n.z;
  if(len<1.e-10f||!room(3))return;
  float scale=(upward&&n.y<0?-1.f:1.f)/std::sqrt(len);
  for(P p:{a,b,c})out.push_back({p.x,p.y,p.z,rgb,n.x*scale,n.y*scale,n.z*scale,kind});
 }
 void quad(P a,P b,P c,P d,uint32_t rgb,uint32_t kind,bool upward=false){
  tri(a,b,c,rgb,kind,upward);tri(c,d,a,rgb,kind,upward);
 }
 void ribbon(){
  const bool shore=theme==1||theme==2;
  uint32_t land=theme==0?0x343a4a:theme==1?0x15658b:theme==2?0x206261:0x627e43;
  add({0,shore?-1.75f:-.41f,0},3200,.22f,3200,land,shore?12:16);
  // Shared edge vertices at 2 m spacing carry lane distance and continuous
  // route chainage. Even the dashes stay in phase when the origin changes.
  auto pavement=[&](const Station& a,float side,float dist){
   P p=a.point(side,0);
   out.push_back({p.x,0,p.z,0x202a38,side,dist,1.f,2});
  };
  Station a=station(float(first));
  for(int i=first;i<last;i+=2){
   float d=float(i);
   Station b=station(d+2);
   pavement(a,-10,d);pavement(b,-10,d+2);pavement(b,10,d+2);
   pavement(b,10,d+2);pavement(a,10,d);pavement(a,-10,d);
   a=b;
  }
  for(int i=(first-int(base))/4;i<(last-int(base))/4;i++){
   const Station& p=path[i+105];const Station& q=path[i+106];
   auto band=[&](float l,float h,float r,float k,uint32_t color,uint32_t kind){
    quad(p.point(l,h),q.point(l,h),q.point(r,k),p.point(r,k),color,kind,true);
   };
   if(shore){
    band(-312,-.61f,-12,-.24f,theme==1?0x727949:0x486439,16);
    band(10,-.044f,18,-1.78f,theme==1?0xc5a473:0x5c7065,17);
   }
   for(float side:{-1.f,1.f}){
    float distance=base+i*4.f;
    bool urban=theme==0;
    float width=urban?17:13;
    band(side*9.98f,-.039f,side*width,-.064f,urban?0x777786:0x57606a,16);
    // No barrier, fence or curb is placed across a turning carriageway.
    float edge=side*11.19f;
    if(!free(p.point(edge,0),.34f)||!free(q.point(edge,0),.34f)||
       !free(station(distance+2).point(edge,0),.34f))continue;
    if(urban){
     band(edge,-.08f,edge,.145f,0xa09ca1,0);
     band(edge,.145f,side*15.2f,.126f,0x746e79,16);
    }else{
     float low=shore&&side>0?-.52f:.48f;
     band(edge,low,edge,.746f,theme==1?0xc0c8cb:0x777d80,0);
     band(edge,.746f,edge+side*.27f,.77f,side>0?0xffce86:0xdcebf0,26);
     if(shore&&side>0)band(edge,-.53f,edge,-1.76f,0x4c5265,17);
    }
   }
  }
 }
 void finish(){
  float dist=float(tour.length);
  if(dist<base-140||dist>base+756)return;
  auto p=station(dist);
  float a=p.yaw();
  for(float sign:{-1.f,1.f}){
   P foot=p.point(sign*12.35f,4.4f);
   if(free(foot,.9f)){
    add(foot,1.07f,9.4f,1.2f,0x283549,0,a);
    add(p.point(sign*11.77f,4.45f),.18f,8.81f,1.23f,ice,3,a);
   }
  }
  add(p.point(0,8.62f),26,2.75f,1.16f,0x202b43,0,a);
  add(p.point(0,7.31f),26.1f,.16f,1.24f,ice,3,a);
  add(p.point(0,9.94f),26.1f,.16f,1.24f,rose,3,a);
  // Two rows of chequerboard flags and a painted line at exactly s=length.
  for(int i=0;i<20;i++)for(int j=0;j<2;j++){
   float x=i*1.2f-12,y=7.43f+j*1.2f;
   uint32_t ink=(i+j)%2?0xfafceb:0x0c1020;
   quad(p.point(x,y,-.6f),p.point(x,y+1.2f,-.6f),p.point(x+1.2f,y+1.2f,-.6f),
        p.point(x+1.2f,y,-.6f),ink,(i+j)%2?3:6);
   float u=-10.f+i,v=j-1.f;
   quad(p.point(u,.022f,v),p.point(u,.022f,v+1),p.point(u+1,.022f,v+1),p.point(u+1,.022f,v),ink,6,true);
  }
 }
 void streetlights(){
  for(int s=first;s<=last;s++){
   if(s%10)continue;
   Station p=station(float(s));
   float a=p.yaw();
   for(int side:{-1,1}){
    if((s%30)==0&&(theme==0||side<0||s%60==0)){
     P post=p.point(12.28f*side,4.27f);
     if(!free(post,.24f))continue;
     add(post,.145f,8.74f,.145f,0x536071,0,a);
     add(p.point(10.53f*side,8.61f),3.74f,.146f,.25f,0x526072,0,a);
     add(p.point(9.35f*side,8.46f),1.57f,.166f,.423f,theme==0?0xffd49a:0xffecba,26,a);
     if(theme==0){
      add(p.point(12.49f*side,5.97f),.071f,2.12f,.85f,(s/30)%2?0xd94859:0x2389a7,0,a);
      add(p.point(12.49f*side,5.05f),.12f,.14f,.88f,0xffdc90,3,a);
     }
    }else if(theme!=0){
     P post=p.point(11.49f*side,.395f);
     if(!free(post,.34f))continue;
     add(post,.188f,1.14f,.185f,0x525764,0,a);
     add(p.point(11.49f*side,1.03f),.239f,.18f,.205f,side>0?0xffae3b:0xc2f0ff,26,a);
    }
   }
  }
 }
 // A green-glass tiered spire, arcade shopfronts and a second skyline set
 // back from the street give the city route a distinct silhouette.
 void spire(Station p,float side){
  float a=p.yaw();
  auto slab=[&](float width,float centre,float height,uint32_t color,uint32_t kind){
   add(p.point(side,centre),width,height,width,color,kind,a);
  };
  slab(51,26,54,0x2c6065,1);
  for(int j=0;j<8;j++){
   float h=53.f+j*25.f;
   for(int k=0;k<3;k++)slab(35.f+3*k,h+4.15f+k*8.33f,8.34f,k==2?0x386e70:0x1f4e59,1);
   slab(43,h+24.9f,.8f,0x87f7dc,26);
   for(int s:{-1,1})add(p.point(side+s*19,h+19.8f,-20.53f),1.6f,8.6f,.47f,0x689e93,0,a);
  }
  slab(24,263,21,0x387585,1);
  slab(17,278,10,0x538d96,1);
  slab(12,283,1.26f,ice,3);
  slab(5,296,27,0x5d8591,0);
  slab(1.6f,319,20,0xb1d8ec,0);
  slab(2,329,1.9f,rose,3);
 }
 void city(){
  constexpr uint32_t glass[]={0x234359,0x443c54,0x354766,0x234751,0x4d4046,0x384461};
  constexpr uint32_t neon[]={0xec5179,0x4ee8e7,0xffb556,0xbc77ff,0x7dcfff};
  for(int s=first;s<=last;s++){
   if((s-320)%1200)continue;
   auto p=station(float(s));
   if(free(p.point(127,0),37))spire(p,127);
   else if(free(p.point(-127,0),37))spire(p,-127);
  }
  for(int s=first;s<=last;s++){
   if(s%40)continue;
   Station p=station(float(s));float a=p.yaw();
   for(int side:{-1,1}){
    Rng r{WorldDetail::hash(s,side,32)};
    bool courtyard=r.next()<.12f;
    float w=16+9*r.next(),d=20+11*r.next(),u=side*(26+w*.5f+3*r.next());
    float h=14.f+r.next()*r.next()*113.f;
    uint32_t color=glass[int(r.next()*6)],lamp=neon[int(r.next()*5)];
    if(!courtyard&&free(p.point(u,0),std::hypot(w+3,d+3)*.5f)){
     auto block=[&](float v,float y,float width,float height,float depth,uint32_t tint,uint32_t kind){
      add(p.point(v,y),width,height,depth,tint,kind,a);
     };
     block(u,h*.5f-.2f,w,h+.6f,d,color,1);
     block(u,3.02f,w+2,6.5f,d+2,0x394257,1);
     block(u,6.4f,w+2.9f,.48f,d+2.9f,0x879295,0);
     block(u,h+.21f,w+.29f,.44f,d+.29f,lamp,26);
     block(u,h+1.49f,w*.43f,2.6f,d*.47f,0x41475a,0);
     float shop=u-side*(w*.5f+1.2f);
     block(shop,4.22f,.51f,1.13f,d*.76f,lamp,26);
     add(p.point(shop,8.69f,-d*.37f),1.46f,5.f,.36f,0x27304b,0,a);
     for(int j=0;j<3;j++)
      add(p.point(shop,7.09f+1.47f*j,-d*.37f-.21f),.87f,.94f,.13f,lamp,3,a);
     if(h>42.f){
      block(u,h+4,w*.62f,8,d*.66f,color,1);
      block(u,h+10,.47f,9,.49f,0xabadae,0);
      block(u,h+14.64f,.66f,.88f,.66f,rose,3);
     }
    }
    float tower=60+142*r.next(),v=side*(79+14*r.next());
    if(free(p.point(v,0),26)){
     add(p.point(v,tower*.5f-.35f),27,tower+1,32,color,1,a);
     add(p.point(v,tower+3.52f),22,7,27,0x33485b,1,a);
     if(r.next()<.54f)add(p.point(v,tower+15),16,16,16,0x84a6bd,14,a);
     else add(p.point(v,tower+6.8f),23,.75f,28,lamp,3,a);
    }
   }
  }
  for(int s=first;s<=last;s++)if(s%54==0){
   auto p=station(float(s));
   Rng r{WorldDetail::hash(s,47)};
   for(int side:{-1,1}){
    float h=57+97*r.next(),u=side*(173+39*r.next());
    if(free(p.point(u,0),34))add(p.point(u,h*.5f-.4f),39,h+1,41,0x495269,1,p.yaw());
   }
  }
 }
 void hills(){
  for(int s=first;s<=last;s++){
   if(s%70)continue;
   auto p=station(float(s));
   for(int side:{-1,1}){
    Rng r{WorldDetail::hash(s,side,theme+517)};
    if(side>0&&theme==1&&r.next()<.76f)continue;
    float u=side*(222+85*r.next());
    float h=(theme==1&&side>0?52:135)+117*r.next();
    if(theme==0)h*=.69f;
    if(free(p.point(u,0),150))
     add(p.point(u,h*.5f-8),247,h,219,0x56695c,13,r.next()*6);
    if(theme==0||side>0)continue;
    float front=-(80+21*r.next()),peak=41+r.next()*84;
    if(free(p.point(front,0),59))
     add(p.point(front,peak*.5f-6),103,peak,95,0x506449,13,r.next()*6);
   }
  }
 }
 void boat(Station p,float side,float scale){
  float a=p.yaw();
  add(p.point(side,-1.05f),3.9f*scale,1.56f,13.7f*scale,0xeee2cd,0,a);
  add(p.point(side,-.65f),4*scale,.23f,13.82f*scale,0x9c392b,0,a);
  add(p.point(side,6.4f),.19f,14,.19f,0xd7dae4,0,a);
  for(int i:{-1,1}){
   P a0=p.point(side,.23f,.15f*i),b=p.point(side,.73f,5.7f*i*scale);
   P c=p.point(side,i<0?10.f:13.f,.14f*i);
   tri(a0,b,c,i<0?0xffdb95:0xfdfcff,0);
   tri(c,b,a0,i<0?0xffdb95:0xfdfcff,0);
  }
 }
 void coast(){
  for(int s=first;s<=last;s++){
   if(s%48)continue;
   Rng r{WorldDetail::hash(s,theme,417)};
   Station p=station(float(s));
   float side=38+r.next()*98;
   if(r.next()<.4f&&free(p.point(side,0),12))boat(p,side,.78f+r.next()*.49f);
   if(theme==1&&s%672==192&&free(p.point(63,0),21)){
    add(p.point(63,-.9f),37,9,33,0x5c655f,15);
    for(int i=0;i<5;i++){
     float w=9.3f-i*.86f;
     add(p.point(63,4.7f+i*5.42f),w,5.43f,w,i%2?0xb7413c:0xefe7d4,0,p.yaw());
    }
    add(p.point(63,29.5f),8,.71f,8,0x343646,0,p.yaw());
    add(p.point(63,31.5f),4.81f,3.5f,4.81f,0xffdf89,3,p.yaw());
    add(p.point(63,34.8f),9,3.53f,9,0xc54132,13,p.yaw());
   }
   if(theme==2&&s%384==144&&free(p.point(37,0),23)){
    // A floating timber pontoon and pavilion.
    add(p.point(35,-.59f),36,.82f,3.3f,0x896552,0,p.yaw());
    for(int x:{42,49})for(int z:{-3,3})add(p.point(x,1.6f,z),.39f,6,.39f,0x9b4e37,0,p.yaw());
    add(p.point(45.5f,-.42f),10,1.24f,9,0x563b37,0,p.yaw());
    add(p.point(45.5f,6),17,3.4f,16,0x713c39,14,p.yaw()+.7854f);
    add(p.point(45.5f,4.28f),12,.34f,11,0xffad57,26,p.yaw());
   }
   if(free(p.point(-43,0),22)){
    if(r.next()<.33f){
     add(p.point(-43,5),26,11,22,0x73605a,1,p.yaw());
     add(p.point(-43,13),42,6,36,theme==1?0xcc7355:0x65463d,14,p.yaw()+.7854f);
    }else add(p.point(-43,2),34,12+23*r.next(),31,0x69776c,15,p.yaw());
   }
  }
 }
 void foliage(){
  int step=theme==0?22:12;
  for(int s=first;s<=last;s++){
   if(s%step)continue;
   auto p=station(float(s));
   for(int sign:{-1,1}){
    Rng r{WorldDetail::hash(s,sign,theme+1234)};
    float u=sign*(16.8f+1.8f*r.next()),h=5.2f+4*r.next();
    if((theme==1||theme==2)&&sign>0){
     if(!free(p.point(u,0),3.34f))continue;
     if(r.next()<.67f)add(p.point(u,-.74f),5.9f,1.2f+2*r.next(),4.51f,0x615e54,15,p.yaw());
     continue;
    }
    if(!free(p.point(u,0),4.36f))continue;
    if(theme==1){
     // Swept fronds droop over the boulevard.
     add(p.point(u,h*.5f-.31f),.39f,h+.64f,.38f,0x81543e,0,p.yaw());
     for(int j=0;j<7;j++){
      float a=j*.8976f+r.next()*.19f;
      P crown=p.point(u,h);
      P end{crown.x+3.94f*std::cos(a),h-.8f-r.next(),crown.z+3.94f*std::sin(a)};
      P l{(crown.x+end.x)*.5f+.52f*std::sin(a),h+.47f,(crown.z+end.z)*.5f-.52f*std::cos(a)};
      P right{l.x-1.04f*std::sin(a),l.y,l.z+1.04f*std::cos(a)};
      quad(crown,l,end,right,j%2?0x579051:0x346d42,15,true);
     }
    }else if(theme==2||theme==3){
     add(p.point(u,h*.21f-.36f),.61f,h*.53f,.61f,0x5d4438,0,p.yaw());
     add(p.point(u,h*.69f),6.4f,h*1.28f,6.8f,0x2d664d,13,p.yaw());
     add(p.point(u,h*1.13f),4.91f,h*.94f,5.18f,0x43805b,13,p.yaw());
    }else{
     add(p.point(u,h*.29f),.38f,h*.66f,.38f,0x674836,0,p.yaw());
     add(p.point(u,h*.79f),6.12f,h*.83f,5.67f,r.next()<.15f?0xc87777:0x44885e,15,p.yaw());
    }
   }
  }
 }
 void run(){
  ribbon();finish();streetlights();
  hills();
  if(theme==0)city();
  else if(theme==1||theme==2)coast();
  else{
   for(int s=first;s<=last;s++)if(s%56==0){
    auto p=station(float(s));
    Rng r{WorldDetail::hash(s,theme,330)};
    float u=46.f+r.next()*21,h=10+28*r.next();
    if(free(p.point(u,0),26)){
     add(p.point(u,h*.5f-.28f),26,h+.1f,32,0x497085,1,p.yaw());
     add(p.point(u,h+.26f),26.77f,1.24f,33.41f,0xcca16b,0,p.yaw());
     add(p.point(u,h+2.4f),12.7f,4.2f,15.34f,0x475661,0,p.yaw());
    }
   }
  }
  foliage();
  std::vector<V> solids;solids.reserve(pending);
  emit(objects,solids);
  out.insert(out.end(),solids.begin(),solids.end());
 }
};
}
inline void tourMesh(const Tour& t,int part,std::vector<V>& out,float& ox,float& oz,int theme){
 out.clear();ox=oz=0;
 if(!(t.length>0))return;
 float base=200.f*std::clamp(part,0,int(t.length/200.f));
 float angle;
 t.pose(base,0,ox,oz,angle);
 out.reserve(TourDetail::vertexLimit);
 TourDetail::Scene scenery(t,out,ox,oz,base,theme);
 scenery.run();
}
}

