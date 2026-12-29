#pragma once
// The whole real city at a glance: every hill, bridge and tower beyond the
// streamed tiles, down to the last ridge across the river. Uploaded once. Each
// 250 m cell is drawn only where no detailed tile stands, and rays that leave
// the streets find the same towers, so the river mirrors the lights.
#include "RealMesh.h"
namespace ND { namespace Real {
struct Skyline {
 static constexpr int CX=-4,CZ=1; // The cell all vertices are relative to.
 static constexpr int X0=-34,X1=26,Z0=-22,Z1=24;
 // One piece of a cell: its ground, or the towers of a quarter of it, with the
 // box around it in metres from the corner of the cell.
 struct Cell {int x,z;uint32_t first,count;float x0,y0,z0,x1,y1,z1;};
 std::vector<V> verts;std::vector<Cell> cells;uint32_t water=0;
 static float rough(int i,int j){uint32_t h=uint32_t(i*73856093)^uint32_t(j*19349663);h*=2654435761u;h^=h>>15;return float(h>>8&0xffff)/65535.f;}
 // Beyond the edge of the map its last metres go on, then turn into hills.
 static float ground(const City& c,float x,float z){
  const float ax=std::clamp(x,c.x0+1,c.X1()-1),az=std::clamp(z,c.z0+1,c.Z1()-1),out=std::hypot(x-ax,z-az);
  float y=c.terrain(ax,az);if(out<=0)return y;
  const float a=x*.0013f,b=z*.0013f;const int i=int(std::floor(a)),j=int(std::floor(b));float u=a-i,v=b-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
  const float hill=(rough(i,j)*(1-u)+rough(i+1,j)*u)*(1-v)+(rough(i,j+1)*(1-u)+rough(i+1,j+1)*u)*v;
  const bool river=c.covered(ax,az)==2&&y<0;const float bend=river?2600.f:800.f,t=sat(out/bend);
  return y+(22.f+210.f*hill*sat(out/2200.f)-y)*t*t*(3-2*t);
 }
 static void tower(Painter& p,float x,float z,float w,float l,float turn,float base,float front,float top,uint32_t rgb,uint32_t light){
  const float s=std::sin(turn),k=std::cos(turn),ny=(front+64.f)/1024.f;
  auto at=[&](int i,float y){const float a=(i==0||i==3?-w:w),b=(i<2?-l:l);return P3{x+a*k+b*s,y,z-a*s+b*k};};
  for(int i=0;i<4;i++){
   const P3 a=at(i,base),d=at((i+1)&3,base),e=at((i+1)&3,top),f=at(i,top);const float dx=d.x-a.x,dz=d.z-a.z,q=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=dz*q,nz=-dx*q;
   p.tri(a,f,e,rgb,35,nx,ny,nz);p.tri(a,e,d,rgb,35,nx,ny,nz);
   if(light){const float h=std::max(1.6f,(top-front)*.022f);p.quad({a.x+nx*.4f,top-h,a.z+nz*.4f},{a.x+nx*.4f,top,a.z+nz*.4f},{d.x+nx*.4f,top,d.z+nz*.4f},{d.x+nx*.4f,top-h,d.z+nz*.4f},light,3);}
  }
  const P3 a=at(0,top),b=at(1,top),c=at(2,top),d=at(3,top);p.tri(a,b,c,0x5d6064,0,0,1,0);p.tri(a,c,d,0x5d6064,0,0,1,0);
 }
 static uint32_t crown(uint32_t seed,float tall){
  constexpr uint32_t glow[]={0xffc36b,0xffe2b0,0xfff0d8,0xffb35a,0x6f9bff,0xff5a4a,0xc9f0ff};
  return tall>56.f&&(seed>>5&3)!=0?glow[(seed>>15)%7]:0;
 }
 void build(const City& c,size_t room){
  if(!verts.empty())return;
  // Tallest and broadest first; what does not fit was hidden behind them.
  struct Box {float x,z,w,l,turn,base,front,top,size;uint32_t rgb,seed;};std::map<int,std::vector<Box>> town;std::vector<Box> all;
  constexpr uint32_t dressed[]={0,0x9a5a2c,0x8d4a34,0x8a2f24,0x8fa3b0,0xb9b0a2,0xa0c4d8,0xa0c4d8};
  for(const auto& b:c.buildings){
   // The box around the longest wall.
   float best=0,s=0,k=1;for(int i=0;i<b.corners;i++){const auto& p=c.corners[b.corner+i];const auto& q=c.corners[b.corner+(i+1)%b.corners];const float dx=q[0]-p[0],dz=q[1]-p[1],l=std::hypot(dx,dz);if(l>best){best=l;k=dx/l;s=-dz/l;}}
   float a0=1e9f,a1=-1e9f,b0=1e9f,b1=-1e9f;for(int i=0;i<b.corners;i++){const auto& q=c.corners[b.corner+i];const float u=q[0]*k-q[1]*s,v=q[0]*s+q[1]*k;a0=std::min(a0,u);a1=std::max(a1,u);b0=std::min(b0,v);b1=std::max(b1,v);}
   const float u=.5f*(a0+a1),v=.5f*(b0+b1),w=.5f*(a1-a0),l=.5f*(b1-b0),tall=b.top-b.front;
   // An L or U shaped house fills only part of its box.
   float area=0;for(int i=0;i<b.corners;i++){const auto& p=c.corners[b.corner+i];const auto& q=c.corners[b.corner+(i+1)%b.corners];area+=p[0]*q[1]-q[0]*p[1];}
   const float fill=std::sqrt(sat(std::abs(area)*.5f/std::max(1.f,4*w*l)));
   all.push_back({u*k+v*s,-u*s+v*k,w*fill,l*fill,std::atan2(s,k),b.base,b.front,b.top,tall*std::sqrt(w*l),b.style()?dressed[b.style()]:facades[(b.seed>>9)%10],b.seed});
  }
  std::sort(all.begin(),all.end(),[](const Box& a,const Box& b){return a.size>b.size;});
  size_t spent=0;
  auto put=[&](const Box& b){const size_t n=30+(crown(b.seed,b.top-b.front)?24:0);if(spent+n>room*64/100)return false;spent+=n;town[(Stream::grid(b.z)+64)*256+Stream::grid(b.x)+64].push_back(b);return true;};
  for(const auto& b:all)if(!put(b))break;
  // The city does not end where our map does.
  for(int j=Z0;j<=Z1;j++)for(int i=X0;i<=X1;i++){
   const float mx=i*250.f+125,mz=j*250.f+125,ax=std::clamp(mx,c.x0,c.X1()),az=std::clamp(mz,c.z0,c.Z1()),out=std::hypot(mx-ax,mz-az);if(out<1.f||out>2000.f||rough(i*3,j*5)<.35f)continue;
   for(int n=0;n<3;n++){
    const float r=rough(i*7+n,j*13+n*3),q=rough(i*11+n*5,j*3+n),x=mx-90+180*r,z=mz-90+180*q,y=ground(c,x,z);if(y<9.f)continue;
    const uint32_t seed=uint32_t(r*65535)*2654435761u;const float tall=24.f+95.f*q*rough(n+i,j*5),w=9.f+9.f*rough(i+n*17,j);
    spent+=54;town[(j+64)*256+i+64].push_back({x,z,w,w*(.6f+r),3.f*q,y-6.f,y,y+tall,0,facades[(seed>>9)%10],seed});
   }
  }
  // Decks and piers of the great bridges, with their lights.
  std::map<int,std::vector<V>> decks;
  for(const auto& e:c.edges)if(e.bridge()&&!e.tunnel())for(int k=0;k+1<e.count;k+=6){
   const P3 a=c.at(e,k),b=c.at(e,std::min<int>(k+6,e.count-1));const float under=c.terrain(a.x,a.z);if(under>a.y-3.f)continue;
   const int i=Stream::grid(.5f*(a.x+b.x)),j=Stream::grid(.5f*(a.z+b.z));std::vector<V> deck;Painter p{deck,CX*250.f,CZ*250.f};
   p.bar(a,b,e.width*.5f+1,-DeckDepth,0,0x74777a);
   if(c.names[e.name].find("\xe5\xa4\xa7\xe6\xa1\xa5")!=std::string::npos){   const float dx=b.x-a.x,dz=b.z-a.z,l=(e.width*.5f+.9f)/std::max(1e-4f,std::hypot(dx,dz));
   for(float side:{-l,l})p.bar({a.x+dz*side,a.y,a.z-dx*side},{b.x+dz*side,b.y,b.z-dx*side},.2f,-.2f,.7f,0xffb648,3);}
   if(k%12==0)p.bar({a.x-2,under-3,a.z},{a.x+2,under-3,a.z},2,0,a.y-under+2,0x8a8c8b,0,true);
   auto& in=decks[(j+64)*256+i+64];in.insert(in.end(),deck.begin(),deck.end());
  }
  std::vector<V> river;
  for(int j=Z0;j<=Z1;j++)for(int i=X0;i<=X1;i++){
uint32_t begun=uint32_t(verts.size());
   auto close=[&]{
    if(verts.size()==begun)return;Cell q{i,j,begun,uint32_t(verts.size())-begun,1e9f,1e9f,1e9f,-1e9f,-1e9f,-1e9f};const float sx=(CX-i)*Stream::width,sz=(CZ-j)*Stream::width;
    for(size_t k=begun;k<verts.size();k++){const V& v=verts[k];q.x0=std::min(q.x0,v.x+sx);q.x1=std::max(q.x1,v.x+sx);q.y0=std::min(q.y0,v.y);q.y1=std::max(q.y1,v.y);q.z0=std::min(q.z0,v.z+sz);q.z1=std::max(q.z1,v.z+sz);}
    cells.push_back(q);begun=uint32_t(verts.size());
   };
   Painter p{verts,CX*Stream::width,CZ*Stream::width};
   const float ox=i*250.f,oz=j*250.f;const bool inside=ox>=c.x0-1&&oz>=c.z0-1&&ox+251>c.x0&&ox+249<=c.X1()+1&&oz+249<=c.Z1()+1;
   const int n=inside?2:1;const float w=250.f/n;float low=1e9f,high=-1e9f;
   auto h=[&](int a,int b){const float x=ox+a*w,z=oz+b*w;if(!inside)return ground(c,x,z);float y=1e9f;for(int u=-1;u<=1;u++)for(int v=-1;v<=1;v++)y=std::min(y,ground(c,x+u*45.f,z+v*45.f));return y;};
   float grid[6][6];for(int b=0;b<=n;b++)for(int a=0;a<=n;a++){grid[b][a]=h(a,b);low=std::min(low,grid[b][a]);high=std::max(high,grid[b][a]);}
   if(high>0)for(int b=0;b<n;b++)for(int a=0;a<n;a++){
    const float x=ox+a*w,z=oz+b*w;const P3 q[4]={{x,grid[b][a],z},{x,grid[b+1][a],z+w},{x+w,grid[b+1][a+1],z+w},{x+w,grid[b][a+1],z}};
    if(std::max({q[0].y,q[1].y,q[2].y,q[3].y})<0)continue;
    // Dense blocks look grey from afar, slopes green.
    const float slope=std::max({q[0].y,q[1].y,q[2].y,q[3].y})-std::min({q[0].y,q[1].y,q[2].y,q[3].y});const float g=inside?sat(.25f+slope*.03f):1.f;
    for(int k:{0,1,2,0,2,3})verts.push_back({q[k].x-p.ox,q[k].y,q[k].z-p.oz,0x5c5e60,g,0,0,36});
   }
   if(low<3.f){Painter r{river,p.ox,p.oz};const float y=-.03f;const P3 a{ox,y,oz},b{ox,y,oz+250},d{ox+250,y,oz+250},e{ox+250,y,oz};r.quad(a,b,d,e,0x3f6b62,12);}
   const auto t=town.find((j+64)*256+i+64);
   close();
   if(t!=town.end())for(int part=0;part<4;part++){
    for(const auto& b:t->second)if((b.x>ox+125)+2*(b.z>oz+125)==part)tower(p,b.x,b.z,b.w,b.l,b.turn,b.base,b.front,b.top,b.rgb,crown(b.seed,b.top-b.front));
    close();
   }
   const auto over=decks.find((j+64)*256+i+64);if(over!=decks.end())verts.insert(verts.end(),over->second.begin(),over->second.end());
   close();
  }
  water=uint32_t(verts.size());verts.insert(verts.end(),river.begin(),river.end());
 }
};
inline Skyline& skyline(){static Skyline s;return s;}
}}
