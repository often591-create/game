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
 // A tiled driver can emit increasing timestamps while assigning almost
 // the entire scene to the very first interval.
 assert(!reliableDrawTimes(185.1357f,.0006f,.0005f,.0006f));
 assert(!reliableDrawTimes(36.3621f,.0007f,.0007f,.0007f));
 assert(!reliableDrawTimes(14,0,5,4));
 assert(!reliableDrawTimes(22,21.9f,.0005f,.0006f));
 assert(reliableDrawTimes(18.57f,4.1361f,9.6951f,4.6946f));
 SceneTimer t;
 assert(!t.split(true));
 t.merged=true;
 for(int i=1;i<=24;i++){
  assert(!t.split(false));
  assert(t.split(true)==(i%4==0));
 }
 std::printf("All %zu voxels identical. GPU timestamp filtering and sample spacing passed.\n",n);
}
