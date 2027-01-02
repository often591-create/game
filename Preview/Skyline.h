#pragma once
// The real city at a glance: every hill, bridge and tower beyond the streamed
// tiles, out to the last ridge. Made around a middle that follows the car, and
// again when it has moved on by two kilometres. Each
// 250 m cell is drawn only where no detailed tile stands, and rays that leave
// the streets find the same towers, so the river mirrors the lights.
#include "RealMesh.h"
#include <mutex>
#include <unordered_map>
namespace ND { namespace Real {
struct Skyline {
 static constexpr int Reach=27; // Cells to every side of the middle.
 int CX=0,CZ=0; // The middle: the cell all vertices are relative to.
 // One piece of a cell: its ground, or the towers of a quarter of it, with the
 // box around it in metres from the corner of the cell.
 struct Cell {int x,z;uint32_t first,count;float x0,y0,z0,x1,y1,z1;bool air=false;int family=0;}; // air: only worth drawing from above the roofs. family: 0 land, 1 walls, 2 all else, each with a shader of its own.
 std::vector<V> verts;std::vector<Cell> cells;uint32_t water=0;
 // Everything as one shader after the other wants it: first all the land, then all
 // walls, then the rest, each in the order of the cells, and all water to the river.
 void sortOut(std::vector<V>& river){
  auto family=[](const V& v){const uint32_t k=v.kind&0xffu;return k==12?3:k==36||k==40?0:k==35?1:2;};
  std::vector<V> out;out.reserve(verts.size());std::vector<Cell> split;split.reserve(cells.size()*3/2);
  for(int f=0;f<3;f++)for(const auto& c:cells){
   Cell q{c.x,c.z,uint32_t(out.size()),0,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f,c.air,f};const float sx=(CX-c.x)*Stream::width,sz=(CZ-c.z)*Stream::width;
   for(uint32_t i=c.first;i<c.first+c.count;i+=3)if(family(verts[i])==f)for(uint32_t k=i;k<i+3;k++){
    const V& v=verts[k];out.push_back(v);q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
   q.count=uint32_t(out.size())-q.first;if(q.count)split.push_back(q);
  }
  for(size_t i=0;i+2<verts.size();i+=3)if(family(verts[i])==3)river.insert(river.end(),verts.begin()+std::ptrdiff_t(i),verts.begin()+std::ptrdiff_t(i)+3);
  verts.swap(out);cells.swap(split);
 }
 static void tower(Painter& p,float x,float z,float w,float l,float turn,float base,float front,float top,uint32_t rgb,uint32_t light,uint32_t roof=0x5d6064){
  const float s=std::sin(turn),k=std::cos(turn),ny=(front+64.f)/1024.f;
  auto at=[&](int i,float y){const float a=(i==0||i==3?-w:w),b=(i<2?-l:l);return P3{x+a*k+b*s,y,z-a*s+b*k};};
  for(int i=0;i<4;i++){
   const P3 a=at(i,base),d=at((i+1)&3,base),e=at((i+1)&3,top),f=at(i,top);const float dx=d.x-a.x,dz=d.z-a.z,q=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=dz*q,nz=-dx*q;
   p.tri(a,f,e,rgb,35,nx,ny,nz);p.tri(a,e,d,rgb,35,nx,ny,nz);
   if(light){const float h=std::max(1.6f,(top-front)*.022f);p.quad({a.x+nx*.4f,top-h,a.z+nz*.4f},{a.x+nx*.4f,top,a.z+nz*.4f},{d.x+nx*.4f,top,d.z+nz*.4f},{d.x+nx*.4f,top-h,d.z+nz*.4f},light,3);}
  }
  const P3 a=at(0,top),b=at(1,top),c=at(2,top),d=at(3,top);p.tri(a,b,c,roof,0,0,1,0);p.tri(a,c,d,roof,0,0,1,0);
 }
 static uint32_t crown(uint32_t seed,float tall){
  constexpr uint32_t glow[]={0xffc36b,0xffe2b0,0xfff0d8,0xffb35a,0x6f9bff,0xff5a4a,0xc9f0ff};
  return tall>56.f&&(seed>>5&3)!=0?glow[(seed>>15)%7]:0;
 }
 // The box each house is seen as from afar, made once for all middles.
 struct Box {float x,z,w,l,turn,base,front,top,size;uint32_t rgb,seed;int mark=0;int cost=0;};
 // A landmark from afar. The box is as wide as the first side of its outline, which runs to the front.
 static void seen(Painter& p,const Box& b){landmark(p,b.mark,b.x,b.z,b.turn+1.5707963f,b.l,b.w,b.front-.5f,b.top,2);}
 static const std::vector<Box>& boxes(const City& c){
  static std::mutex one;std::lock_guard<std::mutex> hold(one);static std::vector<Box> all;static uint32_t of=0;
  if(of==c.version&&!all.empty())return all;
  all.clear();all.reserve(c.buildings.size());of=c.version;
  constexpr uint32_t dressed[]={0,0x9a5a2c,0x8d4a34,0x8a2f24,0x8fa3b0,0xb9b0a2,0xa0c4d8,0xa0c4d8};
  for(const auto& b:c.buildings){
   // The box around the longest wall; a landmark faces along its first, as in Real::house.
   float best=0,s=0,k=1;for(int i=0;i<b.corners;i++){const auto& p=c.corners[b.corner+i];const auto& q=c.corners[b.corner+(i+1)%b.corners];const float dx=q[0]-p[0],dz=q[1]-p[1],l=std::hypot(dx,dz);if(l>best&&!(i&&c.landmark(b))){best=l;k=dx/l;s=-dz/l;}}
   float a0=1e9f,a1=-1e9f,b0=1e9f,b1=-1e9f;for(int i=0;i<b.corners;i++){const auto& q=c.corners[b.corner+i];const float u=q[0]*k-q[1]*s,v=q[0]*s+q[1]*k;a0=std::min(a0,u);a1=std::max(a1,u);b0=std::min(b0,v);b1=std::max(b1,v);}
   const float u=.5f*(a0+a1),v=.5f*(b0+b1),w=.5f*(a1-a0),l=.5f*(b1-b0),tall=b.top-b.front;
   // An L or U shaped house fills only part of its box.
   float area=0;for(int i=0;i<b.corners;i++){const auto& p=c.corners[b.corner+i];const auto& q=c.corners[b.corner+(i+1)%b.corners];area+=p[0]*q[1]-q[0]*p[1];}
   const float fill=std::sqrt(sat(std::abs(area)*.5f/std::max(1.f,4*w*l)));
   all.push_back({u*k+v*s,-u*s+v*k,w*fill,l*fill,std::atan2(s,k),b.base,b.front,b.top,tall*std::sqrt(w*l),b.style()?dressed[b.style()&7]:facades[(b.seed>>9)%10],b.seed,c.landmark(b)});
   if(auto& q_=all.back();q_.mark){q_.size*=50.f;std::vector<V> v;Painter p{v,0,0};seen(p,q_);q_.cost=int(v.size());} // Never left out.
  }
  return all;
 }
 static int key(int i,int j){return (j+512)*1024+i+512;}
 // A square of ground, its corners in the order of Painter::quad, cut along the
 // shore: wet above one half is water, lying flat, the rest is land. Never both
 // at one place, and the shore runs aslant instead of in steps.
 // Water given lower than Lying has no level of its own and stays on the ground.
 static constexpr float Lying=-1e8f;
 static void shore(std::vector<V>& land,std::vector<V>& sea,const V (&q)[4],const float (&wet)[4],const V& water){
  for(int t=0;t<2;t++){const int at[3]={0,t+1,t+2};
   for(int side=0;side<2;side++){ // 0: land, 1: water.
    V poly[5];int n=0;
    for(int i=0;i<3;i++){
     const V &a=q[at[i]],&b=q[at[(i+1)%3]];const float f=wet[at[i]]-.5f,g=wet[at[(i+1)%3]]-.5f;
     if((f>0)==(side==1))poly[n++]=a;
     if((f>0)!=(g>0)){const float k=f/(f-g);V m=a;m.x+=k*(b.x-a.x);m.y+=k*(b.y-a.y);m.z+=k*(b.z-a.z);m.nx+=k*(b.nx-a.nx);m.ny+=k*(b.ny-a.ny);m.nz+=k*(b.nz-a.nz);poly[n++]=m;}
    }
    for(int i=1;i+1<n;i++)for(int k:{0,i,i+1}){V v=poly[k];if(side){v=water;v.x=poly[k].x;v.z=poly[k].z;if(water.y<Lying)v.y=poly[k].y;}(side?sea:land).push_back(v);}
   }
  }
 }
 // The same, in n by n parts. wet(i,j) at their corners, i along x.
 template<class Wet> static void shores(std::vector<V>& land,std::vector<V>& sea,const V (&q)[4],const V& water,int n,Wet&& wet){
  auto mix_=[](const V& a,const V& b,float k){V m=a;m.x+=k*(b.x-a.x);m.y+=k*(b.y-a.y);m.z+=k*(b.z-a.z);m.nx+=k*(b.nx-a.nx);m.ny+=k*(b.ny-a.ny);m.nz+=k*(b.nz-a.nz);return m;};
  auto at=[&](int i,int j){return mix_(mix_(q[0],q[3],float(i)/n),mix_(q[1],q[2],float(i)/n),float(j)/n);};
  // Without a shore in it the square stays whole.
  int wets=0;for(int j=0;j<=n;j++)for(int i=0;i<=n;i++)wets+=wet(i,j)>.5f;
  if(wets==0||wets==(n+1)*(n+1)){const float all=wets?1.f:0.f,w[4]={all,all,all,all};shore(land,sea,q,w,water);return;}
  for(int j=0;j<n;j++)for(int i=0;i<n;i++){const V part[4]={at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j)};const float w[4]={wet(i,j),wet(i,j+1),wet(i+1,j+1),wet(i+1,j)};shore(land,sea,part,w,water);}
 }
 // The share of water in a square of w metres around a point: a shore drawn where
 // it passes one half runs smoothly, however coarse the squares.
 template<class Wet> static float share_(float x,float z,float w,Wet&& wet){int n=0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)n+=wet(x+i*w*.2f,z+j*w*.2f);return n*.04f;}
 // How much of a town lies around a point, 0 to 1. Past the edge of the map it
 // thins out, so that the map does not end in a straight line.
 static float town_(const City& c,float x,float z){
  const float ax=std::clamp(x,c.x0+200.f,c.X1()-200.f),az=std::clamp(z,c.z0+200.f,c.Z1()-200.f);
  const float left=sat(1.f-std::hypot(x-ax,z-az)/3500.f);if(left<=0)return 0;
  int busy=0;for(float u:{-190.f,0.f,190.f})for(float v:{-190.f,0.f,190.f})busy+=!c.outside(ax+u,az+v)&&!c.segs[c.bucket(ax+u,az+v)].empty();
  // What the city calls its paved heart is town from wall to wall.
  const float heart=sat((c.paved+1000.f-std::hypot(ax-c.heartX,az-c.heartZ))/1000.f);
  return std::max(heart,sat(busy/3.f))*left;
 }
 void build(const City& c,size_t room,int cx,int cz){
  verts.clear();cells.clear();water=0;CX=cx;CZ=cz;
  const int X0=cx-Reach,X1=cx+Reach,Z0=cz-Reach,Z1=cz+Reach;const float ex=(cx+.5f)*250.f,ez=(cz+.5f)*250.f;
  // The ground as one sees it from a distance: below every road near one, or the
  // road would sink into it. Where there is none a ridge keeps its full height.
  auto seenGround=[&](float x,float z){
   bool bare=true;for(int u=-1;u<=1&&bare;u++)for(int v=-1;v<=1&&bare;v++)bare=c.outside(x+u*60.f,z+v*60.f)||c.segs[c.bucket(x+u*60.f,z+v*60.f)].empty();
   if(bare)return c.beyond(x,z);
   float y=1e9f;for(int u=-1;u<=1;u++)for(int v=-1;v<=1;v++)y=std::min(y,c.beyond(x+u*45.f,z+v*45.f));return y;};
  auto within=[&](int i,int j){const float ox=i*250.f,oz=j*250.f;return ox>=c.x0-1&&oz>=c.z0-1&&ox+251>c.x0&&ox+249<=c.X1()+1&&oz+249<=c.Z1()+1;};
  // Steep country nearby is followed in steps of 62.5 m instead of 125.
  std::unordered_map<int,bool> rugged;
  auto steep=[&](int i,int j){
   if(std::max(std::abs(i-cx),std::abs(j-cz))>11||!within(i,j))return false;
   const auto had=rugged.find(key(i,j));if(had!=rugged.end())return had->second;
   float lo=1e9f,hi=-1e9f;for(int a=0;a<3;a++)for(int b=0;b<3;b++){const float y=c.beyond(i*250.f+a*125.f,j*250.f+b*125.f);lo=std::min(lo,y);hi=std::max(hi,y);}
   return rugged[key(i,j)]=hi-lo>28.f;};
  size_t rough_=0;for(int j=cz-11;j<=cz+11;j++)for(int i=cx-11;i<=cx+11;i++)rough_+=steep(i,j);
  // The largest as seen from here first; what does not fit was hidden behind them.
  std::map<int,std::vector<Box>> town;std::vector<Box> all;
  for(Box b:boxes(c)){
   const int i=Stream::grid(b.x),j=Stream::grid(b.z);if(i<X0||i>X1||j<Z0||j>Z1)continue;
   b.size/=1500.f+std::hypot(b.x-ex,b.z-ez);all.push_back(b);
  }
  std::sort(all.begin(),all.end(),[](const Box& a,const Box& b){return a.size>b.size;});
  // Room for ground and water first, then the bridges, then houses. What is
  // farthest is left out, so the whole never outgrows its buffer.
  size_t spent=0,decked=0;constexpr size_t Whole=Stream::maxRoad-3200,DeckRoom=64000;const size_t Land=size_t(2*Reach+1)*(2*Reach+1)*30+rough_*72;
  auto put=[&](const Box& b){const size_t n=b.mark?size_t(b.cost):30+(crown(b.seed,b.top-b.front)?24:0);if(spent+n>room*64/100)return false;spent+=n;town[key(Stream::grid(b.x),Stream::grid(b.z))].push_back(b);return true;};
  for(const auto& b:all)if(!put(b))break;
  // The city does not end where our map does.
  size_t fake=0;const size_t FakeRoom=std::min<size_t>(40000,Whole-Land-DeckRoom-spent);
  for(int j=Z0;j<=Z1;j++)for(int i=X0;i<=X1;i++){
   const float mx=i*250.f+125,mz=j*250.f+125,ax=std::clamp(mx,c.x0,c.X1()),az=std::clamp(mz,c.z0,c.Z1()),out=std::hypot(mx-ax,mz-az);if(out<1.f||out>2000.f||c.open||c.land&&c.land!=City::Winter||rough(i*3,j*5)<.35f)continue;
   for(int n=0;n<3;n++){
    const float r=rough(i*7+n,j*13+n*3),q=rough(i*11+n*5,j*3+n),x=mx-90+180*r,z=mz-90+180*q,y=c.beyond(x,z);if(y<9.f||std::hypot(x-ex,z-ez)<5600.f)continue; // Only where nobody gets before the next horizon.
    const uint32_t seed=uint32_t(r*65535)*2654435761u;const float tall=24.f+95.f*q*rough(n+i,j*5),w=9.f+9.f*rough(i+n*17,j);
    if(fake+54>FakeRoom)continue;fake+=54;town[key(i,j)].push_back({x,z,w,w*(.6f+r),3.f*q,y-6.f,y,y+tall,0,facades[(seed>>9)%10],seed});
   }
  }
  // Decks and piers of the great bridges, with their lights.
  std::map<int,std::vector<V>> decks;
  struct Span {float far;int edge,k;};std::vector<Span> spans;
  for(size_t n=0;n<c.edges.size();n++){const auto& e=c.edges[n];if(!e.bridge()||e.tunnel())continue;
   for(int k=0;k+1<e.count;k+=6){const P3& a=c.at(e,k);if(std::abs(a.x-ex)<(Reach+1)*250.f&&std::abs(a.z-ez)<(Reach+1)*250.f)spans.push_back({std::hypot(a.x-ex,a.z-ez)*(e.kind==0?.6f:1.f),int(n),k});}}
  std::sort(spans.begin(),spans.end(),[](const Span& a,const Span& b){return a.far<b.far;});
  for(const auto& span:spans){
   if(decked+600>DeckRoom)break;const auto& e=c.edges[span.edge];const int k=span.k;
   const P3 a=c.at(e,k),b=c.at(e,std::min<int>(k+6,e.count-1));const float under=c.terrain(a.x,a.z);if(under>a.y-3.f)continue;
   const int i=Stream::grid(.5f*(a.x+b.x)),j=Stream::grid(.5f*(a.z+b.z));if(i<X0||i>X1||j<Z0||j>Z1)continue;std::vector<V> deck;Painter p{deck,CX*250.f,CZ*250.f};
   p.bar(a,b,e.width*.5f+1,-DeckDepth,0,0x74777a);
   if(c.names[e.name].find("\xe5\xa4\xa7\xe6\xa1\xa5")!=std::string::npos||c.id&&(c.names[e.name].find("\xe6\xa9\x8b")!=std::string::npos||c.names[e.name].find("\xeb\x8c\x80\xea\xb5\x90")!=std::string::npos)){   const float dx=b.x-a.x,dz=b.z-a.z,l=(e.width*.5f+.9f)/std::max(1e-4f,std::hypot(dx,dz));
   for(float side:{-l,l})p.bar({a.x+dz*side,a.y,a.z-dx*side},{b.x+dz*side,b.y,b.z-dx*side},.2f,-.2f,.7f,0xffb648,3);}
   if(k%12==0)p.bar({a.x-2,under-3,a.z},{a.x+2,under-3,a.z},2,0,a.y-under+2,0x8a8c8b,0,true);
   decked+=deck.size();auto& in=decks[key(i,j)];in.insert(in.end(),deck.begin(),deck.end());
  }
  // The streets, as one sees them from afar: every one that carries traffic, as long
  // stretches that bend where it bends, cut where a cell ends, so that none has a gap
  // where the detailed tiles begin. What does not fit is the small ones that are farthest,
  // where they are thinner than a pixel; the great ones go on to the end of the map, and
  // beyond it straight on, until the real way is loaded. n: metres along, side, and 8 for what it is.
  struct Strip {V v[6];};std::map<int,std::vector<Strip>> ways[2];std::map<std::pair<int,int>,std::vector<Strip>> farWays; // [0]: also seen from the ground.
  {
   struct Way {float far;int edge,k,end;P3 a,b;float ax,az,bx,bz;};std::vector<Way> all_;const size_t WayRoom=std::min<size_t>(150000,Whole>Land+decked+spent+fake+44000?Whole-Land-decked-spent-fake-44000:0);
   auto weigh=[&](const P3& a,const P3& b,int kind){return std::hypot(.5f*(a.x+b.x)-ex,.5f*(a.z+b.z)-ez)*(kind<3?.13f:kind==3?.35f:1.f);};
   for(size_t n=0;n<c.edges.size();n++){const auto& e=c.edges[n];if(e.tunnel()||e.kind>4||e.count<2)continue;
    for(int k=0;k+1<e.count;){
     const P3 p=c.at(e,k);const float away=std::max(std::abs(p.x-ex),std::abs(p.z-ez)),loose=away>Reach*250.f?6.f:away>3000.f?3.f:1.2f;int m=k+1;
     for(;m+1<e.count;m++){const P3 q=c.at(e,m+1);const float vx=q.x-p.x,vz=q.z-p.z,l=std::max(1.f,std::hypot(vx,vz));if(l>400.f)break;bool ok=true;
      for(int o_=k+1;o_<=m&&ok;o_++){const P3 o=c.at(e,o_);const float t=((o.x-p.x)*vx+(o.z-p.z)*vz)/(l*l);ok=std::abs((o.x-p.x)*vz-(o.z-p.z)*vx)<loose*l&&std::abs(p.y+t*(q.y-p.y)-o.y)<.6f*loose;}
      if(!ok)break;}
     Way w{0,int(n),k,m,p,c.at(e,m),0,0,0,0};c.across(e,k,w.ax,w.az);c.across(e,m,w.bx,w.bz);w.far=weigh(w.a,w.b,e.kind);all_.push_back(w);k=m;}
    // At the edge of what is loaded.
    if(e.kind<3)for(int side=0;side<2;side++){
     const P3 p=c.at(e,side?e.count-1:0);if(p.x>c.x0+260&&p.x<c.X1()-260&&p.z>c.z0+260&&p.z<c.Z1()-260)continue;
     if(c.arms[c.ids[side?e.first+e.count-1:e.first]].size()>1)continue;
     int o=side?e.count-1:0;while(o+(side?-1:1)>=0&&o+(side?-1:1)<e.count&&std::hypot(c.at(e,o).x-p.x,c.at(e,o).z-p.z)<160.f)o+=side?-1:1;
     const P3 from=c.at(e,o);float ux=p.x-from.x,uz=p.z-from.z;const float l=std::hypot(ux,uz);if(l<20.f)continue;ux/=l;uz/=l;
     // Outwards only, and not into the sea.
     if(!c.outside(p.x+ux*700.f,p.z+uz*700.f))continue;P3 at=p;
     for(int q=1;q<=16;q++){P3 to{p.x+ux*500.f*q,0,p.z+uz*500.f*q};to.y=c.outside(to.x,to.z)?c.beyond(to.x,to.z):c.terrain(to.x,to.z);if(to.y<1.5f&&!c.open)break;
      Way w{0,int(n),0,0,at,to,uz,-ux,uz,-ux};w.far=weigh(at,to,e.kind);all_.push_back(w);at=to;}
    }}
   const size_t most=WayRoom/7;if(all_.size()>most){std::nth_element(all_.begin(),all_.begin()+std::ptrdiff_t(most),all_.end(),[](const Way& a,const Way& b){return a.far<b.far;});all_.resize(most);}
   size_t used=0;const float X=CX*250.f,Z=CZ*250.f;
   for(const auto& w:all_){const auto& e=c.edges[w.edge];const float h=e.width*.5f+1.5f,len=std::hypot(w.b.x-w.a.x,w.b.z-w.a.z),up=e.bridge()&&w.end?.3f:1.2f,code=8.02f+.1f*float(e.kind),run=float(w.k%64)*8.f;
    // Where it passes from one cell into the next.
    std::array<float,16> cut{0.f};int cuts=1;const bool near_=std::max(std::abs(.5f*(w.a.x+w.b.x)-ex),std::abs(.5f*(w.a.z+w.b.z)-ez))<Reach*250.f;
    if(near_)for(int axis=0;axis<2;axis++){const float u=axis?w.a.z:w.a.x,v=axis?w.b.z:w.b.x;if(std::abs(v-u)<.01f)continue;
     for(int g=Stream::grid(std::min(u,v))+1;g*250.f<std::max(u,v)&&cuts<14;g++){const float t=(g*250.f-u)/(v-u);if(t>.002f&&t<.998f)cut[size_t(cuts++)]=t;}}
    std::sort(cut.begin(),cut.begin()+cuts);cut[size_t(cuts)]=1.f;
    for(int q=0;q<cuts&&used+6<=WayRoom;q++){
     auto at=[&](float t,float s){const float nx=w.ax+t*(w.bx-w.ax),nz=w.az+t*(w.bz-w.az);return V{w.a.x+t*(w.b.x-w.a.x)+s*nx*h-X,w.a.y+t*(w.b.y-w.a.y)+up,w.a.z+t*(w.b.z-w.a.z)+s*nz*h-Z,0x34373b,run+t*len,s,code,40};};
     const float t0=cut[size_t(q)],t1=cut[size_t(q+1)];const V v[4]={at(t0,-1),at(t1,-1),at(t1,1),at(t0,1)};
     const float mx=w.a.x+.5f*(t0+t1)*(w.b.x-w.a.x),mz=w.a.z+.5f*(t0+t1)*(w.b.z-w.a.z);const int i=Stream::grid(mx),j=Stream::grid(mz);used+=6;
     const Strip strip{{v[0],v[1],v[2],v[0],v[2],v[3]}};
     if(i<X0||i>X1||j<Z0||j>Z1)farWays[{int(std::floor(i/16.f)),int(std::floor(j/16.f))}].push_back(strip);
     else ways[e.kind>3||std::max(std::abs(i-cx),std::abs(j-cz))>14].operator[](key(i,j)).push_back(strip);}
   }
  }
  std::vector<V> river;
  std::unordered_map<uint64_t,float> towns; // At the corners, each asked for by up to four squares.
  auto townAt=[&](float x,float z){
   const uint64_t k=uint64_t(uint32_t(std::lround(x*4)))<<32|uint32_t(std::lround(z*4));
   const auto found=towns.find(k);if(found!=towns.end())return found->second;
   return towns[k]=town_(c,x,z);
  };
  for(int j=Z0;j<=Z1;j++)for(int i=X0;i<=X1;i++){
   uint32_t begun=uint32_t(verts.size());
   auto close=[&]{
    if(verts.size()==begun)return;Cell q{i,j,begun,uint32_t(verts.size())-begun,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f};const float sx=(CX-i)*Stream::width,sz=(CZ-j)*Stream::width;
    for(size_t k=begun;k<verts.size();k++){const V& v=verts[k];q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
    cells.push_back(q);begun=uint32_t(verts.size());
   };
   Painter p{verts,CX*Stream::width,CZ*Stream::width};
   const float ox=i*250.f,oz=j*250.f;const bool inside=within(i,j);
   const int n=inside?steep(i,j)?4:2:1;const float w=250.f/n;float low=1e9f,high=-1e9f;
   auto h=[&](int a,int b){const float x=ox+a*w,z=oz+b*w;return inside?seenGround(x,z):c.beyond(x,z);};
   float grid[6][6];for(int b=0;b<=n;b++)for(int a=0;a<=n;a++)grid[b][a]=h(a,b);
   // Along a neighbour with wider squares the edge runs as straight as his, or there would be a gap.
   if(n==4)for(int k=1;k<4;k+=2){if(!steep(i,j-1))grid[0][k]=.5f*(grid[0][k-1]+grid[0][k+1]);if(!steep(i,j+1))grid[4][k]=.5f*(grid[4][k-1]+grid[4][k+1]);if(!steep(i-1,j))grid[k][0]=.5f*(grid[k-1][0]+grid[k+1][0]);if(!steep(i+1,j))grid[k][4]=.5f*(grid[k-1][4]+grid[k+1][4]);}
   for(int b=0;b<=n;b++)for(int a=0;a<=n;a++){low=std::min(low,grid[b][a]);high=std::max(high,grid[b][a]);}
   // Where a river or a lake lies in the cell, its shore is followed in steps of 62.5 m.
   bool waters=false;if(inside&&!c.open&&low<3.f&&verts.size()+river.size()<Whole*3/4) // Shores take room; never all of it.
    for(int b=0;b<=4&&!waters;b++)for(int a=0;a<=4&&!waters;a++)waters=c.covered(ox+a*62.5f,oz+b*62.5f)==2;
   auto wetHere=[&](float X,float Z){return c.open?c.watery(X,Z):c.covered(X,Z)==2&&c.terrain(X,Z)<3.f;};
   float part[5][5]={};const int parts=waters?4:c.open?n:0;if(parts)for(int b=0;b<=parts;b++)for(int a=0;a<=parts;a++)part[b][a]=share_(ox+a*250.f/parts,oz+b*250.f/parts,250.f/parts,wetHere)*(c.open?1.25f:1.f); // A narrow river is seen from afar too.
   if(high>0||waters)for(int b=0;b<n;b++)for(int a=0;a<n;a++){
    const float x=ox+a*w,z=oz+b*w;const P3 q[4]={{x,grid[b][a],z},{x,grid[b+1][a],z+w},{x+w,grid[b+1][a+1],z+w},{x+w,grid[b][a+1],z}};
    if(!waters&&std::max({q[0].y,q[1].y,q[2].y,q[3].y})<0)continue;
    // Dense blocks look grey from afar, slopes green.
    const float slope=std::max({q[0].y,q[1].y,q[2].y,q[3].y})-std::min({q[0].y,q[1].y,q[2].y,q[3].y});const float g=inside?sat(.25f+slope*.03f):1.f;
    // Open land carries its slope from corner to corner, so that it is not a chequerboard.
    // Its lakes and rivers are cut out below like any other's; until 1.83 they were missing in desert, steppe and high country.
    const bool wildHere=c.land&&(c.land!=City::Winter||!inside)&&(!inside||std::hypot(x-c.heartX,z-c.heartZ)>c.paved+400.f);
    {
     // In a city the same mixture of town and fields as the squares beyond.
     V v[4];for(int k=0;k<4;k++){if(wildHere){const auto s=c.lie(q[k].x,q[k].z,70.f);v[k]={q[k].x-p.ox,q[k].y,q[k].z-p.oz,0x5c5e60,s[0],s[1],c.ground_(q[k].y),40};continue;}
      v[k]={q[k].x-p.ox,q[k].y,q[k].z-p.oz,0x5c5e60,g,0,c.ground_(q[k].y),36};if(!c.land)v[k]={v[k].x,v[k].y,v[k].z,0x5c5e61,0,0,6.01f+.9f*townAt(q[k].x,q[k].z),40};}
     if(c.open){const float wet[4]={part[b][a],part[b+1][a],part[b+1][a+1],part[b][a+1]};shore(verts,verts,v,wet,V{0,2*Lying,0,0x3f6b62,0,1,0,12});}
     else if(!waters)for(int k:{0,1,2,0,2,3})verts.push_back(v[k]);
     else{
      const float y=-.03f;std::vector<V> one;Painter{one,p.ox,p.oz}.quad({ox,y,oz},{ox,y,oz+250},{ox+250,y,oz+250},{ox+250,y,oz},0x3f6b62,12);
      V u[4]={v[0],v[1],v[2],v[3]};for(auto& k:u)k.y=std::max(k.y,0.f);
      shores(verts,river,u,one[0],4/n,[&](int i,int j){return part[b*(4/n)+j][a*(4/n)+i];});
     }
    }
   }
   if(low<0.f&&!waters){Painter r{river,p.ox,p.oz};const float y=-.03f;const P3 a{ox,y,oz},b{ox,y,oz+250},d{ox+250,y,oz+250},e{ox+250,y,oz};r.quad(a,b,d,e,0x3f6b62,12);}
   const auto t=town.find(key(i,j));
   close();
   if(t!=town.end())for(int part=0;part<4;part++){
    for(const auto& b:t->second)if((b.x>ox+125)+2*(b.z>oz+125)==part)if(b.mark)seen(p,b);else tower(p,b.x,b.z,b.w,b.l,b.turn,b.base,b.front,b.top,b.rgb,crown(b.seed,b.top-b.front),c.land==City::Winter?0xbfc6cf:0x5d6064);
    close();
   }
   for(int high_=0;high_<2;high_++){const auto way=ways[high_].find(key(i,j));if(way==ways[high_].end())continue;for(const auto& q:way->second)verts.insert(verts.end(),q.v,q.v+6);close();cells.back().air=high_;}
   const auto over=decks.find(key(i,j));if(over!=decks.end())verts.insert(verts.end(),over->second.begin(),over->second.end());
   close();
  }
  // The great roads beyond the cells, in blocks of four kilometres.
  for(const auto& [at,strips]:farWays){
   const int i=at.first*16+8,j=at.second*16+8;const uint32_t begun=uint32_t(verts.size());for(const auto& q:strips)verts.insert(verts.end(),q.v,q.v+6);
   Cell q{i,j,begun,uint32_t(verts.size())-begun,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f,true};const float sx=(CX-i)*Stream::width,sz=(CZ-j)*Stream::width;
   for(size_t k=begun;k<verts.size();k++){const V& v=verts[k];q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
   cells.push_back(q);
  }
  // Where there are mountains one sees them from much further than the city:
  // squares of 500 m to the end of the map and somewhat beyond.
  // Without mountains the land still goes on to where the sky begins: city as
  // long as there are streets, then hills.
  {const bool wild=c.land&&c.land!=City::Winter;constexpr size_t Outer=12000; // Kept for the widest squares.
   constexpr float w=500.f,W=3000.f;const float x0=std::floor((c.x0-9000.f)/W)*W,x1=std::ceil((c.X1()+9000.f)/W)*W,z0=std::floor((c.z0-9000.f)/W)*W,z1=std::ceil((c.Z1()+9000.f)/W)*W;
   // Along the rim the heights run straight from one of the wide squares to the
   // next, so that no gap opens between the two.
   auto h=[&](float x,float z){
    const bool ex_=x<=x0||x>=x1,ez_=z<=z0||z>=z1;
    if(ex_==ez_)return c.beyond(x,z);
    const float t=(ex_?z:x)/W,k=std::floor(t),a=k*W,f=t-k;
    return (ex_?c.beyond(x,a):c.beyond(a,z))*(1-f)+(ex_?c.beyond(x,a+W):c.beyond(a+W,z))*f;
   };
   const V sea_{0,-.3f,0,wild?0x5c5e60u:0x5c5e61u,0,0,7.02f,40};
   auto ground=[&](Painter& p,float x,float y,float z){const auto s=c.lie(x,z,150.f);return V{x-p.ox,y,z-p.oz,wild?0x5c5e60u:0x5c5e61u,s[0],s[1],c.land?c.ground_(y+6.f):6.01f+.9f*townAt(x,z),40};};
   for(float bz=z0;bz<z1;bz+=w*8)for(float bx=x0;bx<x1;bx+=w*8){
    // Held by a cell no detailed tile ever stands on: far from the middle.
    const int i=Stream::grid(bx+w*4),j=Stream::grid(bz+w*4);const uint32_t begun=uint32_t(verts.size());Painter p{verts,CX*Stream::width,CZ*Stream::width};
    for(int b=0;b<8;b++)for(int a=0;a<8;a++){
     const float x=bx+a*w,z=bz+b*w;if(x>=x1||z>=z1)continue;
     // Not where the finer squares are.
     if(x>=X0*250.f-1&&x+w<=(X1+1)*250.f+1&&z>=Z0*250.f-1&&z+w<=(Z1+1)*250.f+1)continue;
     const P3 q[4]={{x,h(x,z),z},{x,h(x,z+w),z+w},{x+w,h(x+w,z+w),z+w},{x+w,h(x+w,z),z}};const float top_=std::max({q[0].y,q[1].y,q[2].y,q[3].y});
     if(c.open){ // Out in the world: water lies on the ground, at its height.
     if(verts.size()+river.size()+18+Outer>Whole)break;
     // Water lies flat; a square with streets in it is town.
     const float mx=x+w*.5f,mz=z+w*.5f;int busy=0;if(!wild&&!c.outside(mx,mz))for(float u:{-150.f,0.f,150.f})for(float v:{-150.f,0.f,150.f})busy+=!c.outside(mx+u,mz+v)&&!c.segs[c.bucket(mx+u,mz+v)].empty();
     V corner[4];float wet[4];
     for(int k=0;k<4;k++){const auto s=c.lie(q[k].x,q[k].z,150.f);wet[k]=1.2f*share_(q[k].x,q[k].z,w,[&](float X,float Z){return c.watery(X,Z);});
      corner[k]=V{q[k].x-p.ox,q[k].y-6.f,q[k].z-p.oz,wild?0x5c5e60u:0x5c5e61u,s[0],s[1],busy>1?6.02f+.1f*busy:c.land?c.ground_(q[k].y):5.02f,40};}
     V lake=sea_;lake.y=2*Lying;shore(verts,verts,corner,wet,lake);
     }else{
     if(verts.size()+river.size()+300+Outer>Whole)break;
     // Water lies flat, its shore followed where the map knows it.
     const bool mapped=x+w>c.x0&&x<c.X1()&&z+w>c.z0&&z<c.Z1();
     auto wet=[&](float X,float Z){return (c.outside(X,Z)?c.beyond(X,Z)<2.f:c.covered(X,Z)==2||c.terrain(X,Z)<0.f)?1.f:0.f;};
     float at[5][5];int wets=0;if(mapped)for(int u=0;u<5;u++)for(int v=0;v<5;v++)wets+=(at[v][u]=wet(x+u*125.f,z+v*125.f))>.5f;
     V corner[4];for(int k=0;k<4;k++)corner[k]=ground(p,q[k].x,q[k].y-6.f,q[k].z);
     V water_=sea_;
     if(mapped&&wets>0&&wets<25)shores(verts,verts,corner,water_,4,[&](int u,int v){return at[v][u];});
     else{
      float corners[4];for(int k=0;k<4;k++)corners[k]=mapped?wets?1.f:0.f:top_<2.f||q[k].y<2.f?1.f:0.f;
      shore(verts,verts,corner,corners,water_);
     }
     }
    }
    if(verts.size()==begun)continue;Cell q{i,j,begun,uint32_t(verts.size())-begun,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f};const float sx=(CX-i)*Stream::width,sz=(CZ-j)*Stream::width;
    for(size_t k=begun;k<verts.size();k++){const V& v=verts[k];q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
    q.air=!wild;cells.push_back(q);
   }
   // And out to where the air swallows it, for whoever flies ten kilometres up:
   // squares of 3 km, only drawn from above the roofs.
   {
    constexpr float Far=60000.f;const float mx=std::floor((c.x0+c.X1())*.5f/W)*W,mz=std::floor((c.z0+c.Z1())*.5f/W)*W;
    Painter p{verts,CX*Stream::width,CZ*Stream::width};
    for(float bz=mz-Far;bz<mz+Far;bz+=W*8)for(float bx=mx-Far;bx<mx+Far;bx+=W*8){
     const uint32_t begun=uint32_t(verts.size());
     for(float z=bz;z<bz+W*8&&z<mz+Far;z+=W)for(float x=bx;x<bx+W*8&&x<mx+Far;x+=W){
      if(x>=x0&&x<x1&&z>=z0&&z<z1)continue;
      if(verts.size()+river.size()+12>Whole)break;
      const P3 q[4]={{x,c.beyond(x,z),z},{x,c.beyond(x,z+W),z+W},{x+W,c.beyond(x+W,z+W),z+W},{x+W,c.beyond(x+W,z),z}};
      V corner[4];float wet[4];for(int k=0;k<4;k++){corner[k]=ground(p,q[k].x,q[k].y-6.f,q[k].z);wet[k]=q[k].y<2.f?1.f:0.f;}
      shore(verts,verts,corner,wet,sea_);
     }
     if(verts.size()==begun)continue;
     const int i=CX+100,j=CZ+100;Cell q{i,j,begun,uint32_t(verts.size())-begun,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f,true};const float sx=(CX-i)*Stream::width,sz=(CZ-j)*Stream::width;
     for(size_t k=begun;k<verts.size();k++){const V& v=verts[k];q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
     cells.push_back(q);
    }
   }
  }
  sortOut(river);
  water=uint32_t(verts.size());verts.insert(verts.end(),river.begin(),river.end());
 }
};
// The one on show, and the one a worker makes for the next middle.
inline Skyline& skyline(int which=0){static Skyline s[2];return s[which];}
}}
