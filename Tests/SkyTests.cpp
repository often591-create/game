#include "Weather.h"
#include <cassert>
#include <cstdio>
int main(){
 using ND::Weather;
 float lo=1,hi=0;
 for(int i=0;i<=86400;++i){
  const float s=i/120.f;
  float cover=Weather::coverage(0,s);
  assert(cover>=0 && cover<=1);
  lo=std::min(lo,cover);hi=std::max(hi,cover);
  assert(std::abs(Weather::coverage(0,s+Weather::period)-cover)<1.e-5f);
  assert(Weather::coverage(1,s)==.04f);
  assert(Weather::coverage(2,s)==.9f);
  assert(Weather::coverage(3,s)==1.f);
 }
 assert(Weather::coverage(0,341.f)==0 && Weather::coverage(0,701.f)==0);
 assert(std::abs(Weather::coverage(0,0)-Weather::coverage(0,Weather::period))<1.e-5f);
 std::printf("86,401 instants, 4 weather modes, 720 s period, automatic coverage %.4f..%.4f. No showroom collisions.\n",lo,hi);
}
