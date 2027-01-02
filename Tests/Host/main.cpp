#define VK_USE_PLATFORM_ANDROID_KHR
#include <fstream>
#include <iterator>
#include <vulkan/vulkan.h>
#include <algorithm>
#include <chrono>
#include <map>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct FakeClock{using duration=std::chrono::nanoseconds;using rep=duration::rep;using period=duration::period;using time_point=std::chrono::time_point<FakeClock>;static constexpr bool is_steady=true;static inline long long t=1000000000;static time_point now(){return time_point(duration(t));}};
static VkResult hInst(const VkInstanceCreateInfo*c,const VkAllocationCallbacks*a,VkInstance*i){auto d=*c;const char*e[]={"VK_KHR_surface","VK_EXT_headless_surface"};d.enabledExtensionCount=2;d.ppEnabledExtensionNames=e;const char*l[]={"VK_LAYER_KHRONOS_validation"};if(getenv("VAL")){d.enabledLayerCount=1;d.ppEnabledLayerNames=l;}return vkCreateInstance(&d,a,i);}
static VkResult hSurf(VkInstance i,const VkAndroidSurfaceCreateInfoKHR*,const VkAllocationCallbacks*a,VkSurfaceKHR*s){auto f=(PFN_vkCreateHeadlessSurfaceEXT)vkGetInstanceProcAddr(i,"vkCreateHeadlessSurfaceEXT");VkHeadlessSurfaceCreateInfoEXT c{VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT};return f(i,&c,a,s);}
static VkResult hImg(VkDevice d,const VkImageCreateInfo*c,const VkAllocationCallbacks*a,VkImage*i){auto n=*c;if(n.usage&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)n.usage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT;return vkCreateImage(d,&n,a,i);}
static VkResult hSwap(VkDevice d,const VkSwapchainCreateInfoKHR*c,const VkAllocationCallbacks*a,VkSwapchainKHR*s){auto n=*c;n.imageUsage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT;return vkCreateSwapchainKHR(d,&n,a,s);}
static VkResult hPresent(VkQueue q,const VkPresentInfoKHR*p);
static struct{VkPipelineLayout l;VkShaderStageFlags f;uint32_t n;char d[256];}lastPush;
static void hPush(VkCommandBuffer c,VkPipelineLayout l,VkShaderStageFlags f,uint32_t o,uint32_t n,const void*p){if(!(f&VK_SHADER_STAGE_COMPUTE_BIT)){lastPush.l=l;lastPush.f=f;lastPush.n=n;memcpy(lastPush.d,p,n);}vkCmdPushConstants(c,l,f,o,n,p);}
static void hBind(VkCommandBuffer c,VkPipelineBindPoint b,VkPipeline p){vkCmdBindPipeline(c,b,p);if(b==VK_PIPELINE_BIND_POINT_GRAPHICS&&lastPush.n)vkCmdPushConstants(c,lastPush.l,lastPush.f,0,lastPush.n,lastPush.d);}
#define vkCmdPushConstants hPush
#define vkCmdBindPipeline hBind
#define vkCreateInstance hInst
#define vkCreateAndroidSurfaceKHR hSurf
#define vkCreateImage hImg
#define vkCreateSwapchainKHR hSwap
#define vkQueuePresentKHR hPresent
#include "renderer_cut.cpp"
#undef vkQueuePresentKHR
static Renderer*R;static std::vector<unsigned char> shot,sceneShot;static bool grab=false;
static void copyImg(VkImage im,VkImageLayout lay,uint32_t w,uint32_t h,std::vector<unsigned char>&out){
 Buf b=R->buffer(w*h*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,true);VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=R->pool;ca.commandBufferCount=1;VkCommandBuffer c;vkAllocateCommandBuffers(R->dev,&ca,&c);VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};vkBeginCommandBuffer(c,&bi);
 VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};m.srcQueueFamilyIndex=m.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;m.image=im;m.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};m.oldLayout=lay;m.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;m.srcAccessMask=VK_ACCESS_MEMORY_WRITE_BIT;m.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
 vkCmdPipelineBarrier(c,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&m);VkBufferImageCopy r{};r.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};r.imageExtent={w,h,1};vkCmdCopyImageToBuffer(c,im,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,b.b,1,&r);
 std::swap(m.oldLayout,m.newLayout);m.srcAccessMask=0;m.dstAccessMask=0;vkCmdPipelineBarrier(c,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,nullptr,0,nullptr,1,&m);vkEndCommandBuffer(c);
 VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};s.commandBufferCount=1;s.pCommandBuffers=&c;vkQueueSubmit(R->queue,1,&s,VK_NULL_HANDLE);vkQueueWaitIdle(R->queue);out.assign((unsigned char*)b.ptr,(unsigned char*)b.ptr+w*h*4);vkFreeCommandBuffers(R->dev,R->pool,1,&c);R->drop(b);}
