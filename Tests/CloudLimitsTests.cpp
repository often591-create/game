// g++ -std=c++17 -O2 Tests/CloudLimitsTests.cpp -o Preview/build/CloudLimitsTests
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

static float smooth(float lo,float hi,float x){
 float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);
 return t*t*(3.f-2.f*t);
}
static int checked=0,early[4]{};
static void check(float shape,float g,float ripple,float alpha,float fine,float layer){
 float coarse=.099f*(1.f-g);
 float partial=coarse+.066f*(1.f-ripple)+.037f*(1.f-alpha);
 float erosion=partial+.072f*(.55f-fine);
 float original=shape<=0?0:smooth(0,.255f,shape-erosion+.051f)*layer;
 float optimized=original;
 if(shape>0){
  if(shape-coarse<-.084f){optimized=0;++early[0];}
  else if(shape-coarse>.347f){optimized=layer;++early[1];}
  else if(shape-partial<-.084f){optimized=0;++early[2];}
  else if(shape-partial>.244f){optimized=layer;++early[3];}
 }
 assert(original==optimized);
 ++checked;
}
int main(){
 // Include adjacent representable values on both sides of every new limit.
 // Test the worst remaining erosion at each end of the UNORM range.
 for(int i=0;i<256;++i){
  float g=i/255.f;
  for(float ripple:{0.f,1.f})for(float alpha:{0.f,1.f})for(float fine:{0.f,1.f}){
   float a=.099f*(1.f-g),b=a+.066f*(1.f-ripple)+.037f*(1.f-alpha);
   for(float x:{a-.084f,a+.347f,b-.084f,b+.244f}){
    for(float shape:{std::nextafter(x,-1.f),x,std::nextafter(x,1.f)})
     check(shape,g,ripple,alpha,fine,.867f);
   }
  }
 }
 // Trilinearly filtered channels can lie between the quantized texels.
 std::mt19937 gen(42814);
 auto sample=[&](){return float(gen()>>8)/16777215.f;};
 for(int i=0;i<300000;++i){
  float h=sample(),layer=smooth(0,.136f,h)*(1.f-smooth(.43f,1,h));
  float shape=.76f*sample()+.24f*sample()+.29f*sample()-.595f-.37f*(1.f-layer);
  check(shape,sample(),sample(),sample(),sample(),layer);
 }
 for(int n:early)assert(n>0);
 // Pad the theoretical [0,1] range for arithmetic at fb's bilinear edges.
 for(float a:{-.00001f,1.00001f})for(float b:{-.00001f,1.00001f}){
  float ridge=.013f+.07f*a+.029f*b;
  assert(.0105f<ridge-.002f&&.115f>ridge+.002f);
 }
 assert(smooth(.038f,.105f,.038f)==0&&smooth(.026f,.029f,.029f)==1);
 assert(smooth(640,862,862)==1);
 // A non-road opaque shadow masks both direct terms. The transmittance
 // lies above zero, so the same lit fragments still issue shadow rays.
 for(int i=0;i<=4096;++i){
  float cloud=std::exp(-3.26f*float(i)/1024.f);
  assert(cloud>0&&cloud<=1);
  for(float h:{0.f,1.e-24f,.002f,.51f,1.f})for(float direct:{0.f,1.f}){
   assert((h*cloud>0)==(h>0));
   assert(h*cloud*direct==h*direct*cloud);
  }
 }
 std::printf("%d density cases equivalent. Saturated exits %d/%d/%d/%d. Ridge, fog and shadow bounds passed.\n",
             checked,early[0],early[1],early[2],early[3]);
}
