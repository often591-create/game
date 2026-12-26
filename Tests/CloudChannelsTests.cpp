#include "../Preview/CloudChannels.h"
#include "../Preview/GpuTiming.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace ND;
int main(){
 constexpr size_t n=128*128*128;
 std::vector<uint8_t> source(n*4),g(n),rb(n*2);
 FILE* f=std::fopen("Preview/assets/clouds.bin","rb");
 assert(f&&std::fread(source.data(),1,source.size(),f)==source.size());
 std::fclose(f);
 splitCloudChannels(source.data(),n,g.data(),rb.data());
 for(size_t i=0;i<n;i++){
  assert(source[4*i+1]==g[i]);
  assert(source[4*i]==rb[2*i]&&source[4*i+2]==rb[2*i+1]);
 }
 auto packed=source;
 horizontalCloudSlices(packed.data(),128);
 splitCloudChannels(packed.data(),n,g.data(),rb.data());
 for(size_t z=0;z<128;z++)for(size_t y=0;y<128;y++)for(size_t x=0;x<128;x++){
  size_t i=(z*128+y)*128+x,j=(y*128+z)*128+x;
  for(int k=0;k<4;k++)assert(source[4*i+k]==packed[4*j+k]);
  assert(g[j]==source[4*i+1]&&rb[2*j]==source[4*i]&&rb[2*j+1]==source[4*i+2]);
 }
 horizontalCloudSlices(packed.data(),128);
 assert(source==packed);
 // A tiled driver can emit increasing timestamps while assigning almost
 // the entire scene to the very first interval.
 assert(!reliableDrawTimes(185.1357f,.0006f,.0005f,.0006f));
 assert(!reliableDrawTimes(36.3621f,.0007f,.0007f,.0007f));
 assert(!reliableDrawTimes(14,0,5,4));
 assert(!reliableDrawTimes(22,21.9f,.0005f,.0006f));
 assert(reliableDrawTimes(18.57f,4.1361f,9.6951f,4.6946f));
 SceneTimer t;
 for(int i=0;i<24;i++){
  assert(!t.split(false));
  assert(t.split(true)==(i%6==0));
  if(i%6==0)assert(t.reflectionTurn()==(i%12==6));
 }
 std::printf("All %zu voxels identical. GPU timestamp filtering and sample spacing passed.\n",n);
}
