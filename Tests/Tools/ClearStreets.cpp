// Presses the ground of Preview/assets/yuzhong.bin below the streets.
//
// Heights come from a coarse survey, streets from a map. Where a slope reached
// over the edge of a street, the hill was drawn above the road while the wheels
// kept to the road, and the car sank into the ground. Every such corner of the
// height grid is lowered just far enough. Run once after real_city.py:
//   g++ -std=c++17 -O2 -ISource/NeonDrive Tests/Tools/ClearStreets.cpp -o clear && ./clear
#include "RoadSim.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
using namespace ND;
int main(int argc,char** argv){
 const char* path=argc>1?argv[1]:"Preview/assets/yuzhong.bin";
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});f.close();
 auto& c=Real::city();if(!c.load(d.data(),d.size()))return 1;
 const auto original=c.heights;const size_t bytes=original.size()*sizeof(original[0]);constexpr size_t place=64;
 if(std::memcmp(d.data()+place,original.data(),bytes))return 2;
 const float unit=c.scale*Real::Tall,gap=.10f+(c.scale>.05f?.5f*unit:0.f);
 for(int pass=0;pass<41;pass++){
  // Every other pass gives back what a higher street nearby had lost, but never
  // more than there was. The last one presses down again.
  const bool back=pass&1;
  long wrong=0;float worst=0;
  for(size_t i=0;i<c.edges.size();i++){
   const auto& e=c.edges[i];if(e.tunnel())continue;
   for(int k=0;k+1<e.count;k++){
    const auto a=c.at(e,k),b=c.at(e,k+1);float rx,rz;c.across(e,k,rx,rz);
    const float len=std::hypot(b.x-a.x,b.z-a.z),w=e.width*.5f+Real::City::verge(e)+.2f;const int rows=std::max(1,int(len/2.5f));
    for(int m=0;m<=rows;m++)for(float s=-1;s<=1.01f;s+=.2f){
     const float t=float(m)/rows,x=a.x+t*(b.x-a.x)+rx*w*s,z=a.z+t*(b.z-a.z)+rz*w*s,y=a.y+t*(b.y-a.y),over=c.terrain(x,z)-(y-gap);
     // A hill that is much higher belongs to another level of the town.
     float move=over;
     if(back){if(e.bridge()||over>-.45f)continue;move=(over+.4f)*.6f;}
     else{if(over<=.01f||over>7.f)continue;wrong+=over>gap;worst=std::max(worst,over-gap);}
     const float u=sat((x-c.x0)/c.cell,0.f,c.nx-1.001f),v=sat((z-c.z0)/c.cell,0.f,c.nz-1.001f);const int p=int(u),q=int(v);const float g=u-p,h=v-q;
     // Weights of the triangle's corners, as in terrain().
     const float weight[4]={g>=h?1-g:1-h,g>=h?g-h:0,g>=h?0:h-g,g>=h?h:g};float sum=0;for(float n:weight)sum+=n*n;
     for(int n=0;n<4;n++)if(weight[n]>0){const size_t at=size_t(q+(n>>1))*c.nx+p+(n&1);auto& H=c.heights[at];H=int16_t(std::clamp(std::floor(H-move*weight[n]/sum/unit),-32000.f,float(original[at])));}
    }
   }
  }
  if(!back)std::printf("pass %d: %ld places too high, by up to %.2f m\n",pass,wrong,worst);
 }
 std::memcpy(d.data()+place,c.heights.data(),bytes);
 long changed=0;float most=0;for(size_t i=0;i<original.size();i++)if(original[i]!=c.heights[i]){changed++;most=std::max(most,(original[i]-c.heights[i])*unit);}
 std::printf("%ld of %zu heights lowered, by up to %.1f m\n",changed,original.size(),most);
 // Houses that still stand in a carriageway: lowered where the street runs over
 // their roof, taken away where it runs through their rooms.
 {
  int h[12];std::memcpy(h,d.data()+4,44);const size_t at=64+size_t(h[1])*h[2]*3+size_t(h[3])*12+size_t(h[4])*16+size_t(h[5])*4;
  std::vector<float> low(c.buildings.size(),1e9f);std::vector<int> hits(c.buildings.size());
  for(const auto& e:c.edges)for(int k=0;k+1<e.count;k++){
   const auto a=c.at(e,k),b=c.at(e,k+1);float rx,rz;c.across(e,k,rx,rz);
   for(float s:{-.8f,-.4f,0.f,.4f,.8f}){const float x=.5f*(a.x+b.x)+rx*s*e.width*.5f,z=.5f*(a.z+b.z)+rz*s*e.width*.5f,y=.5f*(a.y+b.y);
    for(int n:c.roofs[c.bucket(x,z)]){const auto& q=c.buildings[n];if(!q.style()&&q.base<y+3.5f&&q.top>y+.4f&&c.inside(q,x,z)){hits[n]++;low[n]=std::min(low[n],y);}}}}
  int gone=0,lower=0;
  for(size_t n=0;n<hits.size();n++)if(hits[n]){const auto& q=c.buildings[n];float top=(low[n]-1.7f)/Real::Tall;const float base=q.base/Real::Tall;if(top-std::max(base,q.front/Real::Tall)<3.f){top=base-1.f;gone++;}else lower++;std::memcpy(d.data()+at+n*28+16,&top,4);}
  std::printf("houses in the way: %d taken away, %d lowered\n",gone,lower);
 }
 std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(d.data()),std::streamsize(d.size()));
}
