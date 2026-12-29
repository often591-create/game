#pragma once
#include <algorithm>
#include "DriveVertex.h"
#include "Stream.h"
#include "Bends.h"
#include "RealMesh.h"
namespace ND {

// Foliage, seeded by its position. Kind 9 is a broadleaf crown, kind 19 a
// conifer; both are drawn with material 9. A dark lobed core stops the eye and
// loose leaf clusters break up the outline. Normals follow the crown, not the
// single leaf, so light rolls over the tree as over one soft volume.
// Level 4 is for the trees one drives past: many small leaves over a dark heart.
static void foliage(const Box& b,std::vector<V>& out,int detail){
 uint32_t seed=uint32_t(int(b.x*37.f))*0x9e3779b1u^uint32_t(int(b.z*37.f))*0x85ebca6bu^b.rgb;
 auto next=[&]{seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return float(seed>>8)/16777216.f;};
 for(int i=0;i<4;i++)next();
 const float s=sinf(b.rot),c=cosf(b.rot),W=b.w*.5f,H=b.h*.5f,D=b.d*.5f;
 using P=std::array<float,3>;
 auto tone=[&](float k){
  auto part=[&](int shift){return uint32_t(std::clamp(float((b.rgb>>shift)&255)*k,0.f,255.f));};
  return part(16)<<16|part(8)<<8|part(0);
 };
 if(b.h<1.2f){
  // A clump of verge grass: single blades that lean away from the centre.
  const int blades=detail==2?42:detail>1?21:0;float cx=0,cz=0;
  for(int i=0;i<blades;i++){
   if(i%7==0){cx=(next()*2-1)*W;cz=(next()*2-1)*D;}
   const float a=(i%7+next()*.7f)*.8976f,x=cx+.09f*cosf(a),z=cz+.09f*sinf(a),h=b.h*(.55f+.55f*next());
   const float wide=.022f+.022f*next(),lean=h*(.25f+.45f*next()),ca=cosf(a),sa=sinf(a);
   const float X=b.x+x*c+z*s,Z=b.z+z*c-x*s,base=b.y-H;
   const uint32_t shade=tone(.72f+.60f*next());
   out.push_back({X-sa*wide,base,Z-ca*wide,shade,0,1,0,9});
   out.push_back({X+sa*wide,base,Z+ca*wide,shade,0,1,0,9});
   out.push_back({X+ca*lean,base+h,Z-sa*lean,shade,ca*.25f,.95f,-sa*.25f,9});
  }
  return;
 }
 // p: local position over the half extents. n: local normal before scaling.
 auto vertex=[&](P p,P n,uint32_t rgb){
  // Stay inside the planned box, so no branch hangs over a traffic lane.
  float x=std::clamp(p[0],-1.f,1.f)*W,z=std::clamp(p[2],-1.f,1.f)*D,nx=n[0]/W,ny=n[1]/H,nz=n[2]/D;
  const float l=1.f/std::max(1e-6f,sqrtf(nx*nx+ny*ny+nz*nz));
  nx*=l;ny*=l;nz*=l;
  out.push_back({b.x+x*c+z*s,b.y+p[1]*H,b.z+z*c-x*s,rgb,nx*c+nz*s,ny,nz*c-nx*s,9});
 };
 if(b.kind==19&&detail==4){
  // Tier over tier of single boughs: each a drooping blade with a raised rib.
  const float mean=std::cbrt(W*H*D);const int tiers=std::clamp(int(7.f+1.6f*mean),9,16);
  for(int t=0;t<tiers;t++){
   const float f=float(t)/tiers,low=-1.f+1.86f*f,reach=(1.f-.93f*f)*(.90f+.10f*next()),twist=next()*6.283f;const int sides=std::max(5,int(15.f*(1.f-.62f*f)));
   for(int i=0;i<sides;i++){
    const float a=twist+(i+.35f*(next()-.5f))*6.2831853f/sides,r=reach*(.80f+.20f*next()),wide=(.20f+.10f*next())*reach+.03f,droop=.10f+.09f*next();
    const float ca=cosf(a),sa=sinf(a);const uint32_t shade=tone(.62f+.34f*f+.30f*next());
    P root{0,low+.20f,0},tip{ca*r,low-droop+.10f,sa*r},left{ca*r*.55f-sa*wide,low+.02f,sa*r*.55f+ca*wide},right{ca*r*.55f+sa*wide,low+.02f,sa*r*.55f-ca*wide},rib{ca*r*.60f,low+.12f,sa*r*.60f};
    const P n{ca,.75f,sa},m{ca-sa*.6f,.7f,sa+ca*.6f},k{ca+sa*.6f,.7f,sa-ca*.6f};
    vertex(root,n,shade);vertex(left,m,shade);vertex(rib,n,shade);vertex(rib,n,shade);vertex(left,m,shade);vertex(tip,m,shade);
    vertex(root,n,shade);vertex(rib,n,shade);vertex(right,k,shade);vertex(rib,n,shade);vertex(tip,k,shade);vertex(right,k,shade);
   }
  }
  return;
 }
 if(b.kind==19){
  // Whorls of drooping branches, widest at the bottom.
  const int tiers=detail>1?5:2,sides=detail>1?9:6;
  for(int t=0;t<tiers;t++){
   const float low=-1.f+1.62f*t/tiers,high=std::min(1.f,low+(detail>1?.78f:1.2f));
   const float reach=(1.f-.80f*t/tiers)*(detail>1?1.f:.92f),twist=next()*6.283f;
   const uint32_t shade=tone(.74f+.10f*t+.12f*next());
   for(int i=0;i<sides;i++){
    auto rim=[&](int k){
     k%=sides;const float a=twist+k*6.2831853f/sides,r=reach*(k&1?.70f:1.f);
     return P{cosf(a)*r,low+(k&1?.10f:0.f),sinf(a)*r};
    };
    P a=rim(i),d=rim(i+1),top{0,high,0};
    vertex(top,{0,1,0},shade);vertex(d,{d[0],.55f,d[2]},shade);vertex(a,{a[0],.55f,a[2]},shade);
   }
  }
  return;
 }
 // Lobed core: a latitude ring mesh pushed in and out.
 const bool full=detail==2||detail==4,fine=detail==4;
 const int rings=full?4:2,sides=full?8:6;
 const float phase=next()*6.283f,size=fine?.52f:full?.80f:detail>1?.84f:.96f;
 auto core=[&](int i,int j){
  if(j<=0)return P{0,-size,0};
  if(j>=rings+1)return P{0,size,0};
  i%=sides;
  const float lat=-1.5707963f+3.1415927f*j/(rings+1),a=phase+(i+.5f*(j&1))*6.2831853f/sides;
  const float r=size*(1.f+.16f*sinf(a*3.f+j*2.1f+phase)+.09f*cosf(a*5.f-j*1.3f));
  return P{cosf(lat)*cosf(a)*r,sinf(lat)*r,cosf(lat)*sinf(a)*r};
 };
 const uint32_t inner=detail>1?tone(fine?.40f:full?.62f:.70f):b.rgb;
 for(int j=0;j<=rings;j++)for(int i=0;i<sides;i++){
  P q[4]={core(i,j),core(i+1,j),core(i+1,j+1),core(i,j+1)};
  if(j)for(int k:{0,2,1})vertex(q[k],q[k],inner);
  if(j<rings)for(int k:{0,3,2})vertex(q[k],q[k],inner);
 }
 if(detail<2)return;
 // Leaf clusters. Larger crowns get more of them, not bigger leaves.
 const float mean=std::cbrt(W*H*D);
 const int count=fine?std::clamp(int(130.f+96.f*mean),240,440):full?std::clamp(int(30.f+26.f*mean),44,150):48;
 const float leaf=fine?std::clamp(.41f/mean,.080f,.235f):full?std::clamp(.62f/mean,.13f,.44f):.27f;
 // Up close a crown is several clumps of its own size, not one ball.
 constexpr int Clumps=8;std::array<float,4> clump[Clumps]{};
 if(fine)for(int k=0;k<Clumps;k++){
  const float a=phase+k*2.39996f,o=k?.36f+.20f*next():0.f,R=k?.40f+.16f*next():.56f;
  clump[k]={cosf(a)*o,k?-.38f+.86f*float(k)/Clumps+.12f*next():.40f,sinf(a)*o,R};
 }
 for(int i=0;i<count;i++){
  // Golden-angle spiral, so the cover is even without a rejection test.
  const auto& own=clump[fine?i%Clumps:0];const int row=fine?i/Clumps:i,rows=fine?(count+Clumps-1)/Clumps:count;
  const float y=1.f-2.f*(row+.5f)/rows,a=(fine?row+own[3]*9.f:i)*2.39996f+phase,r=sqrtf(std::max(0.f,1.f-y*y));
  P dir{cosf(a)*r,y,sinf(a)*r};
  const float out1=fine?.70f+.30f*sqrtf(next()):.74f+.22f*next();
  // Two tangents, tilted so clusters overlap like shingles.
  P u{-dir[2],0,dir[0]};
  float l=sqrtf(u[0]*u[0]+u[2]*u[2]);if(l<.05f)u={1,0,0};else for(auto& k:u)k/=l;
  P w{dir[1]*u[2]-dir[2]*u[1],dir[2]*u[0]-dir[0]*u[2],dir[0]*u[1]-dir[1]*u[0]};
  const float turn=next()*6.283f,ct=cosf(turn),st=sinf(turn),lift=fine?1.1f*(next()-.62f):.35f*(next()-.3f); // Fine leaves hang.
  const float len=leaf*(.75f+.7f*next()),wide=len*(.55f+.3f*next());
  auto at=[&](float p1,float p2,float up){
   P q;for(int k=0;k<3;k++)q[k]=(fine?own[k]+dir[k]*own[3]*1.12f*(out1+up):dir[k]*(out1+up))+u[k]*(p1*ct-p2*st)+w[k]*(p1*st+p2*ct);
   return q;
  };
  const uint32_t shade=tone(fine?(.46f+.62f*(out1-.70f)/.30f)*(.84f+.32f*next())+.16f*dir[1]+.14f*own[1]+.10f*(own[3]-.48f):.78f+.50f*next()+.10f*dir[1]);
  P tip=at(len,0,lift*len),back=at(-len*.7f,0,-.2f*len),left=at(0,wide,.05f),right=at(0,-wide,.05f);
  P n{dir[0]+(fine?own[0]:0.f),dir[1]+.18f+(fine?own[1]*.7f:0.f),dir[2]+(fine?own[2]:0.f)};
  for(const auto& q:{tip,left,back,back,right,tip})vertex(q,n,shade);
 }
}
// A tree that has a closer level of detail: see Real::Level.
inline bool grown(const Box& b){return (b.kind==9||b.kind==19)&&b.h>2.f&&b.w<15.f&&b.d<15.f;}
static void level(const Box& b,std::vector<V>& out,int detail,uint32_t tag){
 for(int i=0;i<3;i++)out.push_back({b.x,b.y,b.z,0,0,1,0,9|tag|Real::Level::Foot});
 const size_t from=out.size();foliage(b,out,detail);for(size_t i=from;i<out.size();i++)out[i].kind|=tag;
}
static void emit(const Batch& batch,std::vector<V>& out,int detail=1,bool levels=false){
 out.clear();out.reserve(batch.size()*36+3);
 for(const Box& b:batch){
  if(levels&&grown(b)){level(b,out,detail,Real::Level::Mid);continue;}
  if(b.kind==9||b.kind==19){foliage(b,out,detail);continue;}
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
 if(Real::here(ref.rx,ref.rz)){Real::mesh(ref,out);return;}
 // The real city needs larger tiles. Here the budget stays what it was.
 constexpr int Room=36000;static_assert(Room<=Stream::tracedVerts);
 Batch b; b.reserve(Stream::boxes[ref.lod]);
 generateTile(b,ref.x,ref.z,ref.lod,ref.rx,ref.rz);
 for(auto& v:b)if((v.kind==2||v.kind==10||v.kind==11)&&WorldDetail::district(v.x,v.z,ref.rx,ref.rz)>=0)
  v.rgb=0x242f47;
 Bends::roads(b,ref.rx,ref.rz,ref.lod);
 for(auto& obj:b){obj.x-=ref.x*Stream::width;obj.z-=ref.z*Stream::width;}
 // The shader adds a continuous snow line, so skip the old cone caps.
 b.erase(std::remove_if(b.begin(),b.end(),[](const Box& o){return o.kind==13&&o.rgb==0xe7eef6;}),b.end());
 emit(b,out,ref.lod==0?2:1,ref.lod==0);
 // Dense woods keep every tree. Loose leaves are then spent on the trees
 // along the roads, which pass close to the camera.
 if(ref.lod==0&&out.size()>size_t(Room)){
  std::vector<V> part;
  // Level 3 is the light crown: a simple core under a few large sprays.
  struct Try {float reach;int near,far;};
  for(const Try t:{Try{60,2,3},Try{38,2,3},Try{24,2,3},Try{0,2,3},Try{45,3,1},Try{27,3,1},Try{0,3,1}}){
   out.clear();
   for(const auto& obj:b){
    const float edge=std::min({std::abs(obj.x),std::abs(obj.z),std::abs(Stream::width-obj.x),std::abs(Stream::width-obj.z)});
    emit({obj},part,edge<t.reach?t.near:t.far,true);
    out.insert(out.end(),part.begin(),part.end());
   }
   if(out.size()<=size_t(Room))break;
  }
 }
 // An unbounded number of seeds can form unusually dense combinations.
 // If required, preserve every road and object but use <=36 vertices each.
 if(out.size()>size_t(std::min(Stream::tileVerts(ref.lod),Stream::tracedVerts))){
  for(auto& obj:b){
   if(obj.kind==15||obj.kind==9||obj.kind==19)obj.kind=14;
   if(obj.kind==13&&obj.h>32&&obj.w>20)obj.kind=14;
  }
  emit(b,out);return;
 }
 if(ref.lod)return;
 // Drawn within 46 m only and never traced. Trees near the roads, which run
 // along the edges of a tile, come first.
 std::vector<std::pair<float,const Box*>> trees;
 for(const auto& o:b)if(grown(o))trees.push_back({std::min({std::abs(o.x),std::abs(o.z),std::abs(Stream::width-o.x),std::abs(Stream::width-o.z)}),&o});
 std::stable_sort(trees.begin(),trees.end(),[](const auto& a,const auto& c){return a.first<c.first;});
 std::vector<V> part;const size_t most=size_t(Stream::tileVerts(0));
 for(const auto& t:trees){part.clear();level(*t.second,part,4,Real::Level::Near);if(out.size()+part.size()>most)break;out.insert(out.end(),part.begin(),part.end());}
}
// Average the normals of touching faces unless they meet at a crease. Only
// bodywork and glass are rounded; lamps, tyres and trim plates stay crisp.
inline void roundOff(std::vector<V>& mesh,size_t first,size_t last,float crease=.60f){
 std::vector<uint32_t> order;order.reserve(last-first);
 for(size_t i=first;i<last;i++)if(mesh[i].kind==4||mesh[i].kind==5||mesh[i].kind==7)order.push_back(uint32_t(i));
 std::sort(order.begin(),order.end(),[&](uint32_t a,uint32_t b){return mesh[a].z<mesh[b].z||(mesh[a].z==mesh[b].z&&a<b);});
 std::vector<std::array<float,3>> smooth(order.size());
 for(size_t i=0;i<order.size();i++){
  const V& v=mesh[order[i]];float x=0,y=0,z=0;
  auto add=[&](size_t j){
   const V& o=mesh[order[j]];
   if(std::abs(o.z-v.z)>=.0004f)return false;
   if((o.kind==5)==(v.kind==5)&&std::abs(o.x-v.x)<.0004f&&std::abs(o.y-v.y)<.0004f&&
      v.nx*o.nx+v.ny*o.ny+v.nz*o.nz>=crease){x+=o.nx;y+=o.ny;z+=o.nz;}
   return true;
  };
  for(size_t j=i;j<order.size()&&add(j);j++){}
  for(size_t j=i;j-->0&&add(j);){}
  const float l=std::sqrt(x*x+y*y+z*z);
  smooth[i]=l>1e-4f?std::array<float,3>{x/l,y/l,z/l}:std::array<float,3>{v.nx,v.ny,v.nz};
 }
 for(size_t i=0;i<order.size();i++){auto& v=mesh[order[i]];v.nx=smooth[i][0];v.ny=smooth[i][1];v.nz=smooth[i][2];}
}
}