static VkResult hPresent(VkQueue q,const VkPresentInfoKHR*p){if(grab){vkQueueWaitIdle(q);uint32_t n=0;vkGetSwapchainImagesKHR(R->dev,R->swap,&n,nullptr);std::vector<VkImage> im(n);vkGetSwapchainImagesKHR(R->dev,R->swap,&n,im.data());copyImg(im[*p->pImageIndices],VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,R->size.width,R->size.height,shot);copyImg(R->target[(R->frameNo-1)%2].im,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,R->internal.width,R->internal.height,sceneShot);if(getenv("FRAMEDUMP")){{FILE*o=fopen("/tmp/scene.raw","wb");fwrite(sceneShot.data(),1,sceneShot.size(),o);fclose(o);printf("size %u %u\n",R->internal.width,R->internal.height);}double m[4]{},f[4]{};for(size_t i=0;i<sceneShot.size();i++)m[i&3]+=sceneShot[i];for(size_t i=0;i<shot.size();i++)f[i&3]+=shot[i];printf("scene %.2f %.2f %.2f %.2f final %.2f %.2f %.2f image %u\n",m[0]*4/sceneShot.size(),m[1]*4/sceneShot.size(),m[2]*4/sceneShot.size(),m[3]*4/sceneShot.size(),f[0]*4/shot.size(),f[1]*4/shot.size(),f[2]*4/shot.size(),*p->pImageIndices);}}return vkQueuePresentKHR(q,p);}
static void save(std::string n,std::vector<unsigned char>&d,int w,int h){FILE*f=fopen(n.c_str(),"wb");fwrite(d.data(),1,d.size(),f);fclose(f);(void)w;(void)h;}
int main(int c,char**v){ // assets outprefix w h rt[0/1] extrakeys scenes...
 AAssetManager am{v[1]};ANativeWindow win{atoi(v[3]),atoi(v[4])};bool rt=atoi(v[5]);int extra=atoi(v[6]);
 // LEAVE=ms: the surface goes away that long after the start. How long until the renderer lets go?
 if(const char* v=getenv("LEAVE")){
  auto now=[]{return std::chrono::steady_clock::now();};auto since=[&](auto a){return std::chrono::duration<double,std::milli>(now()-a).count();};
  for(int go=0;go<2;go++){
   remove("/tmp/leave.bin");auto start=now(),left=start;std::thread away([&]{std::this_thread::sleep_for(std::chrono::milliseconds(atoi(v)));if(!go){left=now();leaving=true;}});
   auto* r=new Renderer;r->cachePath="/tmp/leave.bin";bool made=true;try{r->init(&win,&am,rt);}catch(const std::exception& e){made=false;printf("%s\n",e.what());}
   const double all=since(start);if(!made||go==1)delete r;away.join();if(!go)printf("let go after %.0f ms",since(left));else printf("; the whole start takes %.0f ms\n",all);leaving=false;
  }
  return 0;
 }
 R=new Renderer;
#ifdef SCALE
 if(getenv("RH"))R->renderHeight=atoi(getenv("RH"));
#endif
 try{R->init(&win,&am,rt);}catch(std::exception&e){printf("init fail %s\n",e.what());return 1;}
 if(getenv("REBUILD")){float st[tw_neondrive_Main_METRICS];const int K=1|(1<<24);
  for(long cmd:std::initializer_list<long>{0,(long)tw_neondrive_Main_DESTINATION,tw_neondrive_Main_DESTINATION+1,tw_neondrive_Main_DESTINATION+2,tw_neondrive_Main_DESTINATION+4,tw_neondrive_Main_DESTINATION+5,tw_neondrive_Main_CHONGQING+3,(long)tw_neondrive_Main_VISIT+5}){
   for(int i=0;i<40;i++){R->render(.1f,K,i?0:cmd,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}
   const float x=R->sim.x,z=R->sim.z;const long long rx=R->sim.regionX;static Renderer::Session keep;R->keep(keep);const bool ok=keep.valid;vkDeviceWaitIdle(R->dev);delete R;R=new Renderer;R->init(&win,&am,rt);R->resume(keep);
   for(int lost=0;lost<2;lost++){R->render(0,K,0,st,0,0,0,2.2f,1);R->keep(keep);vkDeviceWaitIdle(R->dev);delete R;R=new Renderer;R->init(&win,&am,rt);R->resume(keep);}
   for(int i=0;i<4;i++){R->render(0,K,0,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}
   printf("cmd %ld kept %d from %.1f %.1f (%lld) to %.1f %.1f (%lld)\n",cmd,ok,x,z,rx,R->sim.x,R->sim.z,(long long)R->sim.regionX);fflush(stdout);
  }return 0;}
 if(getenv("JOURNEY")){ // Start in the neon city, go to Chongqing, change the size: how long the longest frames take.
  float st[tw_neondrive_Main_METRICS];const int K=1<<24;auto frame=[&](int cmd,int keys){const auto t=std::chrono::steady_clock::now();R->render(0,keys,cmd,st,0,0,0,2.2f,1);FakeClock::t+=16666667;return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();};
  warming=true;for(int i=0;i<30;i++)frame(0,K|8);while(!mapRead)std::this_thread::sleep_for(std::chrono::milliseconds(50));printf("warm %d start %d foreseen %zu\n",int(warmDone),int(startDone),ND::Real::foreseen().tiles.size());warming=false;
  if(getenv("BLIND"))ND::Real::foreseen().tiles.clear();
  double steady=0;for(int i=0;i<6;i++)steady+=frame(0,K|1)/6;const double go=frame(tw_neondrive_Main_CHONGQING+R->known.spot,K|1);double worst=0,mean=0;for(int i=0;i<12;i++){const double t=frame(0,K|1);worst=std::max(worst,t);mean+=t/12;}
  printf("steady %.0f ms, the frame that travels %.0f, worst after it %.0f, mean there %.0f\n",steady,go,worst,mean);
  for(int h:{300,0,200,300}){const auto t=std::chrono::steady_clock::now();R->resizeScene(h);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();grab=true;const double f=frame(0,K|1);frame(0,K|1);printf("size %d: %.1f ms to change, next frame %.0f, now %ux%u\n",h,ms,f,R->internal.width,R->internal.height);save(std::string(v[2])+"_size"+std::to_string(h)+".final",shot,0,0);}
  vkDeviceWaitIdle(R->dev);delete R;return 0;}
 if(getenv("MODES")){float st[tw_neondrive_Main_METRICS];auto run=[&](const char*n,int cmd,int keys,int k){for(int i=0;i<k;i++){grab=i==k-1;R->render(.1f,keys,i?0:cmd,st,0,0,.6f,2.2f,1);FakeClock::t+=33333333;}save(std::string(v[2])+"_"+n+".final",shot,0,0);save(std::string(v[2])+"_"+n+".scene",sceneShot,0,0);};
  run("drive",tw_neondrive_Main_DESTINATION+4,1,3);run("rtoff",4,1,3);run("rton",4,1,3);run("garage",0,16|(13<<5),3);run("back",0,1,2);run("photo",0,8|(3<<9),3);run("photowide",0,8|(3<<9)|(1<<16),3);run("hood",0,1|(2<<9),3);run("panorama",0,1|(int)tw_neondrive_Main_PANORAMA,3);run("dawn",16,1,3);run("night",11,1,3);
  std::vector<float> xy;for(int i=0;i<40;i++){xy.push_back(i*60);xy.push_back(20*sinf(i*.3f));}R->loadRoute(xy,1);run("tour",0,1,4);run("race",tw_neondrive_Main_STAGE_START+1,1,4);
  // In and out of the real city by every door there is.
  auto city=[&](const char*n){run(n,tw_neondrive_Main_CHONGQING+1,1,3);printf("%s real=%d street=%.0f alt=%.1f\n",n,R->sim.real(),st[tw_neondrive_Main_STREET],st[tw_neondrive_Main_STREET+1]);};
  auto away=[&](const char*n,int cmd,int back){run(n,cmd,1,3);const bool out=R->sim.real();if(back)run(n,back,1,3);printf("%s inside=%d after=%d\n",n,out,R->sim.real());};
  city("city1");away("sprint",tw_neondrive_Main_RUN_SOLO,tw_neondrive_Main_RUN_BACK);city("city2");away("stage",tw_neondrive_Main_STAGE_START,tw_neondrive_Main_RUN_BACK);
  city("city3");away("visit",tw_neondrive_Main_VISIT+3,0);city("city4");away("power",tw_neondrive_Main_POWER_RUN,tw_neondrive_Main_POWER_END);
  city("city5");printf("event %d\n",R->startRace(1,1,0,0,19,0));away("event",0,0);R->endRace();away("left",0,0);
  city("city6");printf("route %d\n",R->loadRoute(xy,1));away("route",0,34);city("city7");away("mode",2,0);city("city8");away("bench",5,6);city("city9");away("garage2",0,0);away("dest",tw_neondrive_Main_DESTINATION,0);puts("modes done");delete R;return 0;}
 if(getenv("BENCH")){float st[tw_neondrive_Main_METRICS];int n=atoi(getenv("BENCH"));for(int k=0;k<=n;k++){grab=k==n;R->render(0,extra,k?0:5,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}save(std::string(v[2])+"_bench.final",shot,0,0);save(std::string(v[2])+"_bench.scene",sceneShot,0,0);printf("bench=%d z=%.1f\n",R->bench,R->sim.z);delete R;return 0;}
#ifdef tw_neondrive_Main_POWER_RUN
 if(getenv("POWER")){float st[tw_neondrive_Main_METRICS];auto run=[&](int n,int cmd,int keys){for(int i=0;i<n;i++){grab=i==n-1;R->render(0,keys,i?0:cmd,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}};
  run(20,tw_neondrive_Main_DESTINATION+2,1);const float x=R->sim.x,z=R->sim.z,hour=R->sim.hour;const int level=R->sim.trafficLevel;R->weather=2;
  run(atoi(getenv("POWER")),tw_neondrive_Main_POWER_RUN,1);save(std::string(v[2])+"_power.final",shot,0,0);save(std::string(v[2])+"_power.scene",sceneShot,0,0);
  printf("power on=%.0f z=%.1f speed=%.1f chain=%.0f x%.0f passes=%.0f\n",st[tw_neondrive_Main_POWERING],R->sim.z,R->sim.speed,st[tw_neondrive_Main_CHAIN],st[tw_neondrive_Main_CHAIN+1],st[tw_neondrive_Main_CHAIN+3]);
  run(1,tw_neondrive_Main_POWER_END,8);printf("restored %d weather %d on=%.0f\n",R->sim.x==x&&R->sim.z==z&&R->sim.trafficLevel==level&&std::abs(R->sim.hour-hour)<.01f,R->weather,st[tw_neondrive_Main_POWERING]);delete R;return 0;}
#endif
 if(getenv("CAR"))R->sim.model=atoi(getenv("CAR"));
 // Look at the running game from any camera: SEQ frames written one by one.
 if(getenv("SEQ")){float st[tw_neondrive_Main_METRICS];int d=0,h=-1,w=0;sscanf(v[7],"%d:%d:%d",&d,&h,&w);const int n=atoi(getenv("SEQ")),skip=getenv("SKIP")?atoi(getenv("SKIP")):0,every=getenv("EVERY")?atoi(getenv("EVERY")):1;
  const float yaw=getenv("YAW")?atof(getenv("YAW")):0,pitch=getenv("PITCH")?atof(getenv("PITCH")):0,zoom=getenv("ZOOM")?atof(getenv("ZOOM")):1,steer=getenv("STEER")?atof(getenv("STEER")):0;
  // TOWN=<folder with city.bin, rail.bin, places.txt>: a fetched city. With
  // SWITCH=1 the trip starts in Chongqing, as it does on a phone.
  // WORLD=<folder of tiles>,<lon>,<lat>: the world made from map tiles.
  if(const char* q=getenv("WORLD")){
   char dir[512];double lon=0,lat=0;if(sscanf(q,"%511[^,],%lf,%lf",dir,&lon,&lat)==3){ND::world().begin(dir,lon,lat);Renderer::townWanted=Renderer::WorldTown;Renderer::worldFresh=true;}
  }
  if(const char* town=getenv("TOWN")){
   if(getenv("SWITCH"))for(int i=0;i<4;i++){R->render(0,extra,i?0:tw_neondrive_Main_CHONGQING,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}
   auto read=[&](const char* name){std::ifstream f(std::string(town)+"/"+name,std::ios::binary);return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});};
   auto pack=std::make_unique<Renderer::Pack>();pack->id=getenv("TOWNID")?atoi(getenv("TOWNID")):1;pack->city=read("city.bin");pack->rail=read("rail.bin");
   std::ifstream f(std::string(town)+"/places.txt");std::string line;while(std::getline(f,line)){std::vector<std::string> v(1);for(char q:line)if(q=='\t')v.emplace_back();else v.back()+=q;if(v.size()>6)for(int i=2;i<7;i++)pack->places.push_back(float(atof(v[i].c_str())));}
   Renderer::pack=std::move(pack);Renderer::townWanted=getenv("TOWNID")?atoi(getenv("TOWNID")):1;
  }
  R->render(0,extra,d==6?tw_neondrive_Main_CHONGQING+(getenv("PLACE")?atoi(getenv("PLACE")):0):tw_neondrive_Main_DESTINATION+d,st,0,0,0,2.2f,1);if(h>=0)R->render(0,extra,10+h,st,0,0,0,2.2f,1);R->weather=w;R->wetness.settle(w,R->skyTime,ND::TrafficClock::daylight(R->sim.hour));
  // CROSS=<folder of tiles>,<ahead 0|1>: drive out of Chongqing's west edge into the
  // world, as Main.watchWorld does it: how long the longest frames take, and where the car comes out.
  if(const char* q=getenv("CROSS")){char dir[512];int ahead=1;if(sscanf(q,"%511[^,],%d",dir,&ahead)<1)return 2;auto& g=R->sim;
   auto lonOf=[&](float x){return 106.5772+x/ND::Real::Wide/(111320*std::cos(29.5575*.0174532925));};auto latOf=[&](float z){return 29.5575+z/ND::Real::Wide/110860.;};
   auto run=[&](int n,int cmd,const char* what){double most=0;int at=0;for(int i=0;i<n;i++){const auto t=std::chrono::steady_clock::now();R->render(0,extra,i?0:cmd,st,0,0,0,2.2f,1);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();if(ms>most){most=ms;at=i;}FakeClock::t+=33333333;}
    printf("%s: longest frame %.0f ms (number %d), city %d, x %.0f z %.0f alt %.1f u %.1f\n",what,most,at,ND::Real::city().id,g.x,g.z,g.alt,g.body.u);fflush(stdout);};
   run(10,0,"inside");g.x=float(g.sx=-11700*ND::Real::Wide);g.z=float(g.sz=-6300*ND::Real::Wide);g.heading=g.angle=g.track=-1.5708f;g.loose=true;g.alt=400;g.airborne=g.gliding=true;g.wing=1;g.body.u=80;
   if(ahead){const auto t=std::chrono::steady_clock::now();ND::world().prime(dir,lonOf(g.x)-.006,latOf(g.z));run(20,0,"while it is built");for(;;){std::lock_guard<std::mutex> hold(ND::world().primeLock);if(ND::world().primed.wait_for(std::chrono::milliseconds(50))==std::future_status::ready)break;}
    printf("built in %.1f s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count());}
   const double lo=lonOf(g.x),la=latOf(g.z);ND::world().begin(dir,lo,la);Renderer::townWanted=Renderer::WorldTown;Renderer::worldFresh=true;{std::lock_guard<std::mutex> hold(Renderer::hopLock);Renderer::hopping=Renderer::hopCarry=true;Renderer::hopX=Renderer::hopZ=0;}
   run(1,tw_neondrive_Main_CHONGQING,"crossing");const ND::Atlas::Frame f{ND::Real::city().originLon,ND::Real::city().originLat};
   printf("off by %.1f m east, %.1f m north\n",(f.lonAt(g.x/ND::Real::Wide)-lo)*111320*.87,(f.latAt(g.z/ND::Real::Wide)-la)*110860);run(30,0,"after");save(std::string(v[2])+"_cross.final",shot,0,0);return 0;}
  // HOMEWARD=<frames>: from there over to Chongqing, every place in turn, as the map page does it.
  if(getenv("HOMEWARD")){const int f=atoi(getenv("HOMEWARD"));try{for(int i=0;i<f;i++){R->render(0,extra,0,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}printf("away: city %d\n",ND::Real::city().id);
    for(int q=0;q<4;q++){Renderer::townWanted=0;for(int i=0;i<f;i++){R->render(0,extra,i?0:tw_neondrive_Main_CHONGQING+q,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}printf("place %d fine at %.0f %.0f, city %d, far %zu\n",q,R->sim.x,R->sim.z,ND::Real::city().id,ND::Real::skyline().verts.size());fflush(stdout);}
   }catch(const std::exception& e){printf("STOPPED: %s\n",e.what());fflush(stdout);std::_Exit(3);}return 0;}
  if(getenv("SOAK"))R->wetness.soak=atof(getenv("SOAK"));if(getenv("FILL"))R->wetness.fill=atof(getenv("FILL"));
  if(getenv("CLOCK"))R->peopleClock=atof(getenv("CLOCK"));
  const long long tick=getenv("TICK")?atoll(getenv("TICK")):16666667;
  // SCRIPT=frames:steer:keys,... drives by a list, the last entry holds.
  struct Hold{int n;float s;int k;};std::vector<Hold> script;
  if(getenv("SCRIPT"))for(const char*p=getenv("SCRIPT");p&&*p;p=strchr(p,',')?strchr(p,',')+1:nullptr){Hold h{};if(sscanf(p,"%d:%f:%d",&h.n,&h.s,&h.k)==3)script.push_back(h);}
  if(getenv("RACE")){int k=0,n=1,c=0,t=0;sscanf(getenv("RACE"),"%d:%d:%d:%d",&k,&n,&c,&t);printf("race %d\n",R->startRace(k,n,c,t,h>=0?h:19,w));if(getenv("SOAK"))R->wetness.soak=atof(getenv("SOAK"));}
  if(getenv("DRESS")){unsigned a=0,b=0;sscanf(getenv("DRESS"),"%x:%x",&a,&b);R->paint=a;R->underglow=b;}
  if(getenv("RUBBER"))R->rubber.load(getenv("RUBBER"));
  size_t at=0;int used=0;float steerNow=steer;int keysNow=extra;
  for(int i=0;i<skip+n*every;i++){const int k=i-skip;
   if(!script.empty()){while(at+1<script.size()&&used>=script[at].n){used=0;at++;}used++;steerNow=script[at].s;keysNow=extra|script[at].k;}
   if(getenv("RACE")&&R->race.active()&&R->race.routed()){ // follow the way by itself
    auto&g=R->sim;auto&q=R->race;auto a=q.pose(std::min(q.length,q.progress+8+g.speed*.45f),3.f);const float e2=ND::rad(std::atan2(a.x-g.x,a.z-g.z)-g.angle);steerNow=ND::sat(e2*2.4f,-1.f,1.f);
    float lim=1e9f;for(float d2=0;d2<120;d2+=6){auto b=q.pose(q.progress+d2,3.f);if(b.bend){lim=std::sqrt(225+22*std::max(0.f,d2-8));break;}}
    keysNow=extra|(g.speed>lim+1?2:g.speed>lim?0:1);}grab=k>=0&&k%every==0;FakeClock::t+=tick;
   if(getenv("PILE")){auto&g=R->sim;for(auto&e:g.cars)if(e.type==0&&std::hypot(e.x-g.x,e.z-g.z)<80&&e.marked<3){for(int q=0;q<3;q++)g.mark(e,e.x,e.z,std::sin(q*2.1f),std::cos(q*2.1f),15,ND::Thing{});if(i%3==0)g.ruin(e,0,0,1);}if(i%9==0)for(int q=0;q<6;q++)g.blast(g.x+q*3-9,g.alt+1,g.z+15,1.5f);}
   if(getenv("HOLES")&&i==5){auto&g=R->sim;auto&e=g.cars[0];g.armed=false;for(auto&q:g.cars)if(&q!=&e&&q.type==0&&std::hypot(q.x-g.x,q.z-g.z)<40)q.type=3;e=ND::Entity{};e.type=0;e.edge=0;e.dir=g.angle;const float s=std::sin(g.angle),c=std::cos(g.angle);e.x=g.x+s*7+c*2;e.z=g.z+c*7-s*2;e.y=g.alt;e.wreck=9;e.home=e.dir;for(int q=0;q<11;q++)g.pierce(e,g.x,g.alt+1,g.z);}
   if(getenv("AT")&&i==4){float a,b;sscanf(getenv("AT"),"%f,%f",&a,&b);R->sim.teleport(a,b,0);R->sim.loose=true;}
   if(getenv("PUT")&&i==6){float a,b,d=0,v=0,y=-1e9f;sscanf(getenv("PUT"),"%f,%f,%f,%f,%f",&a,&b,&d,&v,&y);auto&g=R->sim;g.sx=a;g.sz=b;g.x=a;g.z=b;g.heading=g.angle=d;g.body.u=g.speed=v;g.loose=true;if(y<-1e8f&&g.real())y=ND::Real::city().ground(a,b,g.alt+1.f).y;if(y>-1e8f){g.alt=y;g.fall=0;g.airborne=false;}}
   // HIGH=metres: fly there, for looking down from a height.
   if(getenv("HIGH")&&i>6){auto&g=R->sim;g.alt=atof(getenv("HIGH"));g.fall=0;g.airborne=true;}
   // DASH=metres: as far along in every frame, faster than anything drives. Turns round at the edge of 6 km.
   if(getenv("DASH")&&i>30){static float way=atof(getenv("DASH"));auto&g=R->sim;g.sx+=way;g.x=float(g.sx);if(std::abs(g.x)>6000&&g.x*way>0)way=-way;}
   if(getenv("ALT")&&i%10==0)printf("i %d alt %.2f sink %.2f air %d wet %d u %.1f\n",i,R->sim.alt,R->sim.sinking,R->sim.airborne,R->sim.soaked,R->sim.body.u);
   if(getenv("WALL")&&i==8){auto&g=R->sim;float v=20,away=12;sscanf(getenv("WALL"),"%f,%f",&v,&away);ND::Game::Face best;float far=1e9f;for(int k=0;k<120;k++){ND::Game::Face q;const float a=k*.05236f,d=g.reachTo(g.x,(g.real()?g.alt:0.f)+1.2f,g.z,std::sin(a),std::cos(a),120.f,&q);if(q.any&&q.high>(g.real()?g.alt:0.f)+3&&q.left+q.right>5&&d>5&&d<far){far=d;best=q;}}
    if(best.any){const float s=(best.right-best.left)*.5f*.6f;g.x=float(g.sx=best.x+best.nz*s+best.nx*away);g.z=float(g.sz=best.z-best.nx*s+best.nz*away);g.heading=g.angle=std::atan2(-best.nx,-best.nz);if(g.real())g.alt=ND::Real::city().ground(g.x,g.z,g.alt,8).y;g.body.u=v;g.body.w=g.body.r=0;g.speed=v;g.loose=true;printf("wall %.1f m, face %.1f+%.1f high %.1f\n",far,best.left,best.right,best.high);}else puts("no wall");}
   if(getenv("WALL")&&i==70&&R->sim.broke){auto&g=R->sim;const auto&b=g.breaches[0];const float o=getenv("BACK")?atof(getenv("BACK")):6.f,p=2.9f;g.x=float(g.sx=b.x+b.nx*o+b.nz*p);g.z=float(g.sz=b.z+b.nz*o-b.nx*p);g.body.u=g.body.w=g.body.r=0;g.heading=g.angle=std::atan2(-b.nx,-b.nz);printf("hole at %.1f %.1f %.1f floor %.1f n %.2f %.2f\n",b.x,b.y,b.z,b.floor,b.nx,b.nz);}
   if(getenv("WALL")&&i%4==0){int n=0;for(auto&b:R->sim.breaches)if(b.age<1e3f&&b.w>0){n++;if(i%20==0)printf("breach w %.2f h %.2f\n",b.w,b.h);}printf("i %d u %.1f health %.0f broke %d\n",i,R->sim.body.u,R->sim.health,R->sim.broke);}
   if(getenv("RAM")&&i==8){auto&g=R->sim;const ND::Game::Stand*best=nullptr;float far=1e9f;for(auto&t:R->toppled.stands)if(t.tree==(getenv("RAM")[0]=='t')){const float X=t.x-g.x,Z=t.z-g.z,on=X*std::sin(g.angle)+Z*std::cos(g.angle),d=std::hypot(X,Z);if(on>8&&d<far&&t.size<8){far=d;best=&t;}}if(best){const float a=g.angle,x=best->x-std::sin(a)*13,z=best->z-std::cos(a)*13;g.sx=x;g.sz=z;g.x=x;g.z=z;g.alt=best->y;g.body.u=g.speed=19;}}
   if(getenv("HITS")&&i==5){auto&g=R->sim;g.fragile=true;int k=0;float a,v,m,w,y,t;const char*p=getenv("HITS");while(sscanf(p,"%f,%f,%f,%f,%f,%f",&a,&v,&m,&w,&y,&t)==6){g.dent(std::sin(g.angle+a),std::cos(g.angle+a),v,ND::Thing{m,w,y,t},g.x,g.z);for(int q=0;q<std::min(g.dented,10);q++)printf("dent %d deep %.2f wide %.2f\n",q,g.dents[q].deep,g.dents[q].wide);p=strchr(p,' ');if(!p)break;p++;}(void)k;}
   if(getenv("ARMS")){R->sim.armed=true;R->sim.trigger=true;R->sim.laser=.05f;}
   if(getenv("HURT")&&i==5){auto&g=R->sim;g.fragile=true;const float hits[][2]={{.5f,14},{-.35f,20},{3.3f,16},{1.6f,12}};for(auto&h:hits){const float t=g.angle+h[0];g.dent(std::sin(t),std::cos(t),h[1],ND::Thing{},g.x,g.z);}g.health=atof(getenv("HURT"));}
   float turned=yaw,lifted=pitch,near_=zoom;
   // CAM=yaw,yaw,lift,lift,zoom,zoom: a camera that moves from the first saved frame to the last.
   if(const char* cam=getenv("CAM")){float q[6];if(sscanf(cam,"%f,%f,%f,%f,%f,%f",q,q+1,q+2,q+3,q+4,q+5)==6){const float u=std::clamp(float(k)/std::max(1,(n-1)*every),0.f,1.f),e=u*u*(3-2*u)*.6f+u*.4f;turned=q[0]+(q[1]-q[0])*e;lifted=q[2]+(q[3]-q[2])*e;near_=q[4]+(q[5]-q[4])*e;R->filming=true;if(getenv("BACKED"))R->filmBack=atof(getenv("BACKED"));}}
   if(const char* g_=getenv("GLASS"))Renderer::glassPane=std::floor(.03f*4095.f)+float(atof(g_));
   if(getenv("DIVE"))R->realPitch=atof(getenv("DIVE"));
   if(getenv("CRUISE")&&R->sim.body.u>atof(getenv("CRUISE")))keysNow&=~1; // Holds a speed: no throttle above it.
   if(getenv("NORAYS"))R->rays=0; // As on a phone with ray tracing off.
   const bool timed=getenv("TIMES")&&k>=0;if(timed)vkDeviceWaitIdle(R->dev);const auto began=std::chrono::steady_clock::now();
   R->render(steerNow,keysNow,0,st,0,0,turned,lifted,near_);
   // TIMES=1: what one frame costs, drawing included (Tests/Tools/dev/cost.sh).
   if(timed){vkDeviceWaitIdle(R->dev);static std::vector<double> all;all.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count());if(k==(n-1)*every){std::sort(all.begin(),all.end());printf("median %.0f ms, least %.0f\n",all[all.size()/2],all[0]);}}
   if(getenv("TRACE"))printf("t %d x %.1f z %.1f alt %.2f u %.1f hull %.2f wet %d air %d grade %.2f hits %d\n",k,R->sim.x,R->sim.z,R->sim.alt,R->sim.body.u,R->sim.hull,R->sim.soaked,R->sim.airborne,R->sim.gradeNow,R->sim.impacts);
   if(grab){char b[32];snprintf(b,32,"_%03d.final",k/every);save(std::string(v[2])+b,shot,0,0);}}
  if(getenv("KEEP")){R->rubber.dirty=true;R->rubber.save(getenv("KEEP"));}
  printf("speed %.1f x %.1f z %.1f\n",R->sim.speed,R->sim.x,R->sim.z);delete R;return 0;}
 int warm=getenv("WARM")?atoi(getenv("WARM")):3;
 printf("%s rt=%d %ux%u\n",R->model.c_str(),R->rt,R->size.width,R->size.height);
 float st[tw_neondrive_Main_METRICS];
 for(int i=7;i<c;i++){ // scene: dest[:hour[:weather]]
  int d=0,h=-1,w=0;sscanf(v[i],"%d:%d:%d",&d,&h,&w);double ms=0;
  R->render(0,extra,d==6?tw_neondrive_Main_CHONGQING+(getenv("PLACE")?atoi(getenv("PLACE")):0):tw_neondrive_Main_DESTINATION+d,st,0,0,0,2.2f,1);FakeClock::t+=33333333;
  if(h>=0){R->render(0,extra,10+h,st,0,0,0,2.2f,1);FakeClock::t+=33333333;}
  R->weather=w;
  for(int k=0;k<warm;k++){grab=k==warm-1;auto a=std::chrono::steady_clock::now();
   R->render(0,extra|1,0,st,0,0,0,2.2f,1);vkDeviceWaitIdle(R->dev);if(getenv("CPU")){static double c=0;static int n=0;static float w=0;if(k>30){c+=st[tw_neondrive_Main_WAIT_MS+2];w=std::max(w,st[tw_neondrive_Main_WAIT_MS+2]);n++;}if(k==warm-1)printf("cpu %.2f ms mean, %.2f worst\n",c/std::max(1,n),w);}if(getenv("GPU")){float*g=st+tw_neondrive_Main_WAIT_MS+4;if(g[0]>=0||g[1]>=0){printf("f%d prep %.1f scene %.1f post %.1f | depth %.1f dyn %.1f world %.1f sky %.1f glow %.1f | base %.1f opaque %.1f | noRefl %.1f refl %.1f\n",k,g[0],g[1],g[2],g[5],g[6],g[7],g[8],g[13],g[18],g[19],g[20],g[21]);}}if(getenv("SPIKE")&&k>20)printf("ms %.1f\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());if(!grab)ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();FakeClock::t+=33333333;}
  std::string n=std::string(v[2])+"_"+v[i];for(auto&x:n)if(x==':')x='-';save(n+".final",shot,0,0);save(n+".scene",sceneShot,0,0);
  printf("%s rays=%d hour=%.2f x=%.1f z=%.1f cloud=%.2f draw %.0f ms/frame\n",v[i],R->rays,R->sim.hour,R->sim.x,R->sim.z,st[tw_neondrive_Main_WAIT_MS+18],ms/std::max(1,warm-1));fflush(stdout);
  if(getenv("GPU")&&0){for(int k=0;k<26;k++)printf(" %.2f",st[tw_neondrive_Main_WAIT_MS+k]);puts("");}
 }
 #ifdef RESUME
 if(getenv("RES")){Renderer::Session k;auto run=[&](int n,int cmd,int keys){for(int i=0;i<n;i++){R->render(0,keys,i?0:cmd,st,0,0,0,2.2f,1);FakeClock::t+=16666667;}};
  auto again=[&]{R->keep(k);bool v=k.valid;double x=R->sim.x,z=R->sim.z,m=R->sim.meters,h=R->sim.hour;int w=R->weather;delete R;lastPush.n=0;R=new Renderer;R->cachePath="/tmp/pipes.bin";auto t0=std::chrono::steady_clock::now();R->init(&win,&am,rt);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();R->resume(k);run(5,0,8);
   printf("kept=%d (%.1f %.1f %.1fm h%.2f w%d) -> (%.1f %.1f %.1fm h%.2f w%d) init %.0f ms\n",v,x,z,m,h,w,R->sim.x,R->sim.z,R->sim.meters,R->sim.hour,R->weather,ms);};
  run(60,getenv("CQ")?tw_neondrive_Main_CHONGQING+atoi(getenv("CQ")):tw_neondrive_Main_DESTINATION+3,1);R->weather=2;again();again();if(getenv("CQ")){delete R;return 0;}
  run(40,0,1);run(40,tw_neondrive_Main_STAGE_START,1);again();
  run(40,0,1);std::vector<float> xy;for(int i=0;i<40;i++){xy.push_back(i*60);xy.push_back(20*sinf(i*.3f));}printf("route %d\n",R->loadRoute(xy,0));run(60,0,1);again();printf("touring %d at %.1f\n",R->touring,R->tour.at);
  }
 #endif
 delete R;return 0;}
