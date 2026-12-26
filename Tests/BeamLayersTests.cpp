#include "BeamLayers.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <random>
#include <vector>
using namespace ND::BeamLayers;
int main(){
 std::vector<uint8_t> volume(side*side*side*4);
 std::vector<uint16_t> layers(texels);
 std::ifstream f("Preview/assets/clouds.bin",std::ios::binary);
 assert(f.read(reinterpret_cast<char*>(volume.data()),volume.size()));
 build(volume.data(),layers.data());
 std::mt19937 rng(20261225);
 std::uniform_real_distribution<float> coord(-5,5);
 float maxError=0;
 for(int i=0;i<200000;i++){
  int k=i%count;
  float h=levels[k], py=coord(rng);
  float x=coord(rng)*side-.5f,z=coord(rng)*side-.5f;
  float y=((py+(1.04f-py))*.1f+h*.179f)*side-.5f;
  int u=int(floor(x)),v=int(floor(y)),w=int(floor(z));
  float a=x-u,b=y-v,c=z-w,old=0,cached=0;
  for(int m=0;m<2;m++)for(int n=0;n<2;n++){
   int sx=(u+m+1024)%side,sz=(w+n+1024)%side;
   float weight=(m?a:1-a)*(n?c:1-c);
   old+=weight*((1-b)*value(volume.data(),sx,v,sz)+b*value(volume.data(),sx,v+1,sz));
   cached+=weight*layers[(k*side+sz)*side+sx]/65535.f;
  }
  float error=std::abs(old-cached);
  if(error>maxError)maxError=error;
 }
 assert(maxError<.000012f);
 printf("200000 wrapped fixed-plane samples: max absolute field error %.9f\n",maxError);
}
