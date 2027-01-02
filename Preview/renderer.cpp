#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
// 給接手的 AI：先到 https://github.com/often591-create/game 的 work/next 分支讀 CLAUDE.md 和 HANDOFF.md，
// 每個檔案在做什麼看 docs/FILES.md。做完一版要更新這兩份。
#include <android/asset_manager_jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <string>
#include <array>
#include <stdexcept>
#include <cstring>
#include "DrivePose.h"
using namespace ND;
#define CK(cmd) do{VkResult res_=(cmd);if(res_!=VK_SUCCESS)throw std::runtime_error(std::string(#cmd)+" / "+std::to_string(res_));}while(0)
#include "Traffic.h"
#include "TourMesh.h"
#include "Garage.h"
#include "CarCache.h"
#include "Duel.h"
#include "Pace.h"
#include "RenderPolicy.h"
#include "Visibility.h"
#include "Skyline.h"
#include "WorldStream.h"
#include "Headlights.h"
#include "Weather.h"
#include "BeamLayers.h"
#include "CloudChannels.h"
#include "GpuTiming.h"
#include "GpuParts.h"
#include "DomePlan.h"
#include "Air.h"
#include "Choice.h"
#include "PipelineStore.h"
#include "SessionStore.h"
#include "Scenic.h"
#include "CarMotion.h"
#include "TyreTrails.h"
#include "Spray.h"
#include "RoadMemory.h"
#include "Walkers.h"
#include "WarPaint.h"
#include "CraftGear.h"
#include "Kunpeng.h"
#include "Toppled.h"
#include "Storm.h"
#include "Felled.h"
#include "../Source/NeonDrive/Race.h"
#include "build/jni/tw_neondrive_Main.h"
static ND::Real::Guide guide; // The navigation on show; the autopilot drives to the same place.
struct P3 {float x,y,z;};
static void playerMesh(const Game& g,std::vector<V>& out,CarCache& cache){
 if(g.model>=12)cache.append(g,g.model,out);
 else if(g.model==0)Kunpeng::car(g,out);
 else garageCar(g,g.model,out);
}
struct Buf{VkBuffer b{};VkDeviceMemory mem{};void* ptr{};};
struct Acc{uint32_t room=0;VkAccelerationStructureKHR h{};Buf storage;};
struct Img{VkImage im{};VkDeviceMemory mem{};VkImageView view{};};
struct Frame{float eye[4],lens[4],action[4],params[4],base[4],climate[4],sunlight[4],cycle[4];};
static_assert(sizeof(Frame)==128);
// The surface is going away while the driver may still be compiling.
static std::atomic<bool> leaving{false};
// For the opening: thousandths of the start, and whether the map is in memory.
static std::atomic<int> startDone{0};static std::atomic<bool> mapRead{false};
// Behind the opening the drive already runs, standing still, until its streets
// are in place and the clock has spoken.
static std::atomic<bool> warming{false};static std::atomic<int> warmDone{0};
struct Renderer {
 VkInstance instance{};VkSurfaceKHR surface{};ANativeWindow* window{};AAssetManager* files{};
 VkPhysicalDevice gpu{};VkDevice dev{};VkQueue queue{};uint32_t family{};
 VkSurfaceFormatKHR sf{};VkExtent2D size{},internal{};
 // Scene height to render at before upscaling; 0 keeps the native size.
 int renderHeight=0;
 VkSwapchainKHR swap{};std::vector<VkImageView> views;std::vector<VkFramebuffer> fbs;
 VkCommandPool pool{};VkCommandBuffer cb{};std::vector<VkSemaphore> sent;
 struct Flight {VkCommandBuffer commands{};VkFence done{};VkSemaphore acquired{};};
 Flight flight[2];unsigned frameNo=0;
 VkQueryPool clocks{},duelClock{};int duelSide[2]{-1,-1};
 // Kept when the renderer is made again for another resolution.
 static inline ND::Choice choices[2]{},plain=ND::Choice::flat(); // plain: the real city without rays.
 uint64_t tickMask=0;double tickMs=0;bool recorded[2]{};
 static constexpr unsigned marks=12;
 struct Sample { int part=-1;float near_=0,far_=0;int effect=-1,ray=0; bool depth=false,split=false,reflection=false,early=false; };
 GpuParts gpuParts;int partsMade=0;
 Sample sample[2]; unsigned nextEffect=0;
 SceneTimer sceneTimer;
 VkRenderPass storeScene{},loadSky{},measureSky{};
 // With ray tracing the sky is drawn right after the depth prepass, into its own
 // native-resolution image. Reflections that miss the scene can then read it.
 VkRenderPass skyFirstPass{},skyLastPass{},shadePass{},shadeStorePass{};
 Img skyImage{};VkFramebuffer skyFb{};VkPipeline skyCopy{};
 VkPipelineCache pipelineCache{};std::string cachePath;bool lightStorage=false,diagnosed=false;
 VkPipeline rayDirect{},skyDirect{},surfaceDirect{},baseDirect{};
 VkRenderPass pass{},present{};VkPipelineLayout layout{},screenLayout{};VkPipeline pipe{},screen{},decal{},rayPipe{},depthOnly{};
 VkDescriptorPool descPool{};VkDescriptorSetLayout rtLayout{},texLayout{};VkDescriptorSet rtSet{},texSet[2]{};
 Img beam{},erosion{},lightField{},testColor{},testDepth{};
 VkFramebuffer testFb{};
 VkPipeline skyPipe{},probePipe{},rayProbe{},baseSkyPipe{},roadPipe{},solidPipe{},waterPipe{},controlPipe{};
 Img target[2],depth,clouds;VkSampler sampler{},cloudSampler{};VkFramebuffer fb[2]{};Buf town,instances,scratch;VkDeviceSize scratchBytes=0;VkDeviceAddress scratchAddress{};
 // Each frame has its own host-visible instance region and vertex range.
 // GPU scratch and acceleration structures are ordered by begin() and configure().
 static constexpr uint32_t rtCapacity=20;
 static constexpr size_t instanceStride=rtCapacity*sizeof(VkAccelerationStructureInstanceKHR);
 static_assert(instanceStride%16==0);
 size_t instanceOffset=0;
 std::array<VkAccelerationStructureInstanceKHR,rtCapacity> scene{};
 uint32_t fixedCount=0;
 static constexpr uint32_t maxRoad=Stream::maxRoad;static_assert(sizeof(V)==32);
 Acc blas[Stream::base[1]],vehicles,tlas,distant[(maxRoad+Stream::tracedVerts-1)/Stream::tracedVerts];int distantCount=0;bool distantReady=false;
 bool rt=false;std::string model;
 PFN_vkGetBufferDeviceAddress addressOf{};
 PFN_vkCreateAccelerationStructureKHR makeAS{};
 PFN_vkGetAccelerationStructureBuildSizesKHR getSizes{};
 PFN_vkCmdBuildAccelerationStructuresKHR buildAS{};
 PFN_vkGetAccelerationStructureDeviceAddressKHR getASAddress{};
 PFN_vkDestroyAccelerationStructureKHR destroyAS{};
 Stream::Cache<V> cache{generateMesh};
 bool dirty[Stream::base[1]]{};
 int weather=0;
 Tour tour;
 bool touring=false,restoreCity=false,lastPreview=false;
 std::array<unsigned,Stream::base[3]> slotDrawn{};std::array<std::vector<uint8_t>,Stream::base[1]> levelTags; // Last frame of each tile's memory; levels of its triangles.
 uint32_t lastCast=0;int roadPart=-1,theme=0;float streetGlow=1,shelter=0,slowing=0,lastPace=0,afloat=0,landing=0,thrust=0;CarMotion motion;TyreTrails trails;Wetness wetness;Spray spray;double peopleClock=0;Storm storm;Felled felled;Toppled toppled;std::vector<V> extras;WarPaint::Mount mount;CraftGear::Fit fit;CraftGear::Spoilers spoilers;float burn=0;WarPaint::Pressed ownPress;std::array<WarPaint::Pressed,Game::Count> pressed;float barrels=0,barrelRate=0;float realPitch=0,zoomSpeed=0,surge=0,rush=0,punch=0,punchRate=0;int zoomShifts=-1,zoomUps=0;RoadMemory rubber;Race race;int raceLevel=0,raceWeather=0;bool raceAuto=true;
 // The look of the player's car: parts, paint and the lights below it.
 uint32_t paint=0,underglow=0;uint32_t stockPaint[16]{};
 float sinceSaved=0;bool wasMeasured=false;
 uint32_t roadVertices=0;
 float roadX=0,roadZ=0;
 std::vector<V> ribbon;
 bool loadRoute(const std::vector<float>& xy,int style){
  Tour next;
  if(!next.load(xy))return false;
  if(!touring)parkedCity=sim;
  tour=std::move(next);
  touring=true;roadPart=-1;theme=style;bench=0;
  tour.start(sim);
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Route built: points=%zu theme=%d length=%.1f m",xy.size()/2,theme,tour.length);
  return true;
 }
 void leaveRoute(){
  if(!touring)return;
  touring=false;restoreCity=true;
  parkedCity.setTraffic(sim.trafficLevel);
  parkedCity.setTime(sim.hour,sim.autoTime);
  sim=parkedCity;roadPart=-1;
 }
 VkAccelerationStructureInstanceKHR instanceFor(Acc& structure,uint32_t vertex,float x=0,float z=0){
  VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
  ai.accelerationStructure=structure.h;
  VkAccelerationStructureInstanceKHR inst{};
  inst.mask=255;inst.flags=VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
  inst.accelerationStructureReference=getASAddress(dev,&ai);
  inst.instanceCustomIndex=vertex;
  for(int i=0;i<3;i++)inst.transform.matrix[i][i]=1;
  inst.transform.matrix[0][3]=x;inst.transform.matrix[2][3]=z;
  return inst;
 }
 void commitRoute(){
  constexpr uint32_t block=Stream::tracedVerts;
  fixedCount=0;
  for(uint32_t first=0;first<roadVertices;first+=block){
   const uint32_t base=Stream::maxVertices+first;
   const uint32_t n=std::min(block,roadVertices-first);
   auto& route=blas[fixedCount];
   configure(route,triangles(base,n),n/3,false);
   dirty[fixedCount]=true;
   scene[fixedCount++]=instanceFor(route,base);
  }
 }
 float skyTime=0;
 int nextSample=0;
 bool wasMoving=false;
 CarCache primaryCache, rivalCache;
 Game beforeRace;
 bool raceFromTour=false;
 Duel duel;
 Stage stage;
 Pace history;
 FrameTiming timing;
 Refit vehicleRefit,sceneRefit;
 SkyHistory previousSky;
 #include "DrawBatch.h"
 #include "LightCache.h"
 #include "SunMap.h"
 #include "CloudPass.h"
 #include "GlowPass.h"
 Headlights lamps;
 int lampMode=-1;
 bool ghostSeen=false;
 Game sim,parkedCity; Batch objects;std::vector<V> vertices,glows;
 int fast=1;float hasten=1; // How many times as fast everything runs, as asked and as it is.
 int rays=0,askedRays=2;bool wasPaused=true; // askedRays: what the player chose, also while this start has to do without.
 using Time=std::chrono::steady_clock;Time::time_point last{},nextGpuSample{};
 uint32_t memType(uint32_t mask,VkMemoryPropertyFlags props){
  VkPhysicalDeviceMemoryProperties m;vkGetPhysicalDeviceMemoryProperties(gpu,&m);
  for(uint32_t i=0;i<m.memoryTypeCount;i++)if((mask&(1u<<i))&&(m.memoryTypes[i].propertyFlags&props)==props)return i;
  throw std::runtime_error("GPU memory type unavailable");
 }
 Buf buffer(VkDeviceSize bytes,VkBufferUsageFlags use,bool cpu){
  Buf r{};
  try{
  VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};b.size=bytes;b.usage=use;
  CK(vkCreateBuffer(dev,&b,nullptr,&r.b));VkMemoryRequirements req;vkGetBufferMemoryRequirements(dev,r.b,&req);
  VkMemoryAllocateFlagsInfo fl{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};fl.flags=VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
  VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.allocationSize=req.size;ai.memoryTypeIndex=memType(req.memoryTypeBits,cpu?VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT:VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  if(use&VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)ai.pNext=&fl;
  CK(vkAllocateMemory(dev,&ai,nullptr,&r.mem));CK(vkBindBufferMemory(dev,r.b,r.mem,0));
  if(cpu)CK(vkMapMemory(dev,r.mem,0,bytes,0,&r.ptr));return r;
  }catch(...){drop(r);throw;}
 }
 void drop(Buf& b){if(b.ptr)vkUnmapMemory(dev,b.mem);vkDestroyBuffer(dev,b.b,nullptr);vkFreeMemory(dev,b.mem,nullptr);b={};}
 VkDeviceAddress addr(Buf& b){VkBufferDeviceAddressInfo ai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};ai.buffer=b.b;return addressOf(dev,&ai);}
 void begin(){
  CK(vkResetCommandBuffer(cb,0));VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};start.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;CK(vkBeginCommandBuffer(cb,&start));
  // The two slots already isolate vertex uploads, indirect draws and culling.
  // Only shared depth, scene history and AS updates depend on the previous pass.
  VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  auto stages=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|
      VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  m.srcAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT|VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  m.dstAccessMask=m.srcAccessMask|VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
  if(rt){
   stages|=VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
   m.srcAccessMask|=VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
   m.dstAccessMask|=VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR|VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
  }
  vkCmdPipelineBarrier(cb,stages,stages,0,1,&m,0,nullptr,0,nullptr);
 }
 VkAccelerationStructureGeometryKHR triangles(uint32_t first,uint32_t count){
  VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
  g.geometryType=VK_GEOMETRY_TYPE_TRIANGLES_KHR;g.flags=VK_GEOMETRY_OPAQUE_BIT_KHR;
  auto& tri=g.geometry.triangles;tri.sType=VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
  tri.vertexFormat=VK_FORMAT_R32G32B32_SFLOAT;tri.vertexData.deviceAddress=addr(town)+first*sizeof(V);
  tri.vertexStride=sizeof(V);tri.maxVertex=count-1;tri.indexType=VK_INDEX_TYPE_NONE_KHR;
  return g;
 }
 VkAccelerationStructureGeometryKHR topGeometry(unsigned slot=0){
  VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
  g.geometryType=VK_GEOMETRY_TYPE_INSTANCES_KHR;
  g.geometry.instances.sType=VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
  g.geometry.instances.data.deviceAddress=addr(instances)+instanceOffset+slot*instanceStride;return g;
 }
 VkDeviceSize configure(Acc& a,VkAccelerationStructureGeometryKHR g,uint32_t count,bool allocate,bool update=false){
  VkAccelerationStructureBuildGeometryInfoKHR bi{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
  bi.type=g.geometryType==VK_GEOMETRY_TYPE_INSTANCES_KHR?VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR:VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
  const bool dynamic=&a==&vehicles||&a==&tlas;
  bi.flags=VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
  if(dynamic)bi.flags|=VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
  bi.geometryCount=1;bi.pGeometries=&g;bi.mode=VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
  if(allocate){
   VkAccelerationStructureBuildSizesInfoKHR need{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
   getSizes(dev,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&bi,&count,&need);
   a.storage=buffer(need.accelerationStructureSize,VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,false);
   VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
   ci.type=bi.type;ci.buffer=a.storage.b;ci.size=need.accelerationStructureSize;CK(makeAS(dev,&ci,nullptr,&a.h));
   const VkDeviceSize work=dynamic?std::max(need.buildScratchSize,need.updateScratchSize):need.buildScratchSize;
   // A structure made later has to fit the scratch memory there is. Beyond it
   // the GPU would write over whatever comes next.
   if(scratchBytes&&work>scratchBytes)throw std::runtime_error("Scratch capacity");
   a.room=count;return work;
  }
  count=std::min(count,a.room);
  if(update&&dynamic){
   bi.mode=VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
   bi.srcAccelerationStructure=a.h;
  }
  bi.dstAccelerationStructure=a.h;bi.scratchData.deviceAddress=scratchAddress;
  VkAccelerationStructureBuildRangeInfoKHR range{count,0,0,0};const auto* ptr=&range;
  buildAS(cb,1,&bi,&ptr);
  VkMemoryBarrier sync{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  sync.srcAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR|VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
  sync.dstAccessMask=VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
  vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&sync,0,nullptr,0,nullptr);
  return 0;
 }
 void acceleration(){
#define LOAD(field,fn) field=(PFN_##fn)vkGetDeviceProcAddr(dev,#fn);if(!field)throw std::runtime_error(#fn)
  LOAD(addressOf,vkGetBufferDeviceAddress);LOAD(makeAS,vkCreateAccelerationStructureKHR);
  LOAD(getSizes,vkGetAccelerationStructureBuildSizesKHR);LOAD(buildAS,vkCmdBuildAccelerationStructuresKHR);
  LOAD(getASAddress,vkGetAccelerationStructureDeviceAddressKHR);LOAD(destroyAS,vkDestroyAccelerationStructureKHR);
#undef LOAD
  instances=buffer(2*instanceStride+15,VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,true);
  instanceOffset=(16-(addr(instances)&15))&15;
  VkDeviceSize bytes=configure(tlas,topGeometry(),rtCapacity,true);
  static_assert(Stream::allVertices<(1<<24));
  bytes=std::max(bytes,configure(vehicles,triangles(0,Stream::dynamicSlots),Stream::dynamicSlots/3,true));
  constexpr uint32_t maxCount=Stream::tracedVerts;
  for(auto& a:blas)bytes=std::max(bytes,configure(a,triangles(0,maxCount),maxCount/3,true));
  VkPhysicalDeviceAccelerationStructurePropertiesKHR asp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
  VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};props.pNext=&asp;vkGetPhysicalDeviceProperties2(gpu,&props);
  uint64_t align=asp.minAccelerationStructureScratchOffsetAlignment;
  scratchBytes=bytes;
  scratch=buffer(bytes+align,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,false);
  scratchAddress=(addr(scratch)+align-1)&~(align-1);
 }
 // The skyline shares the vertices of the tour, which never runs beside it.
 template<class Sync> void loadSkyline(Sync&& syncPrevious){
  auto& far=Real::skyline();
  // The first one is made here, the next ones by a worker, see followSkyline.
  if(skylineWork.valid()&&!skylineNext)skylineWork.get();
  if(skylineNext){
   std::swap(far,Real::skyline(1));skylineNext=false;
   if(skylineLaid){if(far.verts.size()>maxRoad)throw std::runtime_error("Skyline capacity");horizonAt=skylineLaid;roadVertices=0;roadPart=-1;distantReady=true;distantCount=0;skylineSince=frameNo;return;} // It lies there already.
  }
  else if(far.verts.empty()||std::max(std::abs(far.CX-cache.live.x),std::abs(far.CZ-cache.live.z))>12)far.build(Real::city(),130000,cache.live.x,cache.live.z);
  if(far.verts.size()>maxRoad)throw std::runtime_error("Skyline capacity");
  syncPrevious();
  memcpy((V*)town.ptr+Stream::maxVertices,far.verts.data(),far.verts.size()*sizeof(V));horizonAt=Stream::maxVertices;skylineSince=frameNo;
  roadVertices=0;roadPart=-1;distantReady=true;distantCount=0;
 }
 std::future<void> skylineWork;bool skylineNext=false;uint32_t skylineLaid=0;uint64_t skylineSince=0; // Laid: where the worker has put it, zero: nowhere yet.
 // Two kilometres on, the horizon is made anew around the car. True when a new
 // one waits to be shown.
 bool followSkyline(float vx,float vz){
  if(skylineNext)return false;
  if(skylineWork.valid()){
   if(skylineWork.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
   skylineWork.get();skylineNext=true;return true;
  }
  const auto& far=Real::skyline();const int x=cache.live.x,z=cache.live.z;
  if(!farStale&&std::max(std::abs(far.CX-x),std::abs(far.CZ-z))<=8)return false;
  if(frameNo-skylineSince<4)return false; // The place it goes to may still be drawn from.
  farStale=false;
  // Around where one will be, or it is out of date as soon as it is done.
  const int ax=x+int(std::clamp(vx*4.f/Stream::width,-6.f,6.f)),az=z+int(std::clamp(vz*4.f/Stream::width,-6.f,6.f));
  skylineLaid=rt&&rays?0:horizonAt==Stream::maxVertices?uint32_t(Stream::horizonStart):uint32_t(Stream::maxVertices);
  skylineWork=std::async(std::launch::async,[ax,az,to=skylineLaid?(V*)town.ptr+skylineLaid:nullptr]{
#ifdef __ANDROID__
   setpriority(PRIO_PROCESS,0,6);
#endif
   auto& far=Real::skyline(1);far.build(Real::city(),130000,ax,az);
   if(to&&far.verts.size()<=Stream::maxRoad)memcpy(to,far.verts.data(),far.verts.size()*sizeof(V));});
  return false;
 }
 void commitSkyline(){
  constexpr uint32_t block=Stream::tracedVerts;
  const uint32_t n=uint32_t(Real::skyline().water);distantCount=0;
  for(uint32_t first=0;first<n;first+=block){
   auto& part=distant[distantCount++];const uint32_t count=std::min(block,n-first);
   if(!part.h)configure(part,triangles(Stream::maxVertices+first,count),block/3,true);
   configure(part,triangles(Stream::maxVertices+first,count),count/3,false);
  }
 }
 // Translate the nine closest BLAS into the same local frame as the rasterizer.
 void commitScene(){
  fixedCount=0;
  for(const auto& t:cache.live.chunks)if(!t.lod&&t.count){
   if(fixedCount>=rtCapacity-1)throw std::runtime_error("Scene instance capacity");
   scene[fixedCount]=instanceFor(blas[t.slot],t.offset(),cache.live.dx(t),cache.live.dz(t));
   scene[fixedCount++].mask=1;
  }
  if(sim.real()&&distantReady){
   if(!distantCount)commitSkyline();
   for(int i=0;i<distantCount;i++){
    scene[fixedCount]=instanceFor(distant[i],Stream::maxVertices+i*Stream::tracedVerts,(Real::skyline().CX-cache.live.x)*Stream::width,(Real::skyline().CZ-cache.live.z)*Stream::width);
    scene[fixedCount++].mask=2;
   }
  }
 }
 void commitVehicles(unsigned slot,uint32_t first,uint32_t count,bool cut){
  if(!count||count%3||count>Stream::dynamicSlots)throw std::runtime_error("Dynamic geometry");
  // Exclude transparent light sprites, ghosts and the full-screen triangle.
  configure(vehicles,triangles(first,count),count/3,false,vehicleRefit.use(count/3,cut));
  scene[fixedCount]=instanceFor(vehicles,first);scene[fixedCount].mask=1;
  auto* dest=static_cast<unsigned char*>(instances.ptr)+instanceOffset+slot*instanceStride;
  memcpy(dest,scene.data(),sizeof(scene[0])*(fixedCount+1));
  configure(tlas,topGeometry(slot),fixedCount+1,false,sceneRefit.use(fixedCount+1,cut));
 }
 VkImageView view(VkImage im,VkFormat fmt,bool depthImage=false,bool volume=false,uint32_t layers=1){
  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};vi.image=im;vi.viewType=layers>1?VK_IMAGE_VIEW_TYPE_2D_ARRAY:volume?VK_IMAGE_VIEW_TYPE_3D:VK_IMAGE_VIEW_TYPE_2D;vi.format=fmt;
  vi.subresourceRange.aspectMask=depthImage?VK_IMAGE_ASPECT_DEPTH_BIT:VK_IMAGE_ASPECT_COLOR_BIT;vi.subresourceRange.levelCount=1;vi.subresourceRange.layerCount=layers;
  VkImageView result;CK(vkCreateImageView(dev,&vi,nullptr,&result));return result;
 }
 Img image(VkFormat format,bool isZ,uint32_t volume=0,uint32_t side=0,uint32_t layers=1){
  Img i;VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};ci.imageType=VK_IMAGE_TYPE_2D;ci.format=format;ci.extent={internal.width,internal.height,1};
  if(side)ci.extent={side,side,1};
  ci.mipLevels=1;ci.arrayLayers=layers;ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;
  ci.usage=isZ?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
  if(layers>1)ci.usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
  if(volume){
   ci.imageType=VK_IMAGE_TYPE_3D;ci.extent={volume,volume,volume};
   ci.usage=VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
  }
  CK(vkCreateImage(dev,&ci,nullptr,&i.im));VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,i.im,&req);
  VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.memoryTypeIndex=memType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);ai.allocationSize=req.size;
  CK(vkAllocateMemory(dev,&ai,nullptr,&i.mem));CK(vkBindImageMemory(dev,i.im,i.mem,0));i.view=view(i.im,format,isZ,volume!=0,layers);return i;
 }
 enum class Boundary { Normal, Store, Resume, Measure, SkyFirst, SkyLast, Shade, ShadeStore };
 VkRenderPass renderpass(bool final,Boundary boundary=Boundary::Normal){
  VkAttachmentDescription at[2]{};at[0].format=final?sf.format:VK_FORMAT_R8G8B8A8_UNORM;at[0].samples=VK_SAMPLE_COUNT_1_BIT;
  at[0].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;at[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE;at[0].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at[0].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
  at[0].finalLayout=final?VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  at[1]=at[0];at[1].format=VK_FORMAT_D32_SFLOAT;at[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;at[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  // Compatible passes use the same formats, subpass and dependencies.
  // Only the diagnostic frame stores the full-resolution depth attachment.
  if(boundary==Boundary::Store||boundary==Boundary::Measure){
   at[0].finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
   at[1].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
  }
  if(boundary==Boundary::Resume||boundary==Boundary::Measure){
   at[0].loadOp=at[1].loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;
   at[0].initialLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
   at[1].initialLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  }
  // SkyFirst: depth prepass and sky. SkyLast: the same end state after a diagnostic
  // split. Shade: new colour over the stored prepass depth.
  if(boundary==Boundary::SkyFirst||boundary==Boundary::SkyLast||boundary==Boundary::ShadeStore)at[1].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
  if(boundary==Boundary::SkyLast){
   at[0].loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;at[0].initialLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  }
  if(boundary==Boundary::ShadeStore)at[0].finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  if(boundary==Boundary::SkyLast||boundary==Boundary::Shade||boundary==Boundary::ShadeStore){
   at[1].loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;at[1].initialLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
  }
  VkAttachmentReference col{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},z{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&col;if(!final)sub.pDepthStencilAttachment=&z;
  // The implicit first dependency starts at TOP_OF_PIPE, so a layout change would
  // not wait for the acquire semaphore or an earlier write to the same image.
  VkSubpassDependency dep[2]{};
  dep[0].srcSubpass=VK_SUBPASS_EXTERNAL;dep[0].dstSubpass=0;
  dep[0].srcStageMask=dep[0].dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[0].dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  if(!final){
   const auto tests=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
   dep[0].srcStageMask|=tests|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;dep[0].dstStageMask|=tests;
   dep[0].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
   dep[0].dstAccessMask|=VK_ACCESS_COLOR_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  }
  dep[1].srcSubpass=0;dep[1].dstSubpass=VK_SUBPASS_EXTERNAL;dep[1].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;dep[1].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].dstStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;dep[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=final?1:2;rp.pAttachments=at;rp.subpassCount=1;rp.pSubpasses=&sub;
  rp.dependencyCount=final?1:2;rp.pDependencies=dep;
  VkRenderPass r;CK(vkCreateRenderPass(dev,&rp,nullptr,&r));return r;
 }
 VkFramebuffer framebuf(VkRenderPass rp,VkImageView* arr,int n,VkExtent2D dims){
  VkFramebufferCreateInfo f{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};f.renderPass=rp;f.attachmentCount=n;f.pAttachments=arr;f.width=dims.width;f.height=dims.height;f.layers=1;
  VkFramebuffer result;CK(vkCreateFramebuffer(dev,&f,nullptr,&result));return result;
 }
 VkShaderModule shader(const char* name){
  if(leaving)throw std::runtime_error("Leaving");
  AAsset* asset=AAssetManager_open(files,name,AASSET_MODE_BUFFER);if(!asset)throw std::runtime_error(name);
  VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};info.codeSize=AAsset_getLength(asset);std::vector<uint32_t> src(info.codeSize/4);
  AAsset_read(asset,src.data(),info.codeSize);AAsset_close(asset);info.pCode=src.data();
  VkShaderModule result;CK(vkCreateShaderModule(dev,&info,nullptr,&result));return result;
 }
 // The surfaces, sky and clouds of the real city, made on the first visit.
 static inline std::string without; // What the player has to do without, and why. For the log.
 struct Dress {VkPipeline pipe{},ray{},road{},solid{},water{},land{},wall{},town{},control{},sky{},skyBase{},march{};} spare,pictures[2][3];
 static inline thread_local int withMap=0;static inline thread_local bool forCity=false;bool dressedCity=false,cityMade=false;
 // Two pixels side by side may share one shading result, where the chip can do
 // that. Depth and outlines stay as fine as ever. Zero: it cannot.
 bool pairs=false;bool pretend=false;int attempt=0;PFN_vkCmdSetFragmentShadingRateKHR setRate=nullptr;
 void share(uint32_t w,uint32_t h){if(!setRate)return;const VkExtent2D size_{w,h};const VkFragmentShadingRateCombinerOpKHR keep[2]={VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR};setRate(cb,&size_,keep);}
 // The real city with ray tracing off: a small shader for each kind of surface
 // instead of the one that knows them all, and the same pairs. withMap is -1 for these.
 // still: with pairs that are built in (-2), as until 1.7. See Choice: which of them is faster the phone has to say.
 Dress lean,still,parts;
 enum class Pass { Surface, RaySurface, Road, Solid, Water, Control, Depth, Land, Wall, Town, Glow, Post, PostFast, Sky, SkyBase, SkyCopy, Probe, RayProbe };
 // Compiling one of these takes the driver up to a second on a phone, and the
 // real city needs fifteen. They are made by threads of their own: the town's
 // while the game starts, the real city's behind the first minutes of play, and
 // kept on disk at once. Whoever drives there earlier waits for the rest only.
 struct Cut {VkPipeline* out;Pass kind;int map;bool city,march;};
 std::mutex cutLock;std::string cutFault; // Which could not be made, and why.
 bool cityRays=true; // False: the phone could not make the shaders with rays for the real city. It is drawn without, and Neon Bay with them.
 std::vector<Cut> cuts;std::vector<std::thread> tailors;
 std::atomic<size_t> nextCut{0};std::atomic<int> sewing{0};std::atomic<bool> dropCuts{false};
 void sew(){
#ifdef __ANDROID__
  setpriority(PRIO_PROCESS,0,4);
#endif
  for(size_t i;!dropCuts&&!leaving&&(i=nextCut++)<cuts.size();){
   const Cut& c=cuts[i];startDone=std::max(startDone.load(),complete?600+int(390*i/cuts.size()):300+int(280*i/cuts.size()));withMap=c.map;forCity=c.city;
   try{*c.out=c.march?screenPipeline("cloud.vert.spv","cloud_march.spv",layout,cloudPass.pass):pipeline(c.kind);}
   catch(const std::exception& e){*c.out=VK_NULL_HANDLE;{std::lock_guard<std::mutex> one(cutLock);cutFault+=(cutFault.empty()?"":"; ")+std::to_string(int(c.kind))+"/"+std::to_string(c.map)+" "+e.what();if(cutFault.size()>400)cutFault.resize(400);}__android_log_print(ANDROID_LOG_WARN,"NeonDrive","Pipeline unavailable: %s",e.what());}
  }
  withMap=0;forCity=false;
  if(--sewing==0&&!dropCuts&&!leaving){savePipelines();if(complete)startDone=1000;}
 }
 void startCuts(int hands){nextCut=0;sewing=hands;for(int i=0;i<hands;i++)tailors.emplace_back([this]{sew();});}
 void endCuts(){for(auto& t:tailors)t.join();tailors.clear();cuts.clear();}
 void cutPictured(int city){
  if(!sunMap.ready||!rayPipe||!roadPipe||!solidPipe||!duelClock)return;
  for(int map=1;map<3;map++){auto& d=pictures[city][map-1];
   cuts.push_back({&d.road,Pass::Road,map,city>0,false});cuts.push_back({&d.solid,Pass::Solid,map,city>0,false});cuts.push_back({&d.ray,Pass::RaySurface,map,city>0,false});cuts.push_back({&d.water,Pass::Water,map,city>0,false});}
  // Way 3 differs from way 2 in the walls and pavements only.
  if(pairs)cuts.push_back({&pictures[city][2].solid,Pass::Solid,3,city>0,false});
 }
 // A way is drawn with all its parts or not at all.
 void checkPictured(int city){
  auto clear=[&](VkPipeline& q){vkDestroyPipeline(dev,q,nullptr);q=VK_NULL_HANDLE;};
  for(int k=0;k<2;k++){auto& d=pictures[city][k];if(!d.ray||!d.road||!d.solid){clear(d.ray);clear(d.road);clear(d.solid);clear(d.water);}}
  if(!pictures[city][1].ray)clear(pictures[city][2].solid);
  choices[city].limit(pictures[city][2].solid?4:3);
  if(known.way[city]>=0&&known.way[city]<(pictures[city][2].solid?4:pictures[city][1].ray?3:1))choices[city].recall(known.way[city],known.cost[city]);
 }
 // For the log only, behind the play: see GpuParts.h.
 bool partsReady(){
  if(partsMade==2)return depthOnly&&parts.ray&&parts.road&&parts.solid&&parts.water;
  if(partsMade==1){if(sewing>0)return false;endCuts();partsMade=2;return false;}
  if(!cityMade||!tailors.empty())return false;
  cuts.push_back({&parts.ray,Pass::Surface,-3,true,false});cuts.push_back({&parts.solid,Pass::Solid,-3,true,false});
  cuts.push_back({&parts.road,Pass::Road,-3,true,false});cuts.push_back({&parts.water,Pass::Water,-3,true,false});cutSmall(parts,-3);
  if(!depthOnly)cuts.push_back({&depthOnly,Pass::Depth,0,false,false});
  partsMade=1;startCuts(1);return false;
 }
 void cutSmall(Dress& d,int map){cuts.push_back({&d.land,Pass::Land,map,true,false});cuts.push_back({&d.wall,Pass::Wall,map,true,false});cuts.push_back({&d.town,Pass::Town,map,true,false});}
 // What draws a family without rays. Where the phone could not make one, the larger shader knows it too.
 static VkPipeline of(const Dress& d,int family,VkPipeline all){
  switch(family){case Visibility::Land:return d.land?d.land:d.solid;case Visibility::Wall:return d.wall?d.wall:d.solid;case Visibility::Town:return d.town?d.town:d.wall?d.wall:d.solid;
   case Visibility::Solid:return d.solid;case Visibility::Road:return d.road;case Visibility::Water:return d.water?d.water:all;default:return all;}
 }
 void cutCity(){
  cuts.push_back({&spare.pipe,Pass::Surface,0,true,false});cuts.push_back({&spare.sky,Pass::Sky,0,true,false});
  if(rayPipe)cuts.push_back({&spare.ray,Pass::RaySurface,0,true,false});
  if(roadPipe)cuts.push_back({&spare.road,Pass::Road,0,true,false});
  if(solidPipe)cuts.push_back({&spare.solid,Pass::Solid,0,true,false});
  if(waterPipe)cuts.push_back({&spare.water,Pass::Water,0,true,false});
  if(cloudPass.march)cuts.push_back({&spare.march,Pass::Sky,0,true,true});
  cuts.push_back({&lean.road,Pass::Road,-1,true,false});cuts.push_back({&lean.solid,Pass::Solid,-1,true,false});cuts.push_back({&lean.water,Pass::Water,-1,true,false});cutSmall(lean,-1);
  if(pairs){cuts.push_back({&still.road,Pass::Road,-2,true,false});cuts.push_back({&still.solid,Pass::Solid,-2,true,false});cuts.push_back({&still.water,Pass::Water,-2,true,false});cutSmall(still,-2);}
  if(pairs)cuts.push_back({&lean.ray,Pass::Surface,-1,true,false}); // The same as pipe, for what may share its shading.
  cutPictured(1);
 }
 void wearCity(bool city){
  if(city==dressedCity)return;
  if(!cityMade){
   if(tailors.empty()){cutCity();startCuts(2);}
   endCuts();checkPictured(1);
   if(!spare.pipe||!spare.sky||(cloudPass.march&&!spare.march))throw std::runtime_error("City pipelines "+cutFault);
   // Until 1.83 this stopped the whole renderer, twice, and then rays and shared shading were off for good.
   if(rt&&((rayPipe&&!spare.ray)||(roadPipe&&!spare.road)||(solidPipe&&!spare.solid))){cityRays=false;without="city: "+cutFault;}
   // Only there when performance is being recorded.
   forCity=true;
   try{if(controlPipe)spare.control=pipeline(Pass::Control);if(baseSkyPipe)spare.skyBase=pipeline(Pass::SkyBase);}catch(...){forCity=false;throw;}
   forCity=false;cityMade=true;
   // The characters on the shop signs lie behind the clouds' own numbers.
   static_assert(sizeof(Signs::Glyph)==396*16&&sizeof(CloudPass::View)==240);
   VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};m.srcAccessMask=VK_ACCESS_UNIFORM_READ_BIT;m.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
   vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,1,&m,0,nullptr,0,nullptr);
   vkCmdUpdateBuffer(cb,cloudPass.view.b,sizeof(CloudPass::View),sizeof(Signs::Glyph),Signs::Glyph);
   m.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;m.dstAccessMask=VK_ACCESS_UNIFORM_READ_BIT;
   vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&m,0,nullptr,0,nullptr);
  }
  if(!cityRays){if(city){askedRays=rays;rays=0;}else if(rt)rays=askedRays;}
  std::swap(spare.pipe,pipe);std::swap(spare.ray,rayPipe);std::swap(spare.road,roadPipe);std::swap(spare.solid,solidPipe);std::swap(spare.water,waterPipe);std::swap(spare.control,controlPipe);
  std::swap(spare.sky,skyPipe);std::swap(spare.skyBase,baseSkyPipe);std::swap(spare.march,cloudPass.march);
  dressedCity=city;
 }
 VkPipeline pipeline(Pass kind,bool direct=false){
  if(leaving)throw std::runtime_error("Leaving");
  const bool post=kind==Pass::Post||kind==Pass::PostFast, glow=kind==Pass::Glow, depthPass=kind==Pass::Depth;
  const bool bare=withMap<0,paced=(withMap==-1||withMap==-3)&&pairs&&setRate&&!pretend;
  VkShaderModule vs=shader(post?"post.vert.spv":"street.vert.spv"),fs=depthPass?VK_NULL_HANDLE:shader(kind==Pass::PostFast?"post_fast.spv":post?"post.frag.spv":glow?"traffic.frag.spv":
     kind==Pass::Road?bare?"bare_road.spv":"rt_road.spv":kind==Pass::Solid?bare?"bare_solid.spv":"rt_solid.spv":kind==Pass::Water?bare?"bare_water.spv":"rt_water.spv":kind==Pass::Land?"bare_land.spv":kind==Pass::Wall?"bare_wall.spv":kind==Pass::Town?"bare_town.spv":kind==Pass::Control?"rt_control.spv":
     kind==Pass::SkyCopy?"skycopy.frag.spv":kind==Pass::SkyBase?"sky_base.spv":kind==Pass::Sky?"sky.spv":kind==Pass::Probe?"effect.spv":kind==Pass::RayProbe?"effect_rt.spv":kind==Pass::RaySurface?"rt.spv":"street.frag.spv");
  VkPipelineShaderStageCreateInfo stages[2]{};
  for(int j=0;j<2;j++){auto& s=stages[j];s.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;s.module=j?fs:vs;s.pName="main";s.stage=j?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;}
  const VkBool32 cached=lightCache.ready&&!direct;
  const VkBool32 constants[6]={cached,cloudPass.ready&&!direct,forCity,withMap>0,withMap>1,withMap==-3};
  const VkSpecializationMapEntry entry[6]={{5,5*sizeof(VkBool32),sizeof(VkBool32)},{4,4*sizeof(VkBool32),sizeof(VkBool32)},{0,0,sizeof(VkBool32)},{1,sizeof(VkBool32),sizeof(VkBool32)},{2,2*sizeof(VkBool32),sizeof(VkBool32)},{3,3*sizeof(VkBool32),sizeof(VkBool32)}};
  const VkSpecializationInfo special{6,entry,sizeof(constants),constants};
  if(!post&&!glow&&!depthPass&&kind!=Pass::SkyCopy)stages[1].pSpecializationInfo=&special;
  VkVertexInputBindingDescription bind{0,sizeof(V),VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription attr[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32_UINT,12},{2,0,VK_FORMAT_R32G32B32_SFLOAT,16},{3,0,VK_FORMAT_R32_UINT,28}};
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if(!post){vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&bind;vi.vertexAttributeDescriptionCount=4;vi.pVertexAttributeDescriptions=attr;}
  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
  VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.lineWidth=1;rs.polygonMode=VK_POLYGON_MODE_FILL;
  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
  VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=ds.depthWriteEnable=!post;ds.depthCompareOp=VK_COMPARE_OP_GREATER_OR_EQUAL; // Depth runs from 1 near to 0 far: ground and water stay apart from any height.
  // Reuse prepass depth without rewriting it. Retain the original
  // GREATER_OR_EQUAL test to avoid holes at near-equal depths.
  if(!bare&&(kind==Pass::Road||kind==Pass::Solid||kind==Pass::Control)||
     kind==Pass::Sky||kind==Pass::SkyBase||kind==Pass::SkyCopy)ds.depthWriteEnable=false;
  VkPipelineColorBlendAttachmentState blend{};blend.colorWriteMask=depthPass?0:15;
  if(glow){
   ds.depthWriteEnable=false;
   blend.blendEnable=true;blend.srcColorBlendFactor=VK_BLEND_FACTOR_ONE;
   blend.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
   blend.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE;blend.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  }
  VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};bs.attachmentCount=1;bs.pAttachments=&blend;
  VkDynamicState dyn[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR,VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR};
  VkPipelineDynamicStateCreateInfo dyns{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dyns.dynamicStateCount=paced?3:2;dyns.pDynamicStates=dyn;
  VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};info.stageCount=depthPass?1:2;info.pStages=stages;info.pVertexInputState=&vi;info.pInputAssemblyState=&ia;
  info.pViewportState=&vp;info.pRasterizationState=&rs;info.pMultisampleState=&ms;info.pDepthStencilState=&ds;info.pColorBlendState=&bs;info.pDynamicState=&dyns;
  info.layout=post?screenLayout:layout;info.renderPass=post?present:pass;
  VkPipelineFragmentShadingRateStateCreateInfoKHR rate{VK_STRUCTURE_TYPE_PIPELINE_FRAGMENT_SHADING_RATE_STATE_CREATE_INFO_KHR};
  // Waves blur what they mirror, so the river takes one sample for four pixels.
  rate.fragmentSize={2,kind==Pass::Water?2u:1u};rate.combinerOps[0]=rate.combinerOps[1]=VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
  if(pairs&&!pretend&&(bare||kind==Pass::Road&&withMap>1||kind==Pass::Solid&&withMap>2||kind==Pass::Water&&withMap>1))info.pNext=&rate;
  VkPipeline result;CK(vkCreateGraphicsPipelines(dev,pipelineCache,1,&info,nullptr,&result));
  vkDestroyShaderModule(dev,vs,nullptr);vkDestroyShaderModule(dev,fs,nullptr);return result;
 }
 void uploadClouds(){
  VkSamplerCreateInfo sam{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sam.minFilter=sam.magFilter=VK_FILTER_LINEAR;sam.addressModeU=sam.addressModeV=sam.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  CK(vkCreateSampler(dev,&sam,nullptr,&sampler));
  sam.addressModeU=sam.addressModeV=sam.addressModeW=VK_SAMPLER_ADDRESS_MODE_REPEAT;
  CK(vkCreateSampler(dev,&sam,nullptr,&cloudSampler));
  constexpr uint32_t dim=128,voxels=dim*dim*dim,bytes=voxels*4;
  constexpr uint32_t greenOffset=bytes,lightOffset=greenOffset+voxels,beamOffset=lightOffset+2*voxels;
  erosion=image(VK_FORMAT_R8_UNORM,false,dim);
  lightField=image(VK_FORMAT_R8G8_UNORM,false,dim);
  clouds=image(VK_FORMAT_R8G8B8A8_UNORM,false,dim);
  static_assert(dim==BeamLayers::side);
  VkFormatProperties support{};
  vkGetPhysicalDeviceFormatProperties(gpu,VK_FORMAT_R16_UNORM,&support);
  const auto needed=VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT|VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
  const bool available=(support.optimalTilingFeatures&needed)==needed;
  const uint32_t edge=available?dim:1;
  beam=image(available?VK_FORMAT_R16_UNORM:VK_FORMAT_R8G8B8A8_UNORM,false,0,edge,BeamLayers::count);
  Buf staging=buffer(beamOffset+BeamLayers::texels*sizeof(uint16_t),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,true);
  try{
   AAsset* data=AAssetManager_open(files,"clouds.bin",AASSET_MODE_BUFFER);
   if(!data)throw std::runtime_error("Missing clouds.bin");
   bool ok=AAsset_getLength(data)==bytes&&AAsset_read(data,staging.ptr,bytes)==bytes;
   AAsset_close(data);
   if(!ok)throw std::runtime_error("Invalid cloud volume");
   auto* pixels=static_cast<uint8_t*>(staging.ptr);
   if(available)BeamLayers::build(pixels,reinterpret_cast<uint16_t*>(pixels+beamOffset));
   else memset(pixels+beamOffset,0,16);
   // BeamLayers consumes the XYZ asset. Only the three 3D textures use XZY.
   horizontalCloudSlices(pixels,dim);
   splitCloudChannels(pixels,voxels,pixels+greenOffset,pixels+lightOffset);
   cb=flight[0].commands;
   begin();
   VkImageMemoryBarrier change{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
   change.srcQueueFamilyIndex=change.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
   auto upload=[&](VkImage dst,uint32_t offset,VkExtent3D extent,unsigned layers=1){
    change.image=dst;change.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,layers};
    change.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;change.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    change.srcAccessMask=0;change.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&change);
    VkBufferImageCopy part{};part.bufferOffset=offset;
    part.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,layers};part.imageExtent=extent;
    vkCmdCopyBufferToImage(cb,staging.b,dst,change.newLayout,1,&part);
    change.oldLayout=change.newLayout;change.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    change.srcAccessMask=change.dstAccessMask;change.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&change);
   };
   upload(beam.im,beamOffset,{edge,edge,1},BeamLayers::count);
   upload(clouds.im,0,{dim,dim,dim});
   upload(erosion.im,greenOffset,{dim,dim,dim});
   upload(lightField.im,lightOffset,{dim,dim,dim});
   // The first frame rejects history but its descriptor must have a legal layout.
   change.image=target[1].im;change.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;
   change.srcAccessMask=0;
   vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&change);
   // Benchmark A binds the reflection pipeline without drawing this image first.
   if(skyImage.im){
    change.image=skyImage.im;
    vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&change);
   }
   initLightCache();
   lightBarrier(VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,0,VK_ACCESS_SHADER_READ_BIT,
                VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
   CK(vkEndCommandBuffer(cb));
   VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cb;
   CK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));CK(vkQueueWaitIdle(queue));
  }catch(...){drop(staging);throw;}
  drop(staging);
 }
 void descriptors(){
  VkDescriptorPoolSize poolSizes[]={{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,15},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,2},{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}};
  VkDescriptorPoolCreateInfo p{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};p.maxSets=3;p.poolSizeCount=rt?4:2;p.pPoolSizes=poolSizes;
  CK(vkCreateDescriptorPool(dev,&p,nullptr,&descPool));
  for(int i=0;i<2;i++){
   auto& setLayout=i?texLayout:rtLayout;
   // Bindings 2-5, 7 and 8 are present on all scene devices. Only expose 0, 1 and 6 with RayQuery.
   const bool accel=!i&&rt;
   VkDescriptorSetLayoutBinding bindings[]={
    {i?0u:2u,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {i?1u:3u,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {i?2u:4u,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {5,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {7,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {8,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {9,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {10,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {0,VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {6,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {11,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
    {12,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}};
   VkDescriptorSetLayoutCreateInfo l{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};l.bindingCount=i?3:accel?13:8;
   l.pBindings=bindings;
   CK(vkCreateDescriptorSetLayout(dev,&l,nullptr,&setLayout));
   VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
   alloc.descriptorPool=descPool;alloc.descriptorSetCount=1;alloc.pSetLayouts=&setLayout;
   if(i){
    for(int j=0;j<2;j++){
     CK(vkAllocateDescriptorSets(dev,&alloc,&texSet[j]));
    }
    bindTargets();
   }else{
   CK(vkAllocateDescriptorSets(dev,&alloc,&rtSet));
   VkDescriptorImageInfo imageInfo{cloudSampler,clouds.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkWriteDescriptorSetAccelerationStructureKHR as{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};as.accelerationStructureCount=1;as.pAccelerationStructures=&tlas.h;
   VkDescriptorBufferInfo sb{town.b,0,VkDeviceSize(Stream::readable)*sizeof(V)};
   VkDescriptorImageInfo beamInfo{cloudSampler,beam.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo erosionInfo{cloudSampler,erosion.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo lightInfo{cloudSampler,lightField.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo depthInfo{lightCache.sampler,lightCache.depth.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo shaftInfo{lightCache.sampler,lightCache.shaft.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo skyInfo{sampler,skyImage.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorImageInfo historyInfo{cloudSampler,cloudPass.all,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
   VkDescriptorBufferInfo viewInfo{cloudPass.view.b,0,VK_WHOLE_SIZE};
   VkDescriptorImageInfo sunInfo{sunMap.sampler,sunMap.all,VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
   VkDescriptorBufferInfo sunBlock{sunMap.data.b,0,sizeof(SunMap::Block)};
   VkWriteDescriptorSet writes[13]{};
   for(unsigned j=0;j<l.bindingCount;j++){
    auto& w=writes[j];w.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;w.dstSet=rtSet;
    w.dstBinding=bindings[j].binding;w.descriptorType=bindings[j].descriptorType;w.descriptorCount=1;
   }
   writes[0].pImageInfo=&imageInfo;writes[1].pImageInfo=&beamInfo;
   writes[2].pImageInfo=&erosionInfo;writes[3].pImageInfo=&lightInfo;
   writes[4].pImageInfo=&depthInfo;writes[5].pImageInfo=&shaftInfo;
   writes[6].pImageInfo=&historyInfo;writes[7].pBufferInfo=&viewInfo;
   writes[8].pNext=&as;writes[9].pBufferInfo=&sb;writes[10].pImageInfo=&skyInfo;
   writes[11].pImageInfo=&sunInfo;writes[12].pBufferInfo=&sunBlock;
   vkUpdateDescriptorSets(dev,l.bindingCount,writes,0,nullptr);
   }
   VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame)};
   VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.setLayoutCount=1;li.pSetLayouts=&setLayout;li.pushConstantRangeCount=1;li.pPushConstantRanges=&range;
   CK(vkCreatePipelineLayout(dev,&li,nullptr,i?&screenLayout:&layout));
  }
 }
 // The real city is read during the opening, on a thread of its own. Whoever
 // needs it earlier waits for the rest.
 std::thread reader;
 void readAhead(){
  if(mapRead)return;
  reader=std::thread([this]{
#ifdef __ANDROID__
   setpriority(PRIO_PROCESS,0,2);
#endif
   try{
    if(readCity()&&!leaving){
     Real::warm(Real::city());
     // The streets where the last visit began, ready to be handed over.
     const auto& all=Real::city().places;const auto p=all[size_t(known.spot)<all.size()?known.spot:0];
     if(!leaving)Real::skyline().build(Real::city(),130000,Stream::grid(p[0]),Stream::grid(p[1]));
     for(const auto& t:Stream::layout(Stream::grid(p[0]),Stream::grid(p[1]),{},Real::Region,0).chunks){if(leaving)break;Real::foresee(t);}
    }
   }catch(const std::exception&){}
   mapRead=true;});
 }
 bool openCity(){
  if(reader.joinable())reader.join();
  const bool fresh=worldFresh.exchange(false);
  if(Real::city().ready&&(Real::city().id!=townWanted||fresh)){
   // Another town: nobody may still be reading the old one.
   cache.quiet();if(skylineWork.valid())skylineWork.get();skylineNext=false;
   Real::skyline().verts.clear();distantReady=false;toppled.gone.clear();toppled.stale=true;sim.stands=nullptr;
   {auto& f=Real::foreseen();std::lock_guard<std::mutex> hold(f.lock);f.tiles.clear();}
   Real::city().ready=false;cache.old=false;
   if(townWanted!=WorldTown)world().end();
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Town %d",townWanted.load());
  }
  return readCity();
 }
 // A town that was fetched, handed over by the display.
 struct Pack {int id;std::vector<uint8_t> city,rail;std::vector<float> places;};
 // The home panel, for the pane of glass post.frag draws behind it: left edge
 // and height as parts of the screen; 0 when it is not on show.
 static inline std::atomic<float> glassPane{0};
 static inline std::mutex packLock;static inline std::unique_ptr<Pack> pack;static inline std::atomic<int> townWanted{0};
 // The town number of the world made from map tiles (WorldStream.h).
 static constexpr int WorldTown=1000;static inline std::atomic<bool> worldFresh{false};
 int unseen=0;bool farStale=false;std::future<void> scrapped;
 // Going over from one map to another while driving (World.java): where to set
 // the car down, in the new map's metres. Speed, height and course stay.
 static inline std::mutex hopLock;static inline bool hopping=false,hopCarry=false;static inline float hopX=0,hopZ=0;
 // Puts a newly built piece of the world in place of the old one, once nobody
 // is reading that.
 void turnWorld(){
  auto& w=world();if(touring||!sim.real()||!Real::city().ready||Real::city().id!=WorldTown||!w.on())return;
  auto& c=Real::city();
  const float f=std::sin(sim.heading),g=std::cos(sim.heading);
  if(!w.tick(c,sim.x,sim.z,(sim.body.u*f+sim.body.w*g)*hasten*sim.stretch,(sim.body.u*g-sim.body.w*f)*hasten*sim.stretch))return;
  if(!cache.idle())return;
  if(skylineWork.valid()){if(skylineWork.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;skylineWork.get();}
  skylineNext=false;
  auto q=std::move(w.ready);Real::City& next=*q->made->city;
  const Atlas::Frame from{c.originLon,c.originLat},to{next.originLon,next.originLat};
  const bool moved=from.lon!=to.lon||from.lat!=to.lat||c.level!=next.level;
  const float dx=moved?to.x(from.lonAt(sim.x/Real::Wide))*Real::Wide-sim.x:0.f;
  const float dz=moved?to.z(from.latAt(sim.z/Real::Wide))*Real::Wide-sim.z:0.f;
  const float dy=(c.level-next.level)*Real::Tall;
  w.took(*q);next.version=c.version+1;
  std::swap(c,next);Real::adopt(std::move(q->share),c.version);
  {auto& f_=Real::foreseen();std::lock_guard<std::mutex> hold(f_.lock);f_.tiles.clear();}
  // The old city is large: it is let go elsewhere.
  scrapped=std::async(std::launch::async,[old=std::move(q->made)]()mutable{old.reset();});
  sim.stands=nullptr;toppled.stale=true;
  if(moved){toppled.gone.clear();cache.quiet();Real::skyline().verts.clear();distantReady=false;}
  else{cache.old=true;farStale=true;}
  sim.realMoved(dx,dy,dz);
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","World %.4f %.4f: %zu houses, %zu points%s",c.originLat,c.originLon,c.buildings.size(),c.points.size(),moved?", new frame":"");
 }
 bool readCity(){
  if(Real::city().ready)return true;
  if(townWanted==WorldTown){
   if(auto q=world().first()){
    Real::city().settle(0,nullptr,0);const uint32_t version=Real::city().version+1;
    scrapped=std::async(std::launch::async,[old=std::make_unique<Real::City>(std::move(Real::city()))]()mutable{old.reset();}); // Large: let go elsewhere.
    Real::city()=std::move(*q->made->city);Real::city().version=version;Real::adopt(std::move(q->share),version);
    Real::rails().tracks.clear();return true;
   }
   __android_log_print(ANDROID_LOG_ERROR,"NeonDrive","The world cannot be made: tiles missing");
   townWanted=0;world().end();
  }
  {
   std::unique_ptr<Pack> next;{std::lock_guard<std::mutex> hold(packLock);next=std::move(pack);}
   if(next&&next->id&&next->id==townWanted){
    Real::city().settle(next->id,next->places.data(),next->places.size());
    if(!Real::rails().load(next->rail.data(),next->rail.size()))Real::rails().tracks.clear();
    if(Real::city().id&&Real::city().load(next->city.data(),next->city.size()))return true;
    __android_log_print(ANDROID_LOG_ERROR,"NeonDrive","Town %d cannot be read",next->id);
   }
   townWanted=0;Real::city().settle(0,nullptr,0);
  }
  AAsset* data=AAssetManager_open(files,"yuzhong.bin",AASSET_MODE_BUFFER);if(!data)return false;
  std::vector<uint8_t> bytes(size_t(AAsset_getLength(data)));
  const bool ok=AAsset_read(data,bytes.data(),bytes.size())==int(bytes.size());AAsset_close(data);
  if(AAsset* more=AAssetManager_open(files,"yuzhong-rail.bin",AASSET_MODE_BUFFER)){
   std::vector<uint8_t> rail(size_t(AAsset_getLength(more)));
   if(AAsset_read(more,rail.data(),rail.size())!=int(rail.size())||!Real::rails().load(rail.data(),rail.size()))Real::rails().tracks.clear();
   AAsset_close(more);
  }
  return ok&&Real::city().load(bytes.data(),bytes.size());
 }
 VkExtent2D sceneExtent(int height)const{
  if(height<=0||size.height<=uint32_t(height))return size;
  return {uint32_t((uint64_t(size.width)*height/size.height+1)&~1ull),uint32_t(height)};
 }
 void makeTargets(){
  depth=image(VK_FORMAT_D32_SFLOAT,true);
  for(int i=0;i<2;i++){
   target[i]=image(VK_FORMAT_R8G8B8A8_UNORM,false);
   VkImageView tv[]={target[i].view,depth.view};
   fb[i]=framebuf(pass,tv,2,internal);
  }
 }
 void makeSky(){
  skyImage=image(VK_FORMAT_R8G8B8A8_UNORM,false);
  VkImageView sv[]={skyImage.view,depth.view};
  skyFb=framebuf(pass,sv,2,internal);
 }
 void bindTargets(){
  for(int j=0;j<2;j++){
   VkDescriptorImageInfo info[3]{};VkWriteDescriptorSet write[3]{};
   for(int k=0;k<3;k++){
    info[k]={sampler,k==2?glowPass.view:target[j^k].view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    write[k].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;write[k].dstSet=texSet[j];
    write[k].dstBinding=k;write[k].descriptorCount=1;write[k].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write[k].pImageInfo=&info[k];
   }
   vkUpdateDescriptorSets(dev,3,write,0,nullptr);
  }
 }
 // Another size for the scene: only the pictures it is drawn into are made
 // anew. Shaders, city and drive stay, so nobody notices but the clock.
 void resizeScene(int height){
  renderHeight=height;const VkExtent2D want=sceneExtent(height);
  if(want.width==internal.width&&want.height==internal.height)return;
  CK(vkDeviceWaitIdle(dev));
  auto lose=[&](Img& i){vkDestroyImageView(dev,i.view,nullptr);vkDestroyImage(dev,i.im,nullptr);vkFreeMemory(dev,i.mem,nullptr);i={};};
  for(auto& f:fb){vkDestroyFramebuffer(dev,f,nullptr);f=VK_NULL_HANDLE;}
  vkDestroyFramebuffer(dev,skyFb,nullptr);skyFb=VK_NULL_HANDLE;const bool sky=skyImage.im!=VK_NULL_HANDLE;
  lose(target[0]);lose(target[1]);lose(depth);if(sky)lose(skyImage);
  auto& g=glowPass;vkDestroyFramebuffer(dev,g.target,nullptr);g.target=VK_NULL_HANDLE;vkDestroyImageView(dev,g.view,nullptr);vkDestroyImage(dev,g.image,nullptr);vkFreeMemory(dev,g.memory,nullptr);
  internal=want;makeTargets();if(sky)makeSky();initGlowImage();if(g.pass)g.target=framebuf(g.pass,&g.view,1,g.extent);
  bindTargets();
  if(sky&&rt){VkDescriptorImageInfo info{sampler,skyImage.view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=rtSet;w.dstBinding=6;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;w.pImageInfo=&info;vkUpdateDescriptorSets(dev,1,&w,0,nullptr);}
  // Both are named by descriptors before they are first drawn.
  VkCommandBuffer kept=cb;cb=flight[0].commands;CK(vkResetCommandBuffer(cb,0));
  VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;CK(vkBeginCommandBuffer(cb,&bi));
  VkImageMemoryBarrier change{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};change.srcQueueFamilyIndex=change.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;change.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  change.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;change.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;change.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  for(VkImage im:{target[0].im,target[1].im,skyImage.im})if(im){change.image=im;vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&change);}
  CK(vkEndCommandBuffer(cb));VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cb;
  CK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));CK(vkQueueWaitIdle(queue));cb=kept;
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Scene now %ux%u",internal.width,internal.height);
 }
 // What the clock of this phone has said about the ways to draw, and where in
 // Chongqing the last visit began. Kept for the next start.
 struct Known {uint32_t magic=0,build=0,vendor=0,device=0;int way[2]{-1,-1};float cost[2][4]{};int spot=0;} known;
 bool learnt[2]{};
 void recall(uint32_t vendor,uint32_t device){
  Known k;if(!cachePath.empty())if(FILE* f=fopen((cachePath+".way").c_str(),"rb")){if(fread(&k,sizeof(k),1,f)!=1)k={};fclose(f);}
  const bool mine=k.magic==0x4e445759&&k.build==PipelineStore::build&&k.vendor==vendor&&k.device==device;
  known=mine?k:Known{};known.magic=0x4e445759;known.build=PipelineStore::build;known.vendor=vendor;known.device=device;
  known.spot=std::clamp(k.magic==0x4e445759?k.spot:0,0,int(std::size(Real::Places))-1);
 }
 void note(){
  for(int c=0;c<2;c++){auto& q=choices[c];if(learnt[c]||!q.settled())continue;learnt[c]=true;known.way[c]=q.now();for(int i=0;i<4;i++)known.cost[c][i]=q.cost(i);writeKnown();}
 }
 void writeKnown()const{if(cachePath.empty())return;if(FILE* f=fopen((cachePath+".way").c_str(),"wb")){fwrite(&known,sizeof(known),1,f);fclose(f);}}
 void init(ANativeWindow* w,AAssetManager* am,bool tryRT,bool tryPairs=true){
  window=w;files=am;sim.reset();startDone=mapRead?100:20;warmDone=0;
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.pApplicationName="NeonDrive";
  uint32_t ver=0;CK(vkEnumerateInstanceVersion(&ver));app.apiVersion=std::min(ver,VK_API_VERSION_1_2);
  const char* ie[]={"VK_KHR_surface","VK_KHR_android_surface"};
  VkInstanceCreateInfo ii{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ii.pApplicationInfo=&app;ii.enabledExtensionCount=2;ii.ppEnabledExtensionNames=ie;
  CK(vkCreateInstance(&ii,nullptr,&instance));VkAndroidSurfaceCreateInfoKHR ai{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR};ai.window=w;CK(vkCreateAndroidSurfaceKHR(instance,&ai,nullptr,&surface));
  uint32_t n=0;CK(vkEnumeratePhysicalDevices(instance,&n,nullptr));if(!n)throw std::runtime_error("Vulkan GPU missing");
  std::vector<VkPhysicalDevice> gs(n);CK(vkEnumeratePhysicalDevices(instance,&n,gs.data()));gpu=gs[0];
  VkPhysicalDeviceProperties prop;vkGetPhysicalDeviceProperties(gpu,&prop);model=prop.deviceName;
  vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,nullptr);std::vector<VkQueueFamilyProperties> queues(n);vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,queues.data());
  for(family=0;family<n;family++){VkBool32 ok;CK(vkGetPhysicalDeviceSurfaceSupportKHR(gpu,family,surface,&ok));if(ok&&(queues[family].queueFlags&VK_QUEUE_GRAPHICS_BIT))break;}
  if(family==n)throw std::runtime_error("No Vulkan surface queue");
  CK(vkEnumerateDeviceExtensionProperties(gpu,nullptr,&n,nullptr));std::vector<VkExtensionProperties> list(n);CK(vkEnumerateDeviceExtensionProperties(gpu,nullptr,&n,list.data()));
  const char* ext[]={"VK_KHR_swapchain","VK_KHR_ray_query","VK_KHR_acceleration_structure","VK_KHR_deferred_host_operations","VK_KHR_fragment_shading_rate"};
  rt=tryRT&&prop.apiVersion>=VK_API_VERSION_1_2&&app.apiVersion>=VK_API_VERSION_1_2&&(queues[family].queueFlags&VK_QUEUE_COMPUTE_BIT);
  for(int i=0;i<4;i++){const auto e=ext[i];bool has=false;for(auto& item:list)has|=!strcmp(e,item.extensionName);rt&=has;}
  VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
  VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
  VkPhysicalDeviceBufferDeviceAddressFeatures ba{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES};
  if(rt){
   VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
   features.pNext=&ba;ba.pNext=&as;as.pNext=&rq;vkGetPhysicalDeviceFeatures2(gpu,&features);
   rt=rq.rayQuery&&as.accelerationStructure&&ba.bufferDeviceAddress;
   ba.bufferDeviceAddressCaptureReplay=ba.bufferDeviceAddressMultiDevice=VK_FALSE;
   as.accelerationStructureCaptureReplay=as.accelerationStructureHostCommands=as.accelerationStructureIndirectBuild=as.descriptorBindingAccelerationStructureUpdateAfterBind=VK_FALSE;
  }
  rays=rt?2:0;
  VkPhysicalDeviceFragmentShadingRateFeaturesKHR fsr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR};
  // On its own: until 1.81 a start that had to do without ray tracing lost this as well.
  if(tryPairs&&prop.apiVersion>=VK_API_VERSION_1_2&&app.apiVersion>=VK_API_VERSION_1_2){
   for(auto& item:list)pairs|=!strcmp(ext[4],item.extensionName);
   if(pairs){VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};features.pNext=&fsr;vkGetPhysicalDeviceFeatures2(gpu,&features);pairs=fsr.pipelineFragmentShadingRate;}
   fsr.primitiveFragmentShadingRate=fsr.attachmentFragmentShadingRate=VK_FALSE;fsr.pNext=nullptr;
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Paired shading %s",pairs?"available":"unavailable");
  }
  float priority=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=family;qi.queueCount=1;qi.pQueuePriorities=&priority;
  const char* few[]={ext[0],ext[4]};
  VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};di.queueCreateInfoCount=1;di.pQueueCreateInfos=&qi;di.enabledExtensionCount=rt?pairs?5:4:pairs?2:1;di.ppEnabledExtensionNames=rt?ext:few;
  VkPhysicalDeviceFeatures drawFeatures{};
  enableDrawBatch(prop,drawFeatures,queues[family].queueFlags);
  lightStorage=(queues[family].queueFlags&VK_QUEUE_COMPUTE_BIT)&&lightFormats(gpu);
  if(lightStorage)drawFeatures.shaderStorageImageExtendedFormats=VK_TRUE;di.pEnabledFeatures=&drawFeatures;
  if(rt)di.pNext=&ba;
  if(rt&&pairs)rq.pNext=&fsr;else if(pairs)di.pNext=&fsr;
  CK(vkCreateDevice(gpu,&di,nullptr,&dev));vkGetDeviceQueue(dev,family,0,&queue);if(pairs)setRate=(PFN_vkCmdSetFragmentShadingRateKHR)vkGetDeviceProcAddr(dev,"vkCmdSetFragmentShadingRateKHR");
#ifdef HOST_VIEW
  if(getenv("PAIRS")&&!pairs){pairs=pretend=true;setRate=[](VkCommandBuffer,const VkExtent2D*,const VkFragmentShadingRateCombinerOpKHR*){};} // Everything but the rates themselves.
#endif

  recall(prop.vendorID,prop.deviceID);readAhead();
  const auto stored=PipelineStore::load(cachePath,{prop.vendorID,prop.deviceID,prop.pipelineCacheUUID});
  VkPipelineCacheCreateInfo pc{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};pc.initialDataSize=stored.size();pc.pInitialData=stored.data();
  if(vkCreatePipelineCache(dev,&pc,nullptr,&pipelineCache)!=VK_SUCCESS)pipelineCache=VK_NULL_HANDLE;
  const uint32_t bits=queues[family].timestampValidBits;
  if(bits&&bits<=64&&prop.limits.timestampPeriod>0){
   VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
   q.queryType=VK_QUERY_TYPE_TIMESTAMP;q.queryCount=marks*2;
   if(vkCreateQueryPool(dev,&q,nullptr,&clocks)!=VK_SUCCESS)clocks=VK_NULL_HANDLE;
   q.queryCount=6;if(vkCreateQueryPool(dev,&q,nullptr,&duelClock)!=VK_SUCCESS)duelClock=VK_NULL_HANDLE;
   tickMask=UINT64_MAX>>(64-bits);tickMs=prop.limits.timestampPeriod*1.e-6;
  }
  VkSurfaceCapabilitiesKHR caps;CK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
  CK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&n,nullptr));std::vector<VkSurfaceFormatKHR> formats(n);CK(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&n,formats.data()));
  sf=formats.at(0);for(auto f:formats)if(f.format==VK_FORMAT_R8G8B8A8_UNORM||f.format==VK_FORMAT_B8G8R8A8_UNORM){sf=f;break;}
  size={(uint32_t)ANativeWindow_getWidth(w),(uint32_t)ANativeWindow_getHeight(w)};
  if(caps.currentExtent.width!=UINT32_MAX){size=caps.currentExtent;if(size.height>size.width&&ANativeWindow_getWidth(w)>ANativeWindow_getHeight(w))std::swap(size.width,size.height);}
  internal=sceneExtent(renderHeight);
  VkSwapchainCreateInfoKHR sc{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};sc.surface=surface;sc.minImageCount=std::max(3u,caps.minImageCount);
  if(caps.maxImageCount)sc.minImageCount=std::min(sc.minImageCount,caps.maxImageCount);
  sc.imageFormat=sf.format;sc.imageColorSpace=sf.colorSpace;sc.imageExtent=size;sc.imageArrayLayers=1;sc.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  sc.preTransform=(caps.supportedTransforms&VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)?VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR:caps.currentTransform;
  sc.compositeAlpha=(caps.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)?VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR:VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
  sc.presentMode=VK_PRESENT_MODE_FIFO_KHR;sc.clipped=VK_TRUE;CK(vkCreateSwapchainKHR(dev,&sc,nullptr,&swap));
  CK(vkGetSwapchainImagesKHR(dev,swap,&n,nullptr));std::vector<VkImage> imgs(n);CK(vkGetSwapchainImagesKHR(dev,swap,&n,imgs.data()));
  VkSemaphoreCreateInfo sem{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};for(auto& f:flight)CK(vkCreateSemaphore(dev,&sem,nullptr,&f.acquired));
  VkFenceCreateInfo f{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};f.flags=VK_FENCE_CREATE_SIGNALED_BIT;for(auto& unit:flight)CK(vkCreateFence(dev,&f,nullptr,&unit.done));
  pass=renderpass(false);present=renderpass(true);
  if(clocks)try{
   storeScene=renderpass(false,Boundary::Store);
   loadSky=renderpass(false,Boundary::Resume);
   measureSky=renderpass(false,Boundary::Measure);
  }catch(const std::exception&){
   __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Optional sky timing unavailable");
  }
  sent.resize(n);for(uint32_t i=0;i<n;i++){views.push_back(view(imgs[i],sf.format));fbs.push_back(framebuf(present,&views.back(),1,size));CK(vkCreateSemaphore(dev,&sem,nullptr,&sent[i]));}
  makeTargets();
  if(rt){
   skyFirstPass=renderpass(false,Boundary::SkyFirst);skyLastPass=renderpass(false,Boundary::SkyLast);
   shadePass=renderpass(false,Boundary::Shade);shadeStorePass=renderpass(false,Boundary::ShadeStore);
   makeSky();
  }
  VkCommandPoolCreateInfo cp{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cp.queueFamilyIndex=family;cp.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;CK(vkCreateCommandPool(dev,&cp,nullptr,&pool));
  VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=pool;ca.commandBufferCount=1;ca.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;for(auto& f0:flight)CK(vkAllocateCommandBuffers(dev,&ca,&f0.commands));
  auto usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|(rt?(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT|VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR):0);
  town=buffer(VkDeviceSize(Stream::allVertices)*sizeof(V),usage,true);
  initDrawBatch();
  vertices.reserve(Stream::dynamicSlots);
  glows.reserve(32768);
  objects.reserve(128);
  if(rt)acceleration();
  startDone=std::max(startDone.load(),150);
  uploadClouds();initCloudImages();initGlowImage();if(rt)initSunMap();descriptors();
  initCloudPipelines();initGlowPipelines();
  pipe=pipeline(Pass::Surface);screen=pipeline(Pass::Post);decal=pipeline(Pass::Glow);
  if(rt){
   rayPipe=pipeline(Pass::RaySurface);
   try{
    roadPipe=pipeline(Pass::Road);
    solidPipe=pipeline(Pass::Solid);
    waterPipe=pipeline(Pass::Water);
   }catch(const std::exception& e){
    __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Optional RT specialization unavailable: %s",e.what());
   }
  }
  if(rt){cutPictured(0);startCuts(3);endCuts();checkPictured(0);}
  skyPipe=pipeline(Pass::Sky);
  // Depth-only rasterization uses the identical vertex shader, viewport, sample count
  // and draw order. No fragment shader, ray query, extra depth image or render pass.
  if(rt){depthOnly=pipeline(Pass::Depth);skyCopy=pipeline(Pass::SkyCopy);}
  savePipelines();complete=true;
  cutCity();startCuts(2);
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","%s RayQuery=%d",model.c_str(),int(rt));
 }
 // Survives a lost surface or a rebuilt renderer while the process lives. A race
 // or benchmark returns to the drive it interrupted. It is used once, so a
 // state that cannot be drawn is not restored again and again.
 struct Session {
  bool valid=false,touring=false;int tries=0; // Times it was taken up without a drive that followed.
  Game sim,parked;Tour tour;
  int theme=0,weather=0,rays=0;
  float skyTime=0;
  Wetness wetness;
 };
 // The plain-data part of a session, as written to disk. A tour is left out:
 // its route can only be reloaded by Java.
 struct Saved {Game sim,parked;int theme,weather,rays;float skyTime;Wetness wetness;};
 void keep(Session& s)const{
  // Lost again at once, as when the screen is still changing hands: what was
  // kept is still what the player was doing. Only three failures in a row end it.
  if(!dev||frameNo<3){s.valid=s.tries>0&&s.tries<4;return;}
  s.tries=0;
  const bool race=sim.launchTest;
  const Game& now=race?beforeRace:powerRun?powerSaved:sim;
  if(bench||now.over||now.launchTest){s.valid=false;return;}
  s.sim=now;s.parked=parkedCity;s.touring=race?raceFromTour:touring;
  if(s.touring)s.tour=tour;
  s.theme=theme;s.weather=powerRun?powerWeather:weather;s.rays=rt&&(cityRays||!dressedCity)?rays:askedRays;s.skyTime=skyTime;
  s.wetness=wetness;
  if(this->race.state!=Race::Idle){s.sim.trafficLevel=raceLevel;s.sim.autoTime=raceAuto;s.weather=raceWeather;}
  s.valid=true;
 }
 void resume(Session& s){
  if(!s.valid)return;
  s.valid=false;s.tries++;
  sim=s.sim;parkedCity=s.parked;touring=s.touring;
  if(touring)tour=s.tour;
  theme=s.theme;weather=s.weather;skyTime=s.skyTime;wetness=s.wetness;
  askedRays=s.rays;if(rt)rays=s.rays;
  roadPart=-1;restoreCity=true;
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Session resumed at %.1f %.1f hour %.2f tour=%d",sim.x,sim.z,sim.hour,int(touring));
 }
 std::string memoryPath()const{return rubberPath;}
 std::string rubberPath;
 // Starts one of the city events. The hour and the weather come back after it.
 bool startRace(int kind,int number,int city,int tier,int hour,int sky){
  if(sim.launchTest||stage.id>=0||powerRun||bench)return false;
  if(touring)leaveRoute();
  if(race.state==Race::Idle){raceLevel=sim.trafficLevel;raceWeather=weather;raceAuto=sim.autoTime;}
  if(!race.begin(sim,kind,uint32_t(number),city,tier,sim.model)){endRace();return false;}
  sim.setTime(float(hour),false);weather=sky;wetness.settle(weather,skyTime,TrafficClock::daylight(sim.hour));
  Race::clearGrid(sim);race.follow(sim);restoreCity=true;
  __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Event kind=%d number=%d city=%d tier=%d length=%.0f par=%.1f",kind,number,city,tier,race.length,race.par);
  return true;
 }
 void endRace(){
  race.end();sim.setTraffic(raceLevel);weather=raceWeather;sim.setTime(sim.hour,raceAuto);
 }
 // Swaps the main body colour for the chosen one, wherever it is painted.
 void repaint(std::vector<V>& mesh,size_t first,int car){
  if(!stockPaint[car]){
   std::vector<std::pair<uint32_t,int>> seen;
   for(size_t i=first;i<mesh.size();i+=3)if(mesh[i].kind==7){
    auto it=std::find_if(seen.begin(),seen.end(),[&](const auto& s){return s.first==mesh[i].rgb;});
    if(it==seen.end())seen.push_back({mesh[i].rgb,1});else it->second++;
   }
   int most=0;for(const auto& s:seen)if(s.second>most){most=s.second;stockPaint[car]=s.first;}
  }
  if(!paint||!stockPaint[car])return;
  const uint32_t from=stockPaint[car];
  for(size_t i=first;i<mesh.size();i++)if(mesh[i].kind==7&&mesh[i].rgb==from)mesh[i].rgb=paint;
 }
 void raceScene(const Game& view,const Game& flat){
  if(race.state==Race::Idle)return;
  const auto place=[&](float x,float z,float a,float& X,float& Z){X=x;Z=z;float d=a;Bends::pose(X,Z,d,flat.regionX,flat.regionZ);return d;};
  for(int i=0;i<race.rivals;i++){
   const auto& r=race.rival[i];const auto p=race.pose(r.at,r.side);
   float X,Z;const float a=place(p.x,p.z,p.dir,X,Z),d=std::hypot(X-view.x,Z-view.z);
   if(d>420.f)continue;
   Entity e;e.type=0;e.x=X;e.z=Z;e.dir=a+r.yaw;e.speed=r.speed;e.braking=r.braking;
   if(d<130.f){
    static thread_local Game body;
    body.x=X;body.z=Z;body.angle=a+r.yaw;body.slip=0;body.lean=std::clamp(p.bend*r.speed*r.speed*.0022f,-.05f,.05f);
    body.dive=std::clamp(-r.wide*.002f,-.02f,.03f);body.wheels=std::atan(2.6f*p.bend);body.meters=float(std::fmod(r.at,4000.f));body.boosting=false;
    garageCar(body,r.model,vertices);
   }else trafficCar(e,40+i,vertices,view.clock,1);
   trafficGlow(e,1.f,glows);
  }
  if(!race.routed()||!race.active())return;
  // The next gates: two shafts of light, a line on the road and arrows where
  // the way turns.
  for(int k=race.next;k<std::min(race.gates,race.next+2);k++){
   const auto& q=race.gate[k];const bool last=k==race.gates-1,now=k==race.next;
   float X,Z;const float a=place(q.x,q.z,q.dir,X,Z),u=std::sin(a),v=std::cos(a);
   const uint32_t tint=last?0xffd166:now?0x54ffe0:0x3aa6c8;const float power=now?1.f:.42f;
   for(int s:{-1,1}){
    const float px=X+v*8.6f*s,pz=Z-u*8.6f*s;
    // Shafts face the camera, so they never turn into a line.
    const float ex=px-view.x,ez=pz-view.z,el=std::max(1.f,std::hypot(ex,ez)),rx=ez/el*.55f,rz=-ex/el*.55f;
    const float h=last?26.f:17.f;
    auto at=[&](float i,float j){glows.push_back({px+rx*i,.04f+h*j,pz+rz*i,tint,i,j,power,84});};
    at(-1,0);at(1,0);at(1,1);at(1,1);at(-1,1);at(-1,0);
   }
   auto line=[&](float i,float j){glows.push_back({X+v*8.6f*i+u*.9f*j,.032f,Z-u*8.6f*i+v*.9f*j,tint,i,j,power,last?82u:83u});};
   line(-1,-1);line(1,-1);line(1,1);line(1,1);line(-1,1);line(-1,-1);
  }
  // Arrows hang over the far side of the crossing where the way bends.
  for(int k=0;k<race.legs;k++){
   const auto& l=race.leg[k];if(!l.turn)continue;
   const float o=l.from+l.length;if(o<race.progress-12.f||o>race.progress+330.f)continue;
   const float fu=std::sin(l.dir),fv=std::cos(l.dir);
   float X,Z;const float a=place(l.x+fu*(l.length+12.5f),l.z+fv*(l.length+12.5f),l.dir,X,Z),u=std::sin(a),v=std::cos(a);
   const float big=1.f+std::clamp((std::hypot(X-view.x,Z-view.z)-45.f)/95.f,0.f,2.2f);
   const float blink=.55f+.45f*std::sin(view.clock*7.f);
   for(int j=-1;j<=1;j++){
    const float c=j*3.4f*big,lit=.55f+.45f*std::max(0.f,std::sin(view.clock*7.f-j*l.turn*1.3f));
    auto at=[&](float i,float t){glows.push_back({X+v*(c+1.6f*big*i),3.f+1.6f*big*(1.f+t),Z-u*(c+1.6f*big*i),0xff5d8f,i*l.turn,t,lit*(.8f+.2f*blink),81});};
    at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
   }
   break;
  }
 }
 std::mutex saving;bool complete=false;
 void savePipelines(){
  std::lock_guard<std::mutex> one(saving);
  size_t n=0;
  if(!pipelineCache||cachePath.empty()||vkGetPipelineCacheData(dev,pipelineCache,&n,nullptr)!=VK_SUCCESS||!n)return;
  std::vector<uint8_t> data(n);
  if(vkGetPipelineCacheData(dev,pipelineCache,&n,data.data())!=VK_SUCCESS)return;
  data.resize(n);PipelineStore::save(cachePath,data);
 }
 // Only reporting uses these pipelines and targets. Do not compile them at
 // startup for players who never enable it.
 void diagnostics(){
  if(diagnosed)return;
  diagnosed=true;
  if(measureSky&&rt&&roadPipe&&solidPipe)try{controlPipe=pipeline(Pass::Control);}catch(const std::exception& e){
   __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Reflection control unavailable: %s",e.what());
  }
  if(measureSky)try{
   baseSkyPipe=pipeline(Pass::SkyBase);
  }catch(const std::exception&){
   __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Sky control pipeline unavailable");
  }
  if(clocks)try{
   testColor=image(VK_FORMAT_R8G8B8A8_UNORM,false,0,64);
   testDepth=image(VK_FORMAT_D32_SFLOAT,true,0,64);
   VkImageView tv[]={testColor.view,testDepth.view};
   testFb=framebuf(pass,tv,2,{64,64});
   probePipe=pipeline(Pass::Probe);
   if(rt)rayProbe=pipeline(Pass::RayProbe);
  }catch(const std::exception& e){
   __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Optional GPU probe unavailable: %s",e.what());
  }
  savePipelines();
 }
 // Benchmark A evaluates every light sample directly and draws the sky last,
 // as 0.20 did. Build its pipelines before the timed run starts.
 void referencePipelines(){
  if((!lightCache.ready&&!cloudPass.ready)||skyDirect)return;
  if(rt)rayDirect=pipeline(Pass::RaySurface,true);
  surfaceDirect=pipeline(Pass::Surface,true);skyDirect=pipeline(Pass::Sky,true);
  // The cloud control must evaluate light the same way as the sky it is compared with.
  if(baseSkyPipe)baseDirect=pipeline(Pass::SkyBase,true);
  savePipelines();
 }
 int bench=0;
 // Hands-free drive for measuring power. The interrupted drive is kept.
 bool powerRun=false;
 Game powerSaved;
 int powerWeather=0;
 CombatClock combatClock;
 int64_t lastRX=0,lastRZ=0;
 std::vector<float> samples;
 float duration=0,average=0,p99=0,worst=0,miss=0,oneLow=0;
 bool filming=false;float filmBack=8.9f; // The camera goes round a moving car: the opening film.
 void render(float steering,int keys,int command,float* stats,int64_t targetRX,int64_t targetRZ,float yaw,float lift,float zoom){
  const bool travel=(command&0x40000000)!=0;
  const bool preview=(keys&16)!=0;
  int carId=(keys>>5)&15;
  const int camera=(keys>>9)&3;
  const bool photo=camera==3;
  const bool orbit=preview||photo||filming;
  const int raceChoice=command-tw_neondrive_Main_RUN_SOLO;
  const int course=command-tw_neondrive_Main_STAGE_START;
  const bool timed=course>=0&&course<3;
  if(timed||(raceChoice>=0&&raceChoice<=4)){
   if(!sim.launchTest){
    beforeRace=sim;raceFromTour=touring;
    __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Race saved %s x=%.2f z=%.2f hour=%.2f",touring?"tour":"city",sim.x,sim.z,sim.hour);
   }
   sim.model=carId;restoreCity|=touring;touring=false;bench=0;
   if(timed){
    duel=Duel{};
    stage.start(sim,course);
    history.begin(stage,sim);ghostSeen=false;
    __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Stage start id=%d car=%d length=%.1f gates=%d previous=%.3f",course,carId,stage.length,stage.count(),history.previousTime());
   }else{
    stage=Stage{};sim.standstill();
    duel.reset(sim,raceChoice?11+raceChoice:-1);
    __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Sprint start car=%d rival=%d",carId,duel.opponentId);
   }
  }else if(sim.launchTest&&command==tw_neondrive_Main_RUN_BACK){
   history.clear();sim=beforeRace;touring=raceFromTour;roadPart=-1;duel=Duel{};stage=Stage{};
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Race restored %s x=%.2f z=%.2f hour=%.2f",touring?"tour":"city",sim.x,sim.z,sim.hour);
  }else if(sim.launchTest&&stage.id<0&&command==tw_neondrive_Main_RUN_ARM){
   auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(Time::now().time_since_epoch()).count();
   duel.arm(2.f+float(ms%1101)*.001f);
  }
  const auto& sprint=duel.player;
  if(sim.model!=carId||preview!=lastPreview){
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Garage ID=%d preview=%d",carId,int(preview));
   lastPreview=preview;
  }
  sim.model=parkedCity.model=carId;
  const int stamp=command-tw_neondrive_Main_VISIT;
  const bool visiting=stamp>=0&&stamp<Scenic::slots;
  const int spot=command-tw_neondrive_Main_CHONGQING;const bool downtown=spot>=0&&spot<100;
  struct Gateway {float x,z,yaw,hour;};
  static constexpr Gateway stops[]={
   {2,-1280,0,19.5f},{1002,-566,0,14.f},{2,5308,0,8.f},
   {2,6590,0,11.f},{2,7810,0,15.5f},{-2860,6252,-Quarter,17.55f}
  };
  const int gateway=downtown?6:command-tw_neondrive_Main_DESTINATION;
  const bool exploring=gateway>=0&&(gateway<6||downtown);
  if(touring&&(exploring||visiting||command==34||travel||command==5||command==2||command==6))leaveRoute();
  if(exploring){
   bench=0;sim.cruise=true;if(sim.automatic)sim.pilotEnd();
   bool hop=false,carry=false;float hx=0,hz=0;{std::lock_guard<std::mutex> hold(hopLock);hop=hopping&&downtown;hopping=false;carry=hopCarry;hx=hopX;hz=hopZ;}
   const float went=sim.body.u,turned=sim.heading,hour=sim.hour;const bool flying=sim.airborne&&sim.gliding;
   const float above=hop&&flying&&Real::city().ready?sim.alt-Real::city().terrain(sim.x,sim.z):0.f;
   const bool city=gateway==6&&openCity();
   const auto& there=Real::city().places;const std::array<float,5> place=downtown&&!there.empty()?there[size_t(spot)<there.size()?spot:0]:std::array<float,5>{};
   const Gateway dest=downtown?Gateway{place[0],place[1],place[2],place[3]}:stops[gateway];
   float px=dest.x,pz=dest.z,pa=dest.yaw;
#ifdef HOST_VIEW
   const char* at=getenv("AT");if(at)sscanf(at,"%f,%f,%f",&px,&pz,&pa);
#endif
   if(downtown&&known.spot!=spot){known.spot=spot;writeKnown();}
   if(gateway!=6||city)sim.teleport(px,pz,pa,city?Real::Region:0,0);
#ifdef HOST_VIEW
   if(at&&getenv("RAW")){sim.sx=sim.x=px;sim.sz=sim.z=pz;sim.heading=sim.angle=sim.track=pa;sim.alt=Real::city().terrain(px,pz)+.2f;}
#endif
   if(downtown&&city&&place[4]>0)sim.realStand(dest.x,dest.z,dest.yaw);
   sim.setTime(dest.hour,true);
   if(hop&&city&&!carry)sim.teleport(hx,hz,0,Real::Region,0),sim.setTime(dest.hour,true); // On the nearest street.
   else if(hop&&city){
    // A piece of the world that was built ahead has its middle elsewhere.
    if(Real::city().id==WorldTown){auto& w=world();const Atlas::Frame f{Real::city().originLon,Real::city().originLat};std::lock_guard<std::mutex> hold(w.lock);hx+=f.x(w.startLon)*Real::Wide;hz+=f.z(w.startLat)*Real::Wide;}
    sim.realStand(hx,hz,turned);sim.body.u=sim.speed=went;sim.setTime(hour,true);
    if(flying&&above>3.f){sim.alt+=above;sim.airborne=sim.gliding=true;sim.wing=1;}
   }
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Drive stop %d at %.1f %.1f heading %.2f hour %.2f",gateway,sim.x,sim.z,sim.angle,sim.hour);
  }
  if(visiting){
   if(sim.real())sim.teleport(2,-1280,0,0,0);
   Scenic::visit(sim,stamp);bench=0;
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Scenic visit=%d reached=%d at %.1f %.1f hour %.2f",stamp,Scenic::slot(sim),sim.x,sim.z,sim.hour);
  }
  if(command==tw_neondrive_Main_POWER_RUN){
   // The same road, hour, weather and traffic every time, so runs compare.
   if(touring)leaveRoute();
   powerSaved=sim;powerWeather=weather;powerRun=true;
   bench=0;weather=0;skyTime=0;
   sim.setTraffic(1);sim.cruise=true;sim.teleport(2,1500,0,0,0);sim.setTime(11.f,false);
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Power run start");
  }else if(powerRun&&(command==tw_neondrive_Main_POWER_END||visiting||exploring||travel||command==5)){
   if(command==tw_neondrive_Main_POWER_END){sim=powerSaved;weather=powerWeather;restoreCity=true;}
   powerRun=false;
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Power run end");
  }
  if(touring&&command==35){tour.start(sim);roadPart=-1;}
  if(travel){
   float tx=float((command>>15)&32767)*4-50000,tz=float(command&32767)*4-50000;
   const bool launchNorth=(tx==4.f||tx==0)&&tz==49800.f;
   if(launchNorth)tx=2.25f;
   const auto& plan=WorldDetail::planFor(targetRX,targetRZ);
   const bool pass=std::abs(tx-plan.passX-52.f)<3&&std::abs(tz-plan.passZ-250.f)<3;
   if(pass)tz=plan.passZ+248.f;
   float heading=launchNorth?0.f:pass?Quarter:sim.angle;
   sim.teleport(tx,tz,heading,targetRX,targetRZ);
   bench=0;
  }
  if(command==tw_neondrive_Main_NEXT_LIGHT)command=10+Scenic::nextHour(sim.hour);
  if(command==8){
   if(touring)sim.trafficLevel=(sim.trafficLevel+1)%4;
   else sim.setTraffic((sim.trafficLevel+1)%4);
  }
  if(command==7)weather=(weather+1)%4;
  if(touring){
   if(command==9){sim.phase=sim.hour;sim.autoTime=true;}
   if(command>=10&&command<=33){sim.hour=float(command-10);sim.phase=sim.hour;sim.autoTime=false;}
   if(command>=8&&command<=33)tour.sync(sim);
  }else{
   if(command==9)sim.setTime(sim.hour,true);
   if(command>=10&&command<=33)sim.setTime(float(command-10),false);
  }
  if(command==5){
   combatClock={};sim.setTime(8.f,true);skyTime=0;bench=1;samples.clear();duration=average=p99=worst=miss=oneLow=0;sim.reset(false);
  }else if(command==6){bench=0;sim.reset();}
  if(command==1)sim.reset(sim.cruise);
  if(command==2){
   if(sim.over||(sim.clock<.001f&&sim.z==-48.f&&sim.regionX==0&&sim.regionZ==0))sim.reset(!sim.cruise);
   else{
    bool loop=sim.onRing;
    sim.cruise=!sim.cruise;
    if(sim.real())sim.teleport(2,-1280,0,0,0); // Drones only fly over Neon Bay.
    else sim.teleport(sim.x,sim.z,sim.angle,sim.regionX,sim.regionZ);
    sim.onRing=loop;
   }
  }
  if(command==4&&rt&&(cityRays||!dressedCity))rays=rays?0:2;
  if((keys&tw_neondrive_Main_REFERENCE_TEST)&&command==5)referencePipelines();
  unsigned slot=frameNo++%2;
  const auto& flightFrame=flight[slot];cb=flightFrame.commands;
  VkFence fence=flightFrame.done;VkSemaphore ready=flightFrame.acquired;
  const uint32_t dynamicStart=Stream::mobileStart+slot*Stream::dynamicSlots;
  const bool measure=(keys&tw_neondrive_Main_REPORT_TIMES)!=0;
  if(measure)diagnostics();
  const auto waitStart=Time::now();
  auto ms=[](auto dt){return std::chrono::duration<float,std::milli>(dt).count();};
  waitFrame(fence);
  float waitMs=ms(Time::now()-waitStart);
  float gpuMs[18],partMs[GpuParts::Count],nearK=-1,farK=-1;std::fill_n(partMs,int(GpuParts::Count),GpuParts::absent);
  std::fill_n(gpuMs,18,-1.f);
  const uint32_t first=slot*marks;
  if(duelSide[slot]>=0){
   // Before the pictures, after them, after the scene.
   uint64_t t[3]{};const int side=duelSide[slot];duelSide[slot]=-1;
   if(vkGetQueryPoolResults(dev,duelClock,slot*3,3,sizeof(t),t,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT)==VK_SUCCESS)
    (side>>2==2?plain:choices[side>>2]).add(side&3,float(((t[2]-t[side&3&&side<8?0:1])&tickMask)*tickMs));
  }
  // Read the completed slot only. No query WAIT flag or new CPU fence.
  if(measure&&recorded[slot]&&sample[slot].ray==rays){
   uint64_t ticks[marks]{};
   if(vkGetQueryPoolResults(dev,clocks,first,sample[slot].early?marks:sample[slot].split||sample[slot].part>=0?11:10,sizeof(ticks),ticks,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT)==VK_SUCCESS){
    auto timeBetween=[&](unsigned a,unsigned b){return float(((ticks[b]-ticks[a])&tickMask)*tickMs);};
    gpuMs[0]=timeBetween(0,2);gpuMs[1]=timeBetween(2,7);gpuMs[2]=timeBetween(7,8);
    if(rays)gpuMs[3]=timeBetween(0,1);
    gpuMs[4]=timeBetween(1,2);
    // Some tile GPUs coalesce all timestamps within a render pass.
    // Don't report that as free geometry or attribute the whole pass to glows.
    if(sample[slot].part>=0){
     // 2-10 without one kind of surface, 10-5 the whole again over it.
     const float less=timeBetween(2,10),full=timeBetween(10,5);
     if(less>0&&full>0){gpuMs[15]=full;partMs[sample[slot].part]=full-less;}
     gpuMs[1]=-1;for(int i=9;i<14;i++)gpuMs[i]=-1; // Drawn twice: no time of an ordinary frame, nor of a way to draw.
    }else if(sample[slot].early){
     // Depth 2-3, sky 3-11, dynamic 11-4, world 4-5, sky copy and glows 5-7.
     // Mark 10 separates a control from its full replay on diagnostic frames.
     if(sample[slot].reflection){
      float base=timeBetween(11,10),full=timeBetween(10,5);
      if(base>0&&full>0){gpuMs[16]=base;gpuMs[17]=full;}
     }else if(sample[slot].split){
      float base=timeBetween(3,10),full=timeBetween(10,11);
      if(base>0&&full>0){
       gpuMs[14]=base;gpuMs[8]=full;gpuMs[15]=timeBetween(2,3)+timeBetween(11,5);
       gpuMs[13]=timeBetween(5,7);
      }
     }else if(reliableDrawTimes(gpuMs[1],timeBetween(11,4),timeBetween(4,5),timeBetween(3,11))){
      gpuMs[5]=timeBetween(2,3);gpuMs[6]=timeBetween(11,4);gpuMs[7]=timeBetween(4,5);
      if(!baseSkyPipe)gpuMs[8]=timeBetween(3,11);
      gpuMs[13]=timeBetween(5,7);
     }
    }else if(sample[slot].split){
     // Equal coverage, camera, depth, attachment traffic and shafts. Only
     // the main volume march differs. Report both raw values without clamping
     // the difference. Opaque shading still includes reflection misses.
     float base=timeBetween(5,10),full=timeBetween(10,6);
     if(base>0&&full>0){
      gpuMs[14]=base;gpuMs[8]=full;gpuMs[15]=timeBetween(2,5);
      gpuMs[13]=timeBetween(6,7);
     }
    }else if(reliableDrawTimes(gpuMs[1],timeBetween(3,4),timeBetween(4,5),timeBetween(5,6))){
     if(sample[slot].depth)gpuMs[5]=timeBetween(2,3);
     gpuMs[6]=timeBetween(3,4);gpuMs[7]=timeBetween(4,5);
     if(!baseSkyPipe)gpuMs[8]=timeBetween(5,6);
     gpuMs[13]=timeBetween(6,7);
    }
    if(sample[slot].effect>=0&&sample[slot].part<0)gpuMs[9+sample[slot].effect]=timeBetween(8,9);
    // From 0.64 these fields carry the measured scene: all traced, rays only
    // near the car, and that with fewer mirror rays. See Choice.h.
    if(const auto& c=choices[dressedCity];c.settled()){gpuMs[10]=c.cost(0);gpuMs[12]=c.cost(1);gpuMs[9]=c.cost(2);gpuMs[11]=c.cost(3);gpuMs[13]=float(c.now());}
   }
  }
  // Without rays the same fields carry the three ways of `plain`.
  if(measure&&recorded[slot]&&sim.real()&&sample[slot].near_>0){nearK=sample[slot].near_*.001f;farK=sample[slot].far_*.001f;}
  if(measure&&gpuMs[1]>0&&!(rt&&rays)&&sim.real()){
   if(plain.settled()){gpuMs[10]=plain.cost(0);gpuMs[12]=plain.cost(1);gpuMs[9]=plain.cost(2);gpuMs[11]=-1;gpuMs[13]=float(plain.now());}
  }
  // Sample GPU stages once a second. Frame intervals are still measured for
  // every active frame. Driver timestamp commands can disrupt tile overlap.
  recorded[slot]=measure&&clocks&&!preview&&!(keys&8)&&bench!=2&&waitStart>=nextGpuSample;
  const bool split=baseSkyPipe&&sceneTimer.split(recorded[slot]);
  sample[slot]={-1,0,0,-1,rays,false,split};
  if(recorded[slot])nextGpuSample=waitStart+std::chrono::seconds(1);
  bool previousDone=false;
  float uploadWait=0;
#ifdef HOST_VIEW
  static double cpuSum=0,cpuMost=0;static int cpuFrames=0;const auto cpuFrom=std::chrono::steady_clock::now();
#endif
  auto syncPrevious=[&](){
   if(previousDone)return;
   auto start=Time::now();
   waitFrame(flight[1-slot].done);
   uploadWait=ms(Time::now()-start);
   previousDone=true;
  };
  auto acquireStart=Time::now();
  uint32_t idx;auto result=vkAcquireNextImageKHR(dev,swap,gpuTimeout,ready,VK_NULL_HANDLE,&idx);
  if(result!=VK_SUCCESS&&result!=VK_SUBOPTIMAL_KHR)throw std::runtime_error("Swapchain changed");
  auto now=Time::now();float elapsed=last==Time::time_point{}?.016667f:std::chrono::duration<float>(now-last).count();last=now;
  const float frameMs=elapsed*1000.f;
  const bool paused=(keys&8)!=0||stage.finish>0||bench==2||(sim.over&&bench==0);
  if(bench==1&&paused){bench=0;sim.reset();}
  if(bench==1){
   if(command!=5){
    duration+=elapsed;
    samples.push_back(elapsed);
    if(elapsed>1.f/60.f)miss++;
    if(duration>=60){
     bench=2;average=samples.size()/duration;miss=100*miss/samples.size();
     std::sort(samples.begin(),samples.end());
     p99=1000*samples[(size_t)std::ceil(.99*samples.size())-1];worst=1000*samples.back();
     size_t count=(samples.size()+99)/100;
     for(size_t i=0;i<count;i++)oneLow+=samples[samples.size()-1-i];
     oneLow=count/oneLow;
     __android_log_print(ANDROID_LOG_INFO,"NeonDrive","60s: %zu frames %.2f FPS, 1%% low %.2f, P99 %.2f ms, worst %.2f ms, over %.2f%%, rays %d",samples.size(),average,oneLow,p99,worst,miss,rays);
    }
   }
   combatClock.advance(sim,duration);
   skyTime=float(combatClock.ticks)/120.f;
  }
  if(paused!=wasPaused||command==4||command==5){
   wasPaused=paused;timing.reset();elapsed=.016667f;
  }
  const bool reference=bench==1&&(keys&tw_neondrive_Main_REFERENCE_TEST)!=0;
  timing.sample(elapsed);
  sim.loose=(keys&tw_neondrive_Main_FREE_DRIVE)&&sim.cruise&&stage.id<0&&!sim.launchTest&&!touring&&!powerRun&&!bench;
  {const bool open=sim.cruise&&stage.id<0&&!sim.launchTest&&!touring&&!powerRun&&!bench&&!preview&&!photo,war=open&&(keys&tw_neondrive_Main_ARMED)&&race.state==Race::Idle,frail=(open||photo)&&(keys&tw_neondrive_Main_FRAGILE);
   if(!photo&&!preview){
    if(sim.fragile!=frail||(war&&!sim.armed))sim.repair();
    if(war&&!sim.armed)sim.kills=0;
    sim.armed=war;sim.fragile=frail;sim.ignore(open&&race.state==Race::Idle?(keys>>tw_neondrive_Main_GHOST_SHIFT)&3:0,race.state!=Race::Idle);
   }else if(preview&&sim.fragile)sim.repair();
   sim.trigger=war&&(keys&tw_neondrive_Main_GUN);sim.launch=war&&(keys&tw_neondrive_Main_ROCKET);}
  sim.stands=nullptr;if(sim.real()&&!touring){toppled.gather(cache.live);sim.stands=&toppled.stands;}
  sim.climb=int((keys&tw_neondrive_Main_RISE)!=0)-int((keys&tw_neondrive_Main_SINK)!=0);
  if(command>=tw_neondrive_Main_AUTO_DRIVE&&command<tw_neondrive_Main_AUTO_DRIVE+200&&sim.real()&&sim.loose){const int to=command-tw_neondrive_Main_AUTO_DRIVE-1;if(to<0&&sim.automatic)sim.pilotEnd();else{sim.pilotStart(to);if(to<0&&guide.on)sim.pilotTo(guide.goalX,guide.goalZ);}} // With a navigation running that is where it goes.
  // Everything runs faster while it drives by itself: asked for, and what the map loaded so far allows.
  if(command>tw_neondrive_Main_FAST&&command<=tw_neondrive_Main_FAST+8)fast=command-tw_neondrive_Main_FAST;
  // The wheel or the brake takes over at once.
  if(sim.automatic&&(!sim.real()||!sim.loose||std::abs(steering)>.28f||(keys&6)||race.state!=Race::Idle))sim.pilotEnd();
  if(!sim.automatic)fast=1;
  hasten=sim.automatic&&!paused&&!bench?ND::hurry(float(fast),sim.ahead(),sim.body.pace()*sim.stretch):1.f;
  const float run=std::min(elapsed,.12f)*hasten;
  if(!paused&&!bench){
   peopleClock+=run;
   storm.tick(run,touring||powerRun?0.f:Wetness::rainfall(weather,skyTime));
   skyTime=std::fmod(skyTime+run,Weather::period);
   const bool alone=sim.automatic;
   for(float left=run;left>0;left-=.008333333f){
    if(alone&&!sim.automatic)break; // Given back in the middle of it: from here at the usual pace.
    float dt=std::min(left,.008333333f);
    if(stage.id>=0){
     if(stage.finish>0)break;
     stage.tick(sim,dt,steering,keys&1,keys&2);
     history.sample(stage,sim);
     if(stage.finish>0)__android_log_print(ANDROID_LOG_INFO,"NeonDrive","Stage result id=%d car=%d elapsed=%.3f passed=%d missed=%d time=%.3f trap=%.1f",stage.id,carId,stage.elapsed,stage.passed,stage.missed,stage.finish,stage.trap);
    }else if(sim.launchTest){
     bool done=sprint.finish>0;
     duel.tick(sim,dt,keys&1,keys&2);
     if(!done&&sprint.finish>0&&duel.opponentId>=0)
      __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Duel reaction %.3f s, jumped=%d opponent %d time %.3f s at %.1f m",duel.reaction,int(duel.jumped),duel.opponentId,duel.rival.finish,duel.opponent.meters);
     if(!done&&sprint.finish>0)__android_log_print(ANDROID_LOG_INFO,"NeonDrive","400m result car=%d 0-100 %.3f s, 400m %.3f s @ %.1f km/h",carId,sprint.split,sprint.finish,sprint.trap);
    }else if(touring)tour.tick(sim,dt,steering,keys&1,keys&2);
    else if(powerRun)sim.handsFree(dt);
    else if(race.held())sim.step(dt,0,false,false,false);
    else if(sim.automatic)sim.pilot(dt,keys&tw_neondrive_Main_RISE,keys&tw_neondrive_Main_SINK);
    else sim.step(dt,steering,keys&1,keys&2,keys&4);
    if(race.state!=Race::Idle&&!touring&&!powerRun)race.tick(sim,dt);
   }
  }
  if(!preview){
   sim.gearbox.manual=(keys&tw_neondrive_Main_MANUAL)&&stage.id<0&&!sim.launchTest&&!touring&&!powerRun&&!bench;
   const int asked=command==tw_neondrive_Main_SHIFT_UP?1:command==tw_neondrive_Main_SHIFT_DOWN?-1:0;
   if(asked&&!paused)sim.gearbox.request(asked,std::max(0.f,sim.speed));
   if(!paused||sim.gearbox.car!=carId)sim.gearbox.tick(carId,paused?0.f:std::min(elapsed,.12f),sim.speed,(keys&1)||bench==1||powerRun);
  }
  if(!paused&&!bench)motion.tick(sim,std::min(run,.12f),powerRun?0.f:steering);
  begin();
  auto gpuStamp=[&](unsigned i){
   if(recorded[slot])vkCmdWriteTimestamp(cb,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,clocks,first+i);
  };
  if(recorded[slot]){vkCmdResetQueryPool(cb,clocks,first,marks);gpuStamp(0);}
  if(touring){
   const int part=int(tour.at/200.f);
   bool refresh=part!=roadPart;
   if(refresh){
    tourMesh(tour,part,ribbon,roadX,roadZ,theme);
    if(ribbon.empty()||ribbon.size()%3||ribbon.size()>61440)throw std::runtime_error("Route geometry");
    routeBounds.build(ribbon);
    roadVertices=uint32_t(ribbon.size());roadPart=part;
    syncPrevious();
    memcpy((V*)town.ptr+Stream::maxVertices,ribbon.data(),roadVertices*sizeof(V));
    __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Route section %d, vertices %u, progress %.1f / %.1f",part,roadVertices,tour.at,tour.length);
   }
   if(rt&&rays&&(refresh||command==4)){syncPrevious();commitRoute();}
  }
  // The same for the lamps and trees of the real city.
  bool broken=false;
  if(sim.stands){
   for(size_t i=0;i<toppled.stands.size();i++)if(toppled.stands[i].gone&&!toppled.stale){
    const auto [slot_,index]=toppled.where[i];const auto& p=toppled.tiles[slot_][index];if(toppled.gone.count(Toppled::key(p.x,p.z)))continue;
    for(const auto& t:cache.live.chunks)if(!t.lod&&t.slot==slot_){Toppled::empty((V*)town.ptr+t.offset(),p,t.x*Stream::width,t.z*Stream::width);dirty[slot_]=true;broken=true;}
    toppled.fell(p,toppled.stands[i]);
   }
   if(!paused)toppled.tick(std::min(elapsed,.12f));
  }
  // Memory that no frame on its way draws from can be written at once. Waiting
  // for the last frame here was a stutter at every new tile. Emptying a few
  // triangles that are still being drawn does no harm either: they are small,
  // and gone in the next frame.
  for(const auto& t:cache.live.chunks)slotDrawn[t.slot]=frameNo;
  turnWorld();
  // High up the camera may look over all of them: then none need be made.
  unseen=tilesSeen||!sim.gliding||sim.high<1000.f?0:std::min(unseen+1,1000);
  const bool tilesWanted=!sim.real()||unseen<30;
  bool changed=!touring&&cache.advance(sim.x,sim.z,sim.real()?sim.speed*hasten*sim.stretch:sim.speed,sim.angle,travel||timed||visiting||exploring||command==tw_neondrive_Main_POWER_RUN||command==tw_neondrive_Main_POWER_END,[this,&syncPrevious](const Stream::TileRef& t,const std::vector<V>& data){
   if(frameNo-slotDrawn[t.slot]<3)syncPrevious();
   const V* from=data.data();std::vector<V> altered;
   if(!t.lod)for(int i=std::max(0,sim.felled-Game::Posts);i<sim.felled;i++){
    const auto& post=sim.fallen[i%Game::Posts];
    if(!Felled::holds(post,t))continue;
    if(altered.empty())altered=data;
    Felled::lay(post,altered.data(),altered.size());
   }
   if(!altered.empty())from=altered.data();
   tileBounds[t.slot].build(altered.empty()?data:altered);
   {V* to=(V*)town.ptr+t.offset();for(size_t i=0;i<data.size();i++){V v=from[i];v.kind&=0xffu;to[i]=v;}}
   if(!t.lod){auto& tag=levelTags[t.slot];tag.resize(data.size()/3);for(size_t i=0;i<tag.size();i++)tag[i]=uint8_t(data[3*i].kind>>8);}
   if(!t.lod){
    if(t.rx==Real::Region){
     const float ax=t.x*Stream::width,az=t.z*Stream::width;toppled.list(t.slot,data,ax,az);
     for(const auto& p:toppled.tiles[t.slot])if(toppled.gone.count(Toppled::key(p.x,p.z)))Toppled::empty((V*)town.ptr+t.offset(),p,ax,az);
    }else toppled.tiles[t.slot].clear();
   }
   if(rt&&!t.lod){
    if(rays)configure(blas[t.slot],triangles(t.offset(),t.count),t.count/3,false);
    dirty[t.slot]=!rays;
   }
  },sim.regionX,sim.regionZ,sim.real()&&distantReady,tilesWanted,world().ready!=nullptr);
  if(changed)toppled.stale=true;
  changed|=broken;
  // Posts that were just hit leave the street, and return lying down.
  if(!touring&&!paused){
   const bool settled=felled.tick(std::min(elapsed,.12f),sim);
   if(settled||felled.seen!=sim.felled){
    std::vector<int> touched;
    auto tile=[&](const Game::Fallen& post)->const Stream::TileRef*{
     for(const auto& t:cache.live.chunks)if(t.count&&Felled::holds(post,t))return &t;
     return nullptr;
    };
    felled.seen=std::max(felled.seen,sim.felled-Game::Posts);
    for(;felled.seen<sim.felled;felled.seen++){
     const auto& post=sim.fallen[felled.seen%Game::Posts];
     if(auto* t=tile(post)){felled.take(felled.seen,post,(V*)town.ptr+t->offset(),t->count);touched.push_back(t->slot);}
    }
    for(size_t i=0;i<felled.falling.size();){
     auto& f=felled.falling[i];
     if(!felled.resting(f)){i++;continue;}
     const auto& post=sim.fallen[f.id%Game::Posts];
     if(auto* t=tile(post)){
      // Its own triangles are the empty ones left behind.
      V* v=(V*)town.ptr+t->offset();size_t next=0;
      const float bend=Felled::bend(post);
      for(size_t k=0;k+2<t->count&&next<f.mesh.size();k+=3){
       const V& m=f.mesh[next];
       if(v[k].x==m.x&&v[k].y==m.y&&v[k].z==m.z&&v[k+1].x==m.x&&v[k+1].y==m.y&&v[k+1].z==m.z){
        for(int j=0;j<3;j++)v[k+j]=Felled::turned(f.mesh[next+j],post,f.bx,f.bz,Felled::Rest,post.slide,true);
        next+=3;
       }
      }
      (void)bend;touched.push_back(t->slot);
     }
     felled.falling.erase(felled.falling.begin()+i);
    }
    for(const auto& t:cache.live.chunks)if(!t.lod&&std::find(touched.begin(),touched.end(),t.slot)!=touched.end()){
     const V* v=(V*)town.ptr+t.offset();
     std::vector<V> whole(v,v+levelTags[t.slot].size()*3);for(size_t i=0;i<whole.size();i++)whole[i].kind|=uint32_t(levelTags[t.slot][i/3])<<8;
     tileBounds[t.slot].build(whole);dirty[t.slot]=true;changed=true;
    }
   }
  }
  {const float f=std::sin(sim.heading),g=std::cos(sim.heading),fast_=hasten*sim.stretch;
   if(!touring&&sim.real()&&distantReady&&(followSkyline((sim.body.u*f+sim.body.w*g)*fast_,(sim.body.u*g-sim.body.w*f)*fast_)||rt&&rays&&horizonAt!=Stream::maxVertices))distantReady=false;} // Rays read only the first place.
  if(!touring&&sim.real()&&!distantReady){loadSkyline(syncPrevious);changed=true;}
  if(touring)distantReady=false;
  if(changed){cityPlan.reset(cache.live);sunMap.revision++;}
  if(sim.regionX!=lastRX||sim.regionZ!=lastRZ){
   lastRX=sim.regionX;lastRZ=sim.regionZ;
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Region (%lld, %lld) %s at %.2f m, %.1f km/h, tiles=%zu",
    (long long)lastRX,(long long)lastRZ,travel?"jump":"drive",sim.meters,sim.speed*3.6f,cache.live.chunks.size());
  }
  if(!touring&&rt&&rays&&(changed||command==4||restoreCity)){
   for(const auto& t:cache.live.chunks)if(!t.lod&&t.count&&dirty[t.slot]){
    configure(blas[t.slot],triangles(t.offset(),t.count),t.count/3,false);dirty[t.slot]=false;
   }
   commitScene();restoreCity=false;
  }
  float ox=touring?roadX:cache.live.ox(sim.regionX),oz=touring?roadZ:cache.live.oz(sim.regionZ);
  Game view=touring?sim:scenePose(sim);
  // A car one drives through is not drawn while it is around one's own car or
  // around the camera behind it.
  if(view.ghost==1)for(int i=0;i<view.slots;i++){
   auto& e=view.cars[i];if(e.type)continue;const float X=e.x-view.x,Z=e.z-view.z,s=std::sin(view.angle),c=std::cos(view.angle),on=X*s+Z*c,aside=std::abs(X*c-Z*s);
   if(on>-12.5f&&on<5.2f&&aside<2.6f)e.type=3;
  }
  if(preview){view.x=ox;view.z=oz;view.angle=0;view.boosting=false;view.vx=view.slip=view.lean=view.dive=view.wheels=view.look=0;view.flash=0;}
  if(preview)vertices.clear();
  else{
   view.dynamic(objects,true,true);
   if(stage.id>=0)stage.track(objects);
   else if(sim.launchTest)duel.track(objects);
   emit(objects,vertices);
  }
  const bool real=!preview&&!touring&&sim.real();wearCity(real);DrawPlan::Camera::reach=real?480.f:180.f;
  if(real)for(auto& v:vertices)v.y+=view.lift;
  const size_t playerFirst=vertices.size();
  // A shift at high revs spits a short flame, in the colour of unburnt fuel.
  // On the water and in the air the big nozzles do the work, not the exhausts.
  const bool changed_=!preview&&sim.fold()>.15f;if(changed_)view.boosting=false;
  const bool backfire=!preview&&!changed_&&!view.boosting&&view.gearbox.flame>0;
  view.boosting|=backfire;
  const size_t bodyAt=vertices.size();
  playerMesh(view,vertices,primaryCache);
  if(std::abs(view.lift)>.001f&&!preview)for(size_t i=bodyAt;i<vertices.size();i++)vertices[i].y+=view.lift;
  repaint(vertices,bodyAt,std::clamp(view.model,0,15));
  if(!preview){
   for(size_t i=bodyAt;i<vertices.size();i+=3)if(vertices[i].kind==7||vertices[i].kind==4){sim.coat=vertices[i].rgb;break;}
   WarPaint::measure(mount,view,vertices,bodyAt,view.lift);sim.muzzle=mount.hood+.11f;
#ifdef HOST_VIEW
   const auto crushFrom=std::chrono::steady_clock::now();const size_t crushWas=vertices.size();
#endif
   WarPaint::crush(vertices,bodyAt,view.x,view.lift,view.z,view.angle+view.slip,view.dents.data(),view.dented,.24f,12000,ownPress);
#ifdef HOST_VIEW
   if(getenv("STATS")&&view.dented)printf("crush %.2f ms, %zu to %zu\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-crushFrom).count(),crushWas-bodyAt,vertices.size()-bodyAt);
#endif
  }
  // Before anything is mounted: the flames are the last thing on the bare car.
  std::vector<V> jets;
  if(view.boosting&&!preview){
   const float at=view.angle+(orbit?yaw:view.look+yaw);
   const float lens[3]={view.x-6.4f*sinf(at),2.4f+(real?view.lift:0.f),view.z-6.4f*cosf(at)};
   TrafficDetail::flames(vertices,playerFirst,lens,jets,backfire?.30f+5.f*view.gearbox.flame:1.f,backfire?0xff9a4a:0x3fbfff);
  }
  if(!preview&&sim.armed&&camera!=2){
   // The barrels spin up under the trigger and run down after it.
   barrelRate+=((sim.trigger?34.f:0.f)-barrelRate)*std::min(1.f,elapsed*(sim.trigger?9.f:1.6f));barrels=std::fmod(barrels+barrelRate*std::min(elapsed,.05f),6.2831853f);
   WarPaint::arms(view,mount,vertices,view.lift+(view.model==0?Kunpeng::Pose(view).lift:0.f),barrels);
  }
  {const float pace=real?std::abs(sim.body.u):std::abs(sim.speed);const float falling=elapsed>1e-4f?(lastPace-pace)/std::min(elapsed,.12f):0.f;lastPace=pace;slowing+=(falling-slowing)*std::min(1.f,elapsed*8.f);
   if(preview||!real)spoilers.wings=0;
   spoilers.tick(elapsed,{real&&sim.gliding,real&&sim.airborne,real&&sim.soaked,sim.boat(),(keys&1)||(real&&sim.throttle),(keys&2)!=0,real?sim.climb:0,real?sim.wing:0.f,real?sim.settled:9.f,pace,slowing,real?sim.body.input:0.f});}
  // Near the ground the lights under the belly come on, and stay for a moment after touching down.
  {const float want=!preview&&real&&sim.wing>.3f?sim.gliding?ND::sat((75.f-sim.clear)/35.f):1.f:0.f;landing+=(want-landing)*std::min(1.f,elapsed*(want>landing?3.5f:.9f));if(landing<.008f)landing=0;}
  if(!preview&&(sim.fold()>0||spoilers.any())){
   const float wings=std::max(sim.wing,spoilers.wings);
   const WarPaint::Frame3 car{view.x,view.lift,view.z,std::sin(view.angle+view.slip),std::cos(view.angle+view.slip)};
   CraftGear::measure(fit,view.model,vertices,bodyAt,car);
   burn+=((!sim.gliding?wings>0?.2f:0.f:sim.boosting?1.5f:sim.throttle?1.15f:sim.climb>0?.95f:sim.climb<0?.25f:.50f)-burn)*std::min(1.f,elapsed*6.f);
   const bool whole=view.model==0; // It carries its own wings and foils: Kunpeng.h.
   if(sim.hull>0&&!whole)CraftGear::floats(vertices,car,fit,sim.hull,sim.coat,sim.body.input);
   if(wings>0&&!whole)CraftGear::wings(vertices,car,fit,wings,sim.coat,sim.body.input,burn*wings,view.clock);
   if(!whole)CraftGear::brakes(vertices,car,fit,wings,spoilers.left,spoilers.right);
   if(wings>.2f)CraftGear::belly(vertices,car,fit,landing);
   CraftGear::lean(vertices,bodyAt,car,sim.bank,sim.nose);CraftGear::lean(jets,0,car,sim.bank,sim.nose,false);
  }else burn=0;
  // Seen, but not part of the traced scene: see Game::flying.
  extras.clear();
  if(!preview){
   view.flying(objects);emit(objects,extras);if(real)for(auto& v:extras)v.y+=view.lift;
   for(const auto& r:view.rockets)if(r.life>0)WarPaint::missile(r,extras,view.clock);
  }
  if(backfire)view.boosting=false;
  const bool paired=!preview&&sim.launchTest&&duel.opponentId>=12;
  if(paired&&duel.opponent.z>=view.z-11.f)
   rivalCache.append(duel.opponent,duel.opponentId,vertices);
  if(preview){
   size_t count=vertices.size();
   for(size_t i=0;i<count;++i){
    auto m=vertices[i];m.y=-m.y-.014f;m.ny=-m.ny;m.kind+=100;
    vertices.push_back(m);
   }
  }
  // The chase camera trails the car. The bonnet camera is bolted to it.
  // While driving a finger on the picture turns it around the car: yaw, and how high.
  const float around=orbit?0.f:yaw,above=orbit?0.f:std::max(-.9f,lift-2.2f);
  float a=view.angle+(orbit?yaw:(camera==2?view.slip:view.look)+around),sa=sinf(a),ca=cosf(a);
  float dxCam=sa,dzCam=ca;
  int traffic=0;glows.clear();glows.insert(glows.end(),jets.begin(),jets.end());
  // All of this stands at its true height already.
  if(const float wings=std::max(sim.wing,spoilers.wings);!preview&&real&&wings>0){
   const WarPaint::Frame3 car{view.x,view.lift,view.z,std::sin(view.angle+view.slip),std::cos(view.angle+view.slip)};
   const float from[3]={view.x-8.f*sa,view.lift+3.4f+above,view.z-8.f*ca}; // Where the eye is, also when it is turned around the car.
   const CraftGear::P nozzle=Kunpeng::nozzleEnd(Kunpeng::Pose(view));
   // Through the sound barrier the flame of the three-way car becomes a row of shock diamonds.
   const float beyond=view.model==0?ND::sat((sim.mach()-1.f)/.06f):0.f;
   CraftGear::burners(glows,car,fit,wings,burn*wings*(1.f-.75f*beyond),view.clock,sim.bank,sim.nose,from,view.model==0?&nozzle:nullptr);
   CraftGear::diamonds(glows,car,nozzle,beyond,burn,sim.high,view.clock,sim.bank,sim.nose,from);
  }
  // Tests always start on the same road surface.
  // Leaving the event's city by any other way ends it.
  if(race.state!=Race::Idle&&(touring||powerRun||sim.launchTest||stage.id>=0||bench||travel||exploring||visiting||!sim.cruise)){
   race.end();sim.trafficLevel=raceLevel;weather=raceWeather;sim.autoTime=raceAuto;
  }
  raceScene(view,sim);
  if(underglow&&!touring&&(!orbit||preview||photo)){
   const float s=sinf(view.angle+view.slip),c=cosf(view.angle+view.slip);
   auto at=[&](float i,float j){glows.push_back({view.x+c*2.6f*i+s*4.1f*j,.030f+view.lift,view.z-s*2.6f*i+c*4.1f*j,underglow,i,j,1.f,80});};
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
  }
  const bool measured=bench||powerRun||stage.id>=0||sim.launchTest;
  // Marks, smoke and spray are made for level ground. Set them on the hills.
  auto settle=[&](size_t from){
   if(!real)return;
   const auto& c=Real::city();float y=0;
   for(size_t i=from;i<glows.size();i++){
    auto& v=glows[i];const bool flat=v.kind==93||v.kind==85||v.kind==19;
    if(flat||(i-from)%3==0){{const auto q=c.ground(v.x,v.z,view.lift+.6f,2.5f);y=q.wet&&!c.open?0.f:q.y;}if(std::abs(y-view.lift)>9.f)y=view.lift;}
    v.y+=y;
   }
  };
  if(!wetness.ready||(measured&&!wasMeasured))wetness.settle(weather,skyTime,TrafficClock::daylight(sim.hour));
  else if(!paused)wetness.tick(std::min(elapsed,.12f),Wetness::rainfall(weather,skyTime),Weather::coverage(weather,skyTime),TrafficClock::daylight(sim.hour));
  wasMeasured=measured;
  Wetness underfoot=wetness;const bool roofed=!touring&&sim.real()&&sim.roofed;if(roofed)underfoot.soak=underfoot.fill=0;
  shelter+=((roofed?1.f:0.f)-shelter)*std::min(1.f,std::min(elapsed,.12f)*5.f);
  if(!preview&&!paused)spray.tick(sim,view,underfoot,std::min(elapsed,.12f),touring);
  if(!preview){
   if(!paused){
    trails.tick(sim,view,std::min(elapsed,.12f));
    if(!touring)for(int k=0;k<2;k++)if(trails.laid[k])rubber.add(trails.fresh[k],k,sim.regionX,sim.regionZ);
    rubber.tick(std::min(elapsed,.12f),Wetness::rainfall(weather,skyTime));
    sinceSaved+=elapsed;
   }
   // Written now and then, and always when the game goes to the background.
   if(paused?sinceSaved>2.f:sinceSaved>150.f){sinceSaved=0;rubber.save(memoryPath());}
   if(!touring&&stage.id<0&&!sim.launchTest){
    const size_t from=glows.size();
    trails.draw(glows,view.x-8.f*sa,3.2f,view.z-8.f*ca);
    if(sim.loose)TyreTrails::sparks(glows,view,view.x-8.f*sa,3.2f,view.z-8.f*ca);
    settle(from);
   }
  }
  float previous=-1;
  if(stage.id>=0&&history.previousTime()>0){
   Game ghost=view;
   if(history.pose(stage.elapsed,ghost,previous)&&!(keys&tw_neondrive_Main_HIDE_GHOST)&&
      !stage.finish&&previous<stage.length&&previous>stage.progress-4&&previous<stage.progress+185){
    float dx=ghost.x-view.x,dz=ghost.z-view.z;
    float forward=dx*sa+dz*ca,side=dx*ca-dz*sa;
    if(std::abs(side)>2.32f||std::abs(forward)>4.98f){
     // Same car, rendered in the existing translucent pass. It is never a collision target.
     ghost.slip=ghost.vx*.013f;ghost.lean=ghost.dive=ghost.wheels=0;
     playerMesh(ghost,glows,rivalCache);
     for(auto& v:glows)v.kind=v.kind==3?97:96;
     if(!ghostSeen){
      ghostSeen=true;
      __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Ghost visible id=%d car=%d at=%.1f player=%.1f vertices=%zu",stage.id,carId,previous,stage.progress,glows.size());
     }
    }
   }
  }
  if(paired){
   Entity other{};
   other.x=duel.opponent.x;other.z=duel.opponent.z;other.type=0;
   other.braking=duel.rival.finish>0;
   trafficGlow(other,1.f,glows);
  }
  static constexpr size_t dentRoom=3600;
  // Reserve high-detail geometry for the closest visible vehicles. Even
  // when a queue fills all 96 slots this fits the fixed mobile buffer.
  struct Visible {float depth,range2;int id;};
  std::array<Visible,Game::Count> visible;
  int shown=0;
  for(int i=0;!preview&&i<view.activeCount();i++){
   const auto& e=view.cars[i];
   if(e.type!=0)continue;
   float dx=e.x-view.x,dz=e.z-view.z,rr=dx*dx+dz*dz;
   float depth=dx*dxCam+dz*dzCam,lateral=dx*dzCam-dz*dxCam;
   if(rr<62500.f)++traffic;
   if(depth>=(photo?-11.f:-6.5f)&&depth<=305.f&&std::abs(lateral)<(depth+13.f)*2.25f)
    visible[shown++]={depth,rr,i};
  }
  std::sort(visible.begin(),visible.begin()+shown,[](const Visible& a,const Visible& b){return a.range2<b.range2;});
  // Distance decides the detail and who is traced. Within a level the order
  // stays that of the cars themselves: the ray scene is refitted from frame to
  // frame, and two cars that trade places would stretch it across the street.
  constexpr float CarRays=95.f;int tracedCars=0;while(tracedCars<shown&&visible[tracedCars].range2<CarRays*CarRays)tracedCars++;
  std::array<int,4> cuts={std::min(12,shown),std::min(38,shown),tracedCars,shown};std::sort(cuts.begin(),cuts.end());
  for(int from=0,c=0;c<4;c++){std::sort(visible.begin()+from,visible.begin()+cuts[c],[](const Visible& a,const Visible& b){return a.id<b.id;});from=cuts[c];}
  uint32_t cast=2166136261u;auto enrol=[&](uint32_t v){cast=(cast^v)*16777619u;};
  for(int k=0;k<tracedCars;k++)enrol(uint32_t(visible[k].id)*8u+(k<12?0u:k<38?1u:2u));
  if(!preview&&!touring)for(const auto& f:felled.falling){
   const auto& post=sim.fallen[f.id%Game::Posts];
   Stream::TileRef cell;cell.x=post.ix;cell.z=post.iz;cell.rx=post.rx;cell.rz=post.rz;
   if(vertices.size()+f.mesh.size()+60000<size_t(Stream::dynamicSlots))
    Felled::draw(f,post,ox+cache.live.dx(cell),oz+cache.live.dz(cell),vertices);
  }
  if(real)toppled.draw(extras,24000,view.x-9.8f*sa,view.z-9.8f*ca,sa,ca);
  // People fill whatever the cars leave free in this frame's buffer.
  if(!preview&&!touring&&sim.cruise&&!measured){
   size_t bent=0;for(int k=0;k<shown;k++)bent+=view.cars[visible[k].id].marked&&visible[k].range2<8100.f;
   const size_t cars=std::min(shown,12)*2610u+std::min(std::max(shown-12,0),26)*560u+std::max(shown-38,0)*192u+bent*dentRoom;
   if(sim.real())Real::Trains::draw(Real::city(),peopleClock,TrafficClock::daylight(sim.hour)<.45f,view.x,view.z,sa,ca,vertices,Stream::dynamicSlots/6);
   const size_t taken=vertices.size()+extras.size()+glows.size()+cars+shown*6u+12000u;
   Walkers::Person people[Walkers::most];
   const int n=Walkers::gather(sim,view,peopleClock,Wetness::rainfall(weather,skyTime),TrafficClock::daylight(sim.hour),sa,ca,people,Walkers::most);
   std::sort(people,people+n,[](const auto& a,const auto& b){return a.range<b.range;});
   int beside=0;while(beside<n&&people[beside].range<=38.f)beside++;
   std::sort(people,people+beside,[](const auto& a,const auto& b){return a.key<b.key;});for(int i=0;i<beside;i++)enrol(people[i].key);
   size_t left=taken<size_t(Stream::dynamicSlots)?size_t(Stream::dynamicSlots)-taken:0;
   for(int i=0;i<n&&left>=Walkers::cost(people[i].range);i++){const size_t was=vertices.size();auto& to=people[i].range>38.f?extras:vertices;const size_t had=extras.size();Walkers::draw(people[i],to);left-=std::min(left,vertices.size()-was+extras.size()-had);}
  }
  // A pile of wrecks shares what is left.
  std::array<uint32_t,Game::Count+1> carStarts;
  carStarts[0]=uint32_t(vertices.size());
  for(int k=0;k<shown;k++){
   auto item=visible[k];
   const auto& e=view.cars[item.id];
   int lod=k<12?0:k<38?1:2;
   const size_t body=vertices.size(),glow=glows.size();
   trafficCar(e,item.id,vertices,view.clock,lod);
   if(e.marked&&item.range2<8100.f&&vertices.size()+extras.size()+glows.size()+dentRoom+size_t(shown-k)*600+9000<size_t(Stream::dynamicSlots))WarPaint::crush(vertices,body,e.x,0,e.z,e.dir+(e.speed<0?RoadPi:0.f),e.marks.data(),e.marked,item.range2<1200.f?.26f:.5f,dentRoom,pressed[item.id]);
   if(e.pierced&&item.range2<2500.f&&vertices.size()+extras.size()+glows.size()+2500+size_t(shown-k)*600+9000<size_t(Stream::dynamicSlots))WarPaint::holes(vertices,body,e.x,0,e.z,e.dir+(e.speed<0?RoadPi:0.f),e,pressed[item.id]);
   if(e.harm>=50)WarPaint::burnt(vertices,body);
   WarPaint::tossed(vertices,body,e);
   carStarts[k+1]=uint32_t(vertices.size());
   if(item.depth<63.f&&e.harm<50)trafficGlow(e,sat((63.f-item.depth)/21.f),glows);
   if(real){
    const float s=sinf(e.dir),c=cosf(e.dir);
    auto lift=[&](V& v){v.y+=e.y+e.grade*((v.x-e.x)*s+(v.z-e.z)*c);};
    for(size_t i=body;i<vertices.size();i++)lift(vertices[i]);
    for(size_t i=glow;i<glows.size();i++)lift(glows[i]);
   }
  }
  if(!preview&&!touring){const float eye[3]={view.x-8.f*sa,(real?view.lift:0.f)+3.2f,view.z-8.f*ca};const size_t before=glows.size();WarPaint::wounds(view,glows,eye);const size_t room=size_t(Stream::dynamicSlots)-std::min<size_t>(Stream::dynamicSlots,vertices.size()+extras.size()+before+600);if(glows.size()-before>room)glows.resize(before+room/6*6);}
  if(!preview&&!touring&&(sim.armed||sim.fragile)){const float eye[3]={view.x-8.f*sa,(real?view.lift:0.f)+3.2f,view.z-8.f*ca};const size_t before=glows.size();WarPaint::fire(view,glows,eye,view.lift,mount);
   const size_t room=size_t(Stream::dynamicSlots)-std::min<size_t>(Stream::dynamicSlots,vertices.size()+extras.size()+before+600);if(glows.size()-before>room)glows.resize(before+room/6*6);}
  const size_t loose=glows.size();
  if(!preview&&!touring&&!measured&&!real)rubber.draw(glows,sim.regionX,sim.regionZ,view.x,view.z);
  if(!preview&&!touring){
   const size_t used=vertices.size()+extras.size()+glows.size()+3;
   if(used<size_t(Stream::dynamicSlots)){const size_t wetFrom=glows.size();spray.draw(glows,size_t(Stream::dynamicSlots)-used,view.x-8.f*sa,3.2f,view.z-8.f*ca);
   // Out in the world the water is not at 0 but where the land is.
   if(real&&Real::city().open&&spray.boat.on){const float sea=sim.alt-std::max(0.f,-.38f+.44f*sim.hull);for(size_t i=wetFrom;i<glows.size();i++)glows[i].y+=sea;}}
  }
  settle(loose);
  int queued=sim.queuedCount(),targetCount=touring?tour.target(sim):sim.targetCars();
  const int axisNS=TrafficClock::aspect(sim.signalHour(),false);
  const int axisEW=TrafficClock::aspect(sim.signalHour(),true);
  int district=touring?-2:WorldDetail::district(sim.x,sim.z,sim.regionX,sim.regionZ);
  bool east=std::abs(sinf(sim.track))>.7f;
  int signal=!sim.launchTest&&sim.trafficLevel==3&&district>=0&&sim.junction>=0&&sim.junction<249?
   ((east?axisEW:axisNS)==2?1:0):-1;
  bool moving=!paused&&bench!=2;
  if(!moving)nextSample=0;
  if(command==8||command==9||(command>=10&&command<=33)||travel||(moving&&(!wasMoving||nextSample--==0))){
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","hour %.3f mode %d district %d at %.1f,%.1f target %d nearby %d visible %d slow %d signal %d",
    sim.hour,sim.trafficLevel,district,sim.x,sim.z,targetCount,traffic,shown,queued,signal);
   nextSample=179;
  }
  wasMoving=moving;
  const uint32_t movingCount=uint32_t(vertices.size()),tracedCount=preview||touring?movingCount:carStarts[tracedCars];
  const bool recast=cast!=lastCast;lastCast=cast;
  vertices.insert(vertices.end(),extras.begin(),extras.end());
  const uint32_t opaqueCount=uint32_t(vertices.size());
  // Fuse the origin translation with the upload. Keep the transient light
  // geometry separate until this write, without first appending it on the CPU.
  const size_t skyFirst=vertices.size()+glows.size();
  if(skyFirst+3>Stream::dynamicSlots)throw std::runtime_error("Vertex capacity");
  V* dst=static_cast<V*>(town.ptr)+dynamicStart;
  auto send=[&](const std::vector<V>& src){
   for(V v:src){v.x-=ox;v.z-=oz;*dst++=v;}
  };
  send(vertices);send(glows);
  for(auto xy:std::array<std::array<float,2>,3>{{{-1,-1},{3,-1},{-1,3}}})
   *dst++={xy[0],xy[1],0,0,0,0,0,99};
  if(rt&&rays&&!preview)commitVehicles(slot,dynamicStart,tracedCount,changed||command!=0||reference||recast);
  gpuStamp(1);
  float pace=sat((std::abs(view.speed)-26.f)/62.f);
  if(real){afloat+=((sim.gliding||sim.boat()?1.f:0.f)-afloat)*std::min(1.f,elapsed*1.6f);pace+=(.6f+.4f*sim.bubble-pace)*afloat;}else afloat=0;
  float follow=7.7f+.44f*pace;
  // The view opens up as the car surges, never when it brakes. Every
  // gear change is a short jolt: with the clutch down everything shrinks away,
  // then it springs back a little too close and settles.
  if(!preview&&!paused&&elapsed>0){
   const float dt=std::min(elapsed,.05f),now=std::abs(view.speed),gain=std::abs(now-zoomSpeed)>12.f?0.f:(now-zoomSpeed)/std::max(elapsed,.004f);zoomSpeed=now;
   surge+=(gain-surge)*std::min(1.f,dt*7.f);
   // Only on the road: in the air and on the water the view keeps still.
   const float grip=real?1.f-sat(3.f*std::max(sim.gliding?1.f:sim.wing,sim.boat()?1.f:sim.hull)):1.f;
   const float want=grip*sat(surge/6.5f)*sat(now/5.f);rush+=(want-rush)*std::min(1.f,dt*(want>rush?3.4f:2.4f));
   const int shifts=view.gearbox.ups+view.gearbox.downs;
   if(shifts!=zoomShifts){if(zoomShifts>=0&&grip>.5f)punchRate-=(view.gearbox.ups>zoomUps?1.f:.75f)*(.65f+.35f*std::abs(view.gearbox.kick))*2.1f;zoomShifts=shifts;zoomUps=view.gearbox.ups;}
   for(int i=0;i<4;i++){const float h=dt*.25f;punchRate+=h*(-170.f*punch-7.5f*punchRate);punch+=h*punchRate;}
   punch=sat(punch,-.12f,.12f)*(grip<.5f?std::exp(-9.f*dt):1.f);
  }
  // The boost's view and its light come and go within a third of a second:
  // ashore, where the throttle may already be down, they used to flash on.
  thrust=preview?0.f:thrust+std::clamp((view.boosting?1.f:0.f)-thrust,-elapsed*4.f,elapsed*(afloat>.02f?1.2f:4.f));
  const float push=thrust*thrust*(3.f-2.f*thrust);
  float eyeY=3.23f, focal=1.69f-.17f*pace+(.17f*pace-.25f)*(1.f-afloat)*push,shift=0.f;
  if(orbit){
   follow=preview?8.f:8.9f;
   eyeY=sat(lift,1.18f,3.8f);
   focal=(preview?2.84f:2.37f)*sat(zoom,.72f,1.22f);
   if(filming){follow=filmBack;eyeY=lift;focal=2.37f*zoom;}
   float center=carId==8||carId==9?1.02f:carId==3||carId==12?.6f:.72f;
   const bool landscape=photo&&(keys&(1<<16));
   if(landscape)focal*=.79f;
   shift=(eyeY-center)*focal/follow-.154f+(preview?.055f:landscape?-.365f:0.f);
  }else if(keys&tw_neondrive_Main_PANORAMA){
   follow=9.4f;eyeY=2.91f;shift=-.255f;focal=1.73f-.16f*pace;
  }else if(camera==1){
   follow=10.5f;eyeY=4.38f;shift=.056f;focal=1.72f-.18f*pace;
  }else if(camera==2){
   follow=-1.04f;eyeY=carId==8||carId==9?1.68f:1.24f;shift=-.073f;focal=1.77f-.2f*pace;
  }
  if(!orbit&&!preview){const float open=(camera==2?.10f:.13f)*rush;focal*=(1.f-open)*(1.f+punch);if(camera!=2){follow+=.55f*rush-2.2f*punch+2.6f*sim.wing+.9f*sim.hull;eyeY+=.55f*sim.wing;}
   if(camera!=2){eyeY+=above;shift+=above*.72f*focal/follow;follow+=.25f*std::max(0.f,above);}} // Nothing here follows the climb: the car must not jump on the screen.
#ifdef HOST_VIEW
  if(getenv("ZOOMS"))printf("v %.1f gear %d rush %.3f punch %.3f focal %.3f follow %.2f\n",view.speed,view.gearbox.gear,rush,punch,focal,follow);
#endif
  if(real){
   const auto& c=Real::city();const float farther=follow,higher=eyeY;
   realPitch+=(sim.gradeNow-realPitch)*std::min(1.f,elapsed*4.f);
   if(camera!=2||orbit){
    // Behind a wall the camera moves closer instead of looking through it.
    const float free_=c.sight(view.x,view.z,view.x-(follow+.6f)*sa,view.z-(follow+.6f)*ca,view.lift+1.9f);
    follow=std::max(3.2f,free_<1.f?free_*(follow+.6f)-.5f:follow);
   }
   const float forward=std::cos(yaw);
   eyeY+=view.lift-(camera==2?0.f:.75f*realPitch*follow*forward);
   {const auto below=c.ground(view.x-follow*sa,view.z-follow*ca,view.lift+1.f,1.8f);eyeY=std::max(eyeY,(below.wet&&!c.open?0.f:below.y)+(below.wet?1.5f:1.15f));} // Never under water.
   shift-=.72f*realPitch*focal*forward;
   // A wall or a bank behind the car pushes the camera close to it or high
   // above it. It then looks down, so that the car stays in the picture.
   if(camera!=2){const float usual=(higher-.7f)/farther-.75f*realPitch*forward,now=(eyeY-view.lift-.7f)/follow;shift+=focal*sat((now-usual)*.85f,0.f,.9f);}
  }else if(!preview)eyeY+=view.lift*(camera==2?1.f:.7f);
  float Z=view.z-oz-follow*ca,X=view.x-ox-follow*sa;
  // Frame both cars together at the line and follow the player as they separate.
  if(paired&&camera<2)X-=2.f*sat((24.f-std::abs(duel.opponent.z-view.z))/20.f);
  const float hour=sim.hour;
  float light=TrafficClock::daylight(hour);
  float cloud=Weather::coverage(weather,skyTime);
  float rain=Wetness::rainfall(weather,skyTime);
  // East at dawn, high above the southern horizon at noon, west at dusk.
  // The moon travels on a lower arc after twilight.
  float solarOrbit=(hour-6.f)*RoadPi/12.f;
  float altitude=sinf(solarOrbit),eastSun=cosf(solarOrbit),zenith=std::abs(altitude);
  float moon=altitude<-.1045f?-1.f:1.f;
  float lx=eastSun*moon,ly=moon<0?zenith*.52f:std::max(.012f,altitude*.86f+.132f),lz=zenith*(moon<0?.79f:-.49f);
  float norm=1.f/std::sqrt(lx*lx+ly*ly+lz*lz);
  float star=TrafficClock::smooth(std::abs(altitude+.1045f)*9.54f);
  // Frame pacing never changes the pixel budget or the selected ray path.
  const int quality=rays;
  const int mode=(keys>>tw_neondrive_Main_LAMP_SHIFT)&3;
  lamps.tick(view,std::min(.12f,frameMs*.001f),light,rain,mode);
  if(lampMode!=mode){
   lampMode=mode;
   __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Headlights mode=%d high=%d car=%d",mode,int(lamps.raised),carId);
  }
  Frame constants{{X,eyeY,Z,a},{focal,float(size.width)/size.height,view.clock,shift},
   {view.x-ox,view.z-oz,view.boosting?1.f:0.f,0},{float(quality),real?241.f:220.f,0,0},
   {0,0,ox,oz},{light,preview?0.f:Wetness::pack(rain*(1.f-shelter),wetness.soak,wetness.fill),view.angle+view.slip,0},
   {lx*norm,ly*norm,lz*norm,moon*star},{hour,preview?-1.f:cloud,float(axisNS),float(axisEW)}};
  // Only mix two full native-resolution sky samples. Previous surfaces
  // stay on the GPU. No scene copy, reductions or CPU readback.
  const SkyHistory sky{ox+X,oz+Z,constants.eye[3],focal,shift,cloud,hour,!orbit&&!paused};
  const bool reuse=sky.accepts(previousSky,command!=0,elapsed);
  const VkExtent2D scaled=internal;
  const float aspect=constants.lens[1],tanFov=aspect/focal;
  unsigned movingDraws=0;
  // 0: pairs built in, as until 1.7. 1: every pixel for itself. 2: what is far off in fours.
  const bool tried=sim.real()&&cityMade&&!(rt&&rays)&&!preview&&!touring&&!reference&&setRate&&lean.road&&lean.ray&&still.road&&still.solid;
  const int looks=plain.turn(tried,!paused&&!photo);
  fine.coarse=tried&&looks==2?260.f:0.f;
  const bool refined=!preview&&!reference&&prepareFine(slot,
    {X,eyeY,Z,constants.eye[3],focal,aspect,shift},{X,Z,sa,ca,tanFov},touring,
    vertices,carStarts.data(),shown,ox,oz,dynamicStart,opaqueCount-movingCount,movingDraws);
  if(!refined&&!preview&&!touring)prepareCity(slot,X,Z,sa,ca,tanFov,reference);
  if(refined&&recorded[slot])__android_log_print(ANDROID_LOG_INFO,"NeonDrive",
    "Visibility draws=%u outside=%u hidden=%u vertices/pass",fine.count,fine.outside,fine.hidden);
  prepareHorizon(real,{X,eyeY,Z,constants.eye[3],focal,aspect,shift});tilesSeen|=!refined||fine.count>movingDraws;
#ifdef HOST_VIEW
  if(getenv("PARTS"))for(int i=0;i<GpuParts::Count;i++)if(partMs[i]>-900)printf("part %d: %.1f of %.1f ms, near %.0fk far %.0fk\n",i,partMs[i],gpuMs[15],nearK,farK); // Needs the key REPORT_TIMES.
  if(getenv("STATS")&&frameNo%60==0)printf("way %d settled %d: %.2f %.2f %.2f\n",plain.now(),int(plain.settled()),plain.cost(0),plain.cost(1),plain.cost(2));
  if(getenv("STATS")){size_t near_=0,far_=0;for(unsigned i=movingDraws;i<fine.count;i++)near_+=fine.commands[i].vertexCount;for(auto& d:horizon)far_+=d.vertexCount;
   int turns=0;for(unsigned i=movingDraws+1;i<fine.count;i++)turns+=fine.families[i]!=fine.families[i-1];printf("turns %d ",turns);
   printf("drawn: fine %d, town %zu in %u, moving %u, far %zu in %zu; outside %u hidden %u\n",int(refined),near_,fine.count,opaqueCount,far_,horizon.size(),fine.outside,fine.hidden);}
#endif
  if(measure){float& drawnNear=sample[slot].near_;float& drawnFar=sample[slot].far_;drawnNear=drawnFar=0;for(unsigned i=movingDraws;i<fine.count;i++)drawnNear+=float(fine.commands[i].vertexCount);for(const auto& d:horizon)drawnFar+=float(d.vertexCount);}
  const bool splitReflection=split&&sceneTimer.reflectionTurn()&&controlPipe&&rt&&rays&&!reference;
  const bool splitSky=split&&!splitReflection;
  sample[slot].reflection=splitReflection;
  const bool early=rt&&rays&&!preview&&!reference;
  sample[slot].early=early;
  if(!preview&&!reference)refreshLight(constants.sunlight,constants.cycle[1]);
  auto& choice=choices[real];const auto& others=pictures[real];
  const bool able=rt&&rays&&others[0].ray&&others[1].ray&&!preview&&!touring&&!reference;
  const int looked=choice.turn(able,(!paused||warming)&&!photo);
  if(warming){const int need=able&&!choice.settled()?choice.whole():24;warmDone=!able||choice.settled()?std::min(1000,int(frameNo)*1000/24):std::min(990,choice.gone()*1000/need);}
  note();
  const bool sparse=real&&cityMade&&!(rt&&rays)&&!preview&&!touring&&!reference&&refined&&lean.road&&lean.solid
#ifdef HOST_VIEW
   &&!getenv("DENSE") // To compare with the one large shader.
#endif
   ;
  const bool flat=sparse&&tried,contest=(able?choice.counts()||choice.watches():flat&&(plain.counts()||plain.watches()))&&!recorded[slot]&&duelClock;
  const int part=recorded[slot]&&!split&&sparse&&storeScene&&(!tried||plain.settled()&&!plain.counts())&&partsReady()?gpuParts.turn(true):-1;sample[slot].part=part;
  auto duelStamp=[&](unsigned i){if(contest)vkCmdWriteTimestamp(cb,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,duelClock,slot*3+i);};
  if(contest){vkCmdResetQueryPool(cb,duelClock,slot*3,3);duelSide[slot]=able?int(real)*4+looked:8+looks;}
  duelStamp(0);
  if(rt)refreshSunMap(constants.sunlight,constants.eye[0],real?view.lift:0.f,constants.eye[2],constants.eye[3],ox,oz,able&&choice.wanted(),dynamicStart,movingCount);
  duelStamp(1);
  const auto& other=others[looked>1];
  const VkPipeline walls=looked>2&&others[2].solid?others[2].solid:other.solid;
  const VkPipeline rayNow=sparse?flat&&looks?lean.ray:pipe:looked?other.ray:rayPipe,roadNow=sparse?(looks||!flat?lean:still).road:looked?other.road:roadPipe,solidNow=sparse?(looks||!flat?lean:still).solid:looked?walls:solidPipe,riverNow=sparse?(looks||!flat?lean:still).water:looked?other.water:waterPipe;
  // Benchmark A marches every pixel; everything else reads the sky dome.
  updateClouds(constants,skyTime,!preview&&!reference,real);
  const VkPipeline visibleSky=reference&&skyDirect?skyDirect:skyPipe;
  const VkPipeline controlSky=reference&&baseDirect?baseDirect:baseSkyPipe;
  gpuStamp(2);
  const bool fastPost=glowPass.ready&&!photo&&!reference;
  Frame probeFrame{};
  for(int post=0;post<=1;post++){
   VkExtent2D ext=post?size:scaled;VkClearValue clears[2]{};clears[1].depthStencil={0,0};
   VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};bi.renderPass=post?present:early?split&&splitSky?storeScene:skyFirstPass:split||part>=0?storeScene:pass;bi.framebuffer=post?fbs[idx]:early?skyFb:fb[slot];
   bi.renderArea.extent=ext;bi.clearValueCount=post?1:2;bi.pClearValues=clears;
   auto open=[&]{
    vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp{0,0,float(ext.width),float(ext.height),0,1};vkCmdSetViewport(cb,0,1,&vp);vkCmdSetScissor(cb,0,1,&bi.renderArea);
   };
   if(!post)open();
   // The full-screen pass has no chunk offset. Reuse those two scalar
   // slots for photo color grading without enlarging the push block.
   if(!post){
    // Slots used only by post-processing describe the LED pair during geometry.
    // Store actual separation, height and front overhang in metres.
    const auto& shape=ProductionDetail::catalogue[carId>=12?carId-12:2];
    // Alternate stratified samples only for a moving view. Photos freeze
    // the phase, and the post pass reuses this field for the photo grade.
    constants.base[0]=sky.valid?.5f*slot:0.f;
    // Whole part: earlier sky pass available. Fraction: street lamps nearby,
    // eased so that driving out of a city does not switch them off.
    const float lit=touring?(theme==0?1.f:0.f):real?1.f:
      WorldDetail::region(sim.x,sim.z,sim.regionX,sim.regionZ)<=WorldDetail::NorthernCity?1.f:0.f;
    streetGlow=travel?lit:streetGlow+(lit-streetGlow)*std::min(1.f,elapsed*.7f);
    constants.base[1]=(early?1.f:0.f)+.9f*streetGlow;
    constants.action[2]=skyTime;
    // Whole numbers: the searchlight in the air, 0 to 31. Dipped it is dimmer.
    constants.params[2]=std::min(.99f,lamps.high)+std::floor(31.f*(real?sim.wing*(mode==1?.35f:1.f):0.f));
    constants.params[3]=carId>=12?.398f*shape.width:.75f;
    // Whole numbers: the lights under the belly, 0 to 63.
    constants.params[3]=std::min(.99f,constants.params[3])+std::floor(63.f*std::clamp(landing,0.f,1.f));
    constants.climate[3]=carId>=12?.52f*shape.height:carId==8||carId==9?.89f:.66f;
    if(real)constants.climate[3]+=view.lift;
    constants.action[3]=carId>=12?.5f*shape.length-.11f:1.9f;
    if(recorded[slot])probeFrame=constants;
   }else{
    const float theta=sky.yaw-previousSky.yaw;
    constants.action[0]=std::sin(theta);constants.action[1]=std::cos(theta);
    constants.cycle[2]=reuse?previousSky.focal:0.f;constants.cycle[3]=previousSky.shift;
    // Backtrace cloud wind and camera displacement to last frame (metres).
    const float windStep=elapsed*10000.f/Weather::period;
    const float dx=sky.x-previousSky.x-windStep,dz=sky.z-previousSky.z+windStep;
    const float cs=std::cos(previousSky.yaw),sn=std::sin(previousSky.yaw);
    constants.base[2]=(dx*cs-dz*sn)/1700.f;
    constants.base[3]=(dx*sn+dz*cs)/1700.f;
    previousSky=sky;constants.base[0]=constants.base[1]=0.f;
    constants.action[2]=push;
    constants.params[2]=(sf.format==VK_FORMAT_R8G8B8A8_SRGB||sf.format==VK_FORMAT_B8G8R8A8_SRGB)?1.f:0.f;
    constants.params[3]=1.f;
    constants.params[0]=internal.height<size.height?1.f:0.f;
    constants.climate[3]=std::abs(view.speed);
    constants.action[3]=std::max(0.f,view.flash);
    constants.params[1]=glassPane.load();
    // Post-processing has no use for the heading, so lightning travels here.
    constants.climate[2]=preview||paused?0.f:storm.flash();
    if(photo){
     constants.base[0]=float((keys>>11)&3)+.25f; // The quarter: a photo, with depth of field.
     constants.base[1]=float(((keys>>13)&7)-2)*.5f;
    }
    // Photos and Benchmark A keep the full resolution glow.
    if(fastPost)drawGlow(texSet[slot],constants);
    open();
   }
   auto pl=post?screenLayout:layout;
   const bool trace=rt&&rays&&!preview;
   const bool prefill=trace&&!reference,sorted=prefill||sparse;
   const VkPipeline surfacePipe=reference&&surfaceDirect?surfaceDirect:pipe,tracePipe=reference&&rayDirect?rayDirect:rayNow;
   vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,post?fastPost?glowPass.screen:screen:prefill?depthOnly:trace?tracePipe:surfacePipe);
   vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pl,0,1,post?&texSet[slot]:&rtSet,0,nullptr);
   vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&constants);
   if(post)vkCmdDraw(cb,3,1,0,0);
   else{
    VkDeviceSize off=0;vkCmdBindVertexBuffers(cb,0,1,&town.b,&off);
    const Dress& small=looks||!flat?lean:still;
    auto drawOpaque=[&](bool profile,bool control=false){
     if(refined)drawFine(slot,0,movingDraws);
     else vkCmdDraw(cb,opaqueCount,1,dynamicStart,0);
     if(profile)gpuStamp(4);
     if(refined&&(profile||control)&&sorted&&roadNow&&solidNow){
      // No sorting: preserve coplanar ties. Adjacent compatible indirect
      // commands share one shader bind and one multi-draw.
      for(unsigned start=movingDraws;start<fine.count;){
       auto family=fine.families[start];
       unsigned end=start+1;
       while(end<fine.count&&fine.families[end]==family)++end;
       const bool far_=family>=Visibility::Far;family=Visibility::Material(family&7);
       VkPipeline p=sparse?of(small,family,rayNow):family>=Visibility::Land&&family<=Visibility::Solid?solidNow:control?controlPipe:
                    family==Visibility::Road?roadNow:family==Visibility::Water&&riverNow?riverNow:rayNow;
       vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,p);
       if(sparse&&!flat||flat&&looks==1)share(1,1);else if(flat&&looks)share(far_||family!=Visibility::Mixed?2:1,far_||family==Visibility::Water?2:1);
       drawFine(slot,start,end);
       start=end;
      }
     }else if(refined)drawFine(slot,movingDraws,fine.count);
     else if(!preview&&touring)vkCmdDraw(cb,roadVertices,1,Stream::maxVertices,0);
     else if(!preview)drawCity(slot,reference);
     if(real){
      const unsigned all=unsigned(horizon.size());
      if(sparse&&(profile||control)){
       const struct {unsigned first,end;int family;} runs[]={{0,horizonLand,Visibility::Land},{horizonLand,horizonWall,horizonNear?Visibility::Wall:Visibility::Town},{horizonWall,horizonSolid,Visibility::Solid},{horizonSolid,all,Visibility::Water}};
       for(const auto& r:runs)if(r.first<r.end){
        vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,of(small,r.family,rayNow));
        if(flat&&looks)share(looks,looks);else if(!flat)share(1,1);
        drawHorizon(r.first,r.end);
       }
      }else{
       const bool two=refined&&(profile||control)&&sorted&&solidNow;
       if(two)vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,solidNow);
       drawHorizon(0,horizonSolid);
       if(two)vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,control?controlPipe:rayNow);
       drawHorizon(horizonSolid,all);
      }
     }
    };
    // As drawOpaque does it for what is on show, the same sharing included.
    auto drawWithout=[&](int left){
     auto bind=[&](VkPipeline p,int w,int h){vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,p);if(p!=depthOnly)share(w,h);};
     Frame less=constants;less.params[0]=-float(left);
     vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&less);
     bind(left==GpuParts::Cars?depthOnly:parts.ray,1,1);drawFine(slot,0,movingDraws);
     for(unsigned start=movingDraws,end;start<fine.count;start=end){
      const auto family=fine.families[start];for(end=start+1;end<fine.count&&fine.families[end]==family;)++end;
      const bool far_=family>=Visibility::Far;const int kind=family&7;const bool solid=kind>=Visibility::Land&&kind<=Visibility::Solid,road=kind==Visibility::Road,river=kind==Visibility::Water;
      int w=1,h=1;
      if(flat&&looks==0){w=solid||road||river?2:1;h=river?2:1;}else if(flat&&looks==2){w=far_||kind!=Visibility::Mixed?2:1;h=far_||river?2:1;}
      bind(of(parts,kind,parts.ray),w,h);drawFine(slot,start,end);
     }
     const int w=flat&&looks!=1?2:1,h=flat&&looks==2?2:1;
     bind(of(parts,Visibility::Land,parts.ray),w,h);drawHorizon(0,horizonLand);bind(of(parts,horizonNear?Visibility::Wall:Visibility::Town,parts.ray),w,h);drawHorizon(horizonLand,horizonWall);
     bind(parts.solid,w,h);drawHorizon(horizonWall,horizonSolid);bind(parts.water,w,w);drawHorizon(horizonSolid,unsigned(horizon.size()));
     vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&constants);
    };
    auto resume=[&](VkRenderPass next){
     VkMemoryBarrier sync{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
     sync.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
     sync.dstAccessMask=sync.srcAccessMask|VK_ACCESS_COLOR_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_SHADER_READ_BIT;
     const VkPipelineStageFlags stages=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT|
       VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
     vkCmdPipelineBarrier(cb,stages,stages|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&sync,0,nullptr,0,nullptr);
     bi.renderPass=next;
     vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
    };
    auto fullScreen=[&](VkPipeline p){
     vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,p);
     vkCmdDraw(cb,3,1,dynamicStart+skyFirst,0);
    };
    if(early){
     // Depth, then sky wherever nothing covers it. Both are stored once, so the
     // opaque pass can sample finished sky without reading its own attachment.
     drawOpaque(false);
     if(splitSky){
      // Matched load, coverage and store. The full sky replaces the control.
      vkCmdEndRenderPass(cb);
      gpuStamp(3);
      resume(measureSky);fullScreen(controlSky);
      vkCmdEndRenderPass(cb);
      gpuStamp(10);
      resume(skyLastPass);
     }else gpuStamp(3);
     fullScreen(visibleSky);
     vkCmdEndRenderPass(cb);
     gpuStamp(11);
     bi.framebuffer=fb[slot];
     if(splitReflection){
      // Same depth, clear and store as the full replay, which overwrites it.
      resume(shadeStorePass);
      vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,controlPipe);
      // Neither reflections nor shadows: what is left is materials and geometry.
      Frame plain=constants;plain.params[0]=0;
      vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&plain);
      drawOpaque(false,true);
      vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&constants);
      vkCmdEndRenderPass(cb);
      gpuStamp(10);
     }else if(!splitSky)gpuStamp(10);
     resume(split?shadeStorePass:shadePass);
     vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,rayNow);
     // LESS_OR_EQUAL keeps ties in the original order.
     sample[slot].depth=true;
     drawOpaque(true);
     if(split)vkCmdEndRenderPass(cb);
     gpuStamp(5);
     if(split)resume(loadSky);
     fullScreen(skyCopy);
     gpuStamp(6);
    }else{
     sample[slot].depth=false;
     gpuStamp(3);
     if(part>=0){
      drawWithout(part);
      vkCmdEndRenderPass(cb);
      gpuStamp(10);
      open();vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,surfacePipe);
     }
     drawOpaque(true);
     if(split||part>=0)vkCmdEndRenderPass(cb);
     gpuStamp(5);
     if(part>=0)resume(loadSky);
     if(splitSky){
      // The reference is overwritten by the real sky before post or history.
      // Both draws use z=0 and GREATER_OR_EQUAL, so the opaque depth mask is
      // unchanged. Glows are composited only after the second draw.
      resume(measureSky);fullScreen(controlSky);
      vkCmdEndRenderPass(cb);
      gpuStamp(10);
      resume(measureSky);
     }
     if(!preview)fullScreen(visibleSky);
     else vkCmdDraw(cb,3,1,dynamicStart+skyFirst,0);
     if(splitSky)vkCmdEndRenderPass(cb);
     gpuStamp(6);
     if(splitSky)resume(loadSky);
    }
    if(!glows.empty()){
     vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,decal);
     vkCmdDraw(cb,uint32_t(glows.size()),1,dynamicStart+opaqueCount,0);
    }
   }
   vkCmdEndRenderPass(cb);
   if(!post)duelStamp(2);
  gpuStamp(7+post);
  }
  // One isolated 4096-pixel probe per sampled frame, rotating effects.
  // It never touches scene history. Times include the tiny render pass overhead.
  if(recorded[slot]){
   if(probePipe){
    const int effect=rays&&rayProbe&&(nextEffect++&1)?2:0;
    sample[slot].effect=effect;
    probeFrame.params[3]=float(effect);
    VkClearValue clear[2]{};clear[1].depthStencil={0,0};
    VkRenderPassBeginInfo test{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    test.renderPass=pass;test.framebuffer=testFb;test.renderArea.extent={64,64};
    test.clearValueCount=2;test.pClearValues=clear;
    vkCmdBeginRenderPass(cb,&test,VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp{0,0,64,64,0,1};vkCmdSetViewport(cb,0,1,&vp);vkCmdSetScissor(cb,0,1,&test.renderArea);
    vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,effect>=2?rayProbe:probePipe);
    vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&rtSet,0,nullptr);
    vkCmdPushConstants(cb,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&probeFrame);
    VkDeviceSize off=0;vkCmdBindVertexBuffers(cb,0,1,&town.b,&off);
    vkCmdDraw(cb,3,1,dynamicStart+skyFirst,0);
    vkCmdEndRenderPass(cb);
   }
   gpuStamp(9);
  }
#ifdef HOST_VIEW
  if(getenv("CPU")){const double t=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-cpuFrom).count();if(++cpuFrames>40){cpuSum+=t;cpuMost=std::max(cpuMost,t);}if(cpuFrames==220)printf("cpu %.2f ms mean, %.2f worst\n",cpuSum/180,cpuMost);}
#endif
  CK(vkEndCommandBuffer(cb));CK(vkResetFences(dev,1,&fence));VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.waitSemaphoreCount=1;submit.pWaitSemaphores=&ready;submit.pWaitDstStageMask=&wait;
  submit.commandBufferCount=1;submit.pCommandBuffers=&cb;submit.signalSemaphoreCount=1;submit.pSignalSemaphores=&sent[idx];
  CK(vkQueueSubmit(queue,1,&submit,fence));VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};pi.waitSemaphoreCount=1;pi.pWaitSemaphores=&sent[idx];pi.swapchainCount=1;pi.pSwapchains=&swap;pi.pImageIndices=&idx;
  auto presentStart=Time::now();
  result=vkQueuePresentKHR(queue,&pi);if(result!=VK_SUCCESS&&result!=VK_SUBOPTIMAL_KHR)throw std::runtime_error("Presentation changed");
  const float presentMs=ms(Time::now()-presentStart);
  float data[]={timing.fps,timing.slow,(sim.loose&&sim.rolling?std::copysign(sim.body.pace(),sim.speed):sim.speed)*3.6f,sim.health,sim.boost,sim.meters,float(sim.kills),float(sim.cruise),sim.over?(sim.won?1.f:-1.f):0.f,float(rays),float(rt),float(scaled.width),float(scaled.height),0.f,float(bench),duration,average,p99,worst,miss,oneLow,sim.x,sim.z,sim.angle,touring?1.f:float(cache.live.chunks.size()),float(weather),light,rain,float(sim.turn),sim.junction,float(sim.onRing),float(sim.trafficLevel),float(sim.passCount),float(traffic),
   hour,float(sim.autoTime),float(targetCount),float(queued),float(TrafficClock::period(hour)),float(signal),touring?tour.length:0.f,float(touring&&tour.finished),
   float(sim.launchTest&&stage.id<0),sprint.elapsed,sprint.split,sprint.finish,sprint.trap,
   float(duel.opponentId),duel.lights,duel.reaction,float(duel.jumped),duel.rival.finish>0?duel.rival.finish+duel.rivalReaction:0.f,duel.opponent.meters,
   touring?-1.f:float(Scenic::slot(sim)),float(Scenic::period(hour)),
   float(stage.id),stage.length,stage.progress,stage.elapsed,stage.finish,stage.trap,
   float(stage.passed),float(stage.missed),float(stage.count()),
   stage.nextDistance(),stage.nextLane(),sim.offset,previous,frameMs,float(lamps.raised),
   waitMs+uploadWait,ms(now-acquireStart),ms(presentStart-now)-uploadWait,presentMs,gpuMs[0],gpuMs[1],gpuMs[2],
   gpuMs[3],gpuMs[4],gpuMs[5],gpuMs[6],gpuMs[7],gpuMs[8],gpuMs[9],gpuMs[10],gpuMs[11],gpuMs[12],gpuMs[13],
   cloud,rain,hour,static_cast<float>(shown),gpuMs[14],gpuMs[15],gpuMs[16],gpuMs[17],
   sim.nearMiss.pending,float(sim.nearMiss.multiplier()),sim.nearMiss.left/ND::NearMiss::window,float(sim.nearMiss.passes),
   float(sim.nearMiss.grade),sim.nearMiss.gain,float(sim.nearMiss.ends),sim.nearMiss.settled,float(powerRun),
   float(sim.gearbox.gear),sim.gearbox.rpm(),float(sim.gearbox.ups),float(sim.gearbox.downs),float(sim.gearbox.refused),
   float(sim.gearbox.limiter),float(sim.gearbox.manual),
   float(sim.loose),sim.loose?tyreNoise():0.f,sim.loose?sim.body.angle()*57.29578f:0.f,sim.driftScore*(sim.driftTime>.3f),
   float(sim.impacts),sim.impactPower,float(sim.loose&&sim.scraping),preview?0.f:spray.force,preview?0.f:spray.hiss,wetness.soak,wetness.fill,float(sim.faults),float(rubber.marks.size()),float(storm.strikes),storm.far,float(sim.hops),sim.hop,
   float(race.state),float(race.kind),race.count,race.clock,race.limit,race.score,float(race.next),float(race.gates),
   race.routed()&&race.active()?std::max(0.f,race.gate[race.next].at-race.progress):0.f,raceTurn(),raceBearing(),
   float(race.place),float(race.rivals+1),race.cargo,float(race.medal),race.length>0?race.progress/race.length:0.f,
   race.bronze,race.silver,race.gold,race.finish,
   real?float(sim.around.street):-1.f,sim.alt,float(sim.around.under),float(sim.around.over),
   float(sim.shots),float(sim.blasts),std::max(0.f,sim.tube),std::max(0.f,sim.stall),
   !real?0.f:sim.gliding?2.f+std::max(0.f,sim.high):sim.hull>.4f?1.f+.9f*sim.bubble:0.f,real&&sim.gliding?sim.fall:0.f,real&&sim.outOfTown?1.f:0.f,
   real&&sim.automatic?sim.gliding?2.f:1.f:0.f,real&&sim.automatic?sim.toGoal:-1.f,float(sim.arrivals),float(sim.automatic?sim.goal:-1),float(sim.refusals),real&&sim.automatic?float(fast):1.f,
   partMs[0],partMs[1],partMs[2],partMs[3],partMs[4],partMs[5],partMs[6],partMs[7],partMs[8],nearK,farK,float(attempt),setRate?1.f:0.f};
  static_assert(sizeof(data)==tw_neondrive_Main_METRICS*sizeof(float));
  memcpy(stats,data,sizeof(data));
 }
 // The next bend of the way: its side, plus its distance in whole metres.
 float raceTurn()const{
  if(!race.routed()||!race.active())return 0;
  for(int k=0;k<race.legs;k++)if(race.leg[k].turn){
   const float o=race.leg[k].from+race.leg[k].length-race.progress;
   if(o>-6.f)return race.leg[k].turn*(1.f+std::floor(std::clamp(o,0.f,5000.f)));
  }
  return 0;
 }
 float raceBearing()const{
  if(!race.routed()||!race.active())return 0;
  const auto& q=race.gate[race.next];
  return rad(std::atan2(q.x-sim.x,q.z-sim.z)-sim.angle);
 }
 // How loudly the tyres complain, 0 to 1.
 float tyreNoise()const{
  const auto& b=sim.body;
  const float slip=std::max((b.slipFront-1.f)*.5f,(b.slipRear-1.05f)*.8f);
  return std::max(sat(slip,0.f,1.f)*sat((b.pace()-5.f)/9.f,0.f,1.f),b.u<12.f&&b.u>.4f?b.spinning*.6f:0.f);
 }
 // A frame that does not finish in time ends this renderer instead of blocking
 // the render thread, which the UI thread joins when the surface goes away.
 static constexpr uint64_t gpuTimeout=2000000000ull;
 bool stalled=false;
 void waitFrame(VkFence done){
  const VkResult result=vkWaitForFences(dev,1,&done,VK_TRUE,gpuTimeout);
  stalled=result==VK_TIMEOUT;
  CK(result);
 }
 ~Renderer(){
  // Not in the middle of one, but without starting another. Keep what is done.
  if(reader.joinable())reader.join();
  if(skylineWork.valid())skylineWork.wait(); // It writes into the memory given back below.
  dropCuts=true;const bool half=nextCut<cuts.size()||leaving&&!complete;endCuts();if(dev&&half)savePipelines();
  if(dev){
   // Work still running may not be destroyed under the GPU. Give it one more
   // wait, then leave the objects behind rather than hang here.
   if(stalled){
    const VkFence all[2]={flight[0].done,flight[1].done};
    if(vkWaitForFences(dev,2,all,VK_TRUE,gpuTimeout)==VK_TIMEOUT){
     __android_log_print(ANDROID_LOG_ERROR,"NeonDrive","GPU still busy; renderer abandoned");
     return;
    }
   }
   vkDeviceWaitIdle(dev);
   if(clocks)vkDestroyQueryPool(dev,clocks,nullptr);
   if(duelClock)vkDestroyQueryPool(dev,duelClock,nullptr);
   for(const Dress* d:{&lean,&still,&parts})for(auto q:{d->land,d->wall,d->town})vkDestroyPipeline(dev,q,nullptr);for(auto q:{parts.road,parts.solid,parts.water,parts.ray,lean.road,lean.solid,lean.water,lean.ray,still.road,still.solid,still.water})vkDestroyPipeline(dev,q,nullptr);for(auto& c:pictures)for(auto& d:c)for(auto q:{d.ray,d.road,d.solid,d.water})vkDestroyPipeline(dev,q,nullptr);
   vkDestroyFramebuffer(dev,testFb,nullptr);
   for(auto p:{spare.pipe,spare.ray,spare.road,spare.solid,spare.water,spare.control,spare.sky,spare.skyBase,spare.march})vkDestroyPipeline(dev,p,nullptr);
   for(auto p:{skyPipe,probePipe,rayProbe,baseSkyPipe})vkDestroyPipeline(dev,p,nullptr);
   for(auto p:{roadPipe,solidPipe,waterPipe,controlPipe,skyCopy,rayDirect,skyDirect,surfaceDirect,baseDirect})vkDestroyPipeline(dev,p,nullptr);
   destroyLightCache();if(rt)destroySunMap();
   destroyCloudPass();destroyGlowPass();
   vkDestroyFramebuffer(dev,skyFb,nullptr);
   for(auto p:{skyFirstPass,skyLastPass,shadePass,shadeStorePass})vkDestroyRenderPass(dev,p,nullptr);
   vkDestroyPipelineCache(dev,pipelineCache,nullptr);
   vkDestroyPipeline(dev,depthOnly,nullptr);vkDestroyPipeline(dev,rayPipe,nullptr);
   vkDestroyPipeline(dev,decal,nullptr);vkDestroyPipeline(dev,pipe,nullptr);vkDestroyPipeline(dev,screen,nullptr);
   vkDestroyPipelineLayout(dev,layout,nullptr);vkDestroyPipelineLayout(dev,screenLayout,nullptr);
   vkDestroyDescriptorPool(dev,descPool,nullptr);vkDestroyDescriptorSetLayout(dev,rtLayout,nullptr);vkDestroyDescriptorSetLayout(dev,texLayout,nullptr);
   vkDestroySampler(dev,cloudSampler,nullptr);vkDestroySampler(dev,sampler,nullptr);for(auto f:fb)vkDestroyFramebuffer(dev,f,nullptr);
   for(auto x:fbs)vkDestroyFramebuffer(dev,x,nullptr);for(auto x:views)vkDestroyImageView(dev,x,nullptr);
   vkDestroyRenderPass(dev,measureSky,nullptr);vkDestroyRenderPass(dev,storeScene,nullptr);vkDestroyRenderPass(dev,loadSky,nullptr);
   vkDestroyRenderPass(dev,pass,nullptr);vkDestroyRenderPass(dev,present,nullptr);
   for(auto i:{target[0],target[1],depth,clouds,beam,erosion,lightField,testColor,testDepth,skyImage}){vkDestroyImageView(dev,i.view,nullptr);vkDestroyImage(dev,i.im,nullptr);vkFreeMemory(dev,i.mem,nullptr);}
   if(tlas.h)destroyAS(dev,tlas.h,nullptr);drop(tlas.storage);
   if(vehicles.h)destroyAS(dev,vehicles.h,nullptr);drop(vehicles.storage);
   for(auto& a:distant){if(a.h)destroyAS(dev,a.h,nullptr);drop(a.storage);}
   for(auto& a:blas){if(a.h)destroyAS(dev,a.h,nullptr);drop(a.storage);}
   destroyDrawBatch();drop(town);drop(instances);drop(scratch);
   for(auto x:sent)vkDestroySemaphore(dev,x,nullptr);for(auto& f:flight){vkDestroySemaphore(dev,f.acquired,nullptr);vkDestroyFence(dev,f.done,nullptr);}
   vkDestroyCommandPool(dev,pool,nullptr);vkDestroySwapchainKHR(dev,swap,nullptr);vkDestroyDevice(dev,nullptr);
  }
  if(surface)vkDestroySurfaceKHR(instance,surface,nullptr);
  if(instance)vkDestroyInstance(instance,nullptr);
  if(window)ANativeWindow_release(window);
 }
};
static Renderer::Session session;
// A new visit discards what an earlier process saved. A visit that Android
// restores does not call forget(), so it may continue from the file.
static bool forgotten=false;
// Why drawing stopped last, for the display, and how often in a row. After the
// second time this process goes on without rays: a plainer picture beats none.
static std::string trouble;static int stumbles=0;static bool plain=false;
static std::string sessionFile;
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_plan(JNIEnv* e,jclass,jlong rx,jlong rz,jintArray layout){
 static_assert(tw_neondrive_Main_PLAN_SITES==25+20*20);
 static_assert(tw_neondrive_Main_PLAN_SIZE==tw_neondrive_Main_PLAN_SITES+2*Scenic::sites);
 if(e->GetArrayLength(layout)<tw_neondrive_Main_PLAN_SIZE)return;
 const auto& plan=WorldDetail::planFor(rx,rz);
 jint data[tw_neondrive_Main_PLAN_SIZE]{};data[0]=plan.cityCount;
 for(int i=0;i<plan.cityCount;i++){
  auto& city=plan.cities[i];data[1+i*3]=int(city.x);data[2+i*3]=int(city.z);data[3+i*3]=int(city.r);
 }
 for(int i=0;i<Scenic::sites;i++){
  auto p=Scenic::point(i,rx,rz);
  data[tw_neondrive_Main_PLAN_SITES+2*i]=int(p.x);data[tw_neondrive_Main_PLAN_SITES+2*i+1]=int(p.z);
 }
 for(int i=0;i<20;i++)for(int j=0;j<20;j++)
  data[25+i*20+j]=int(plan.hasPass(-50000+i*5000,-50000+j*5000));
 e->SetIntArrayRegion(layout,0,tw_neondrive_Main_PLAN_SIZE,data);
}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_bends(JNIEnv* e,jclass,jlong rx,jlong rz,jintArray out){
 if(e->GetArrayLength(out)<12800)return;
 std::array<jint,12800> offsets{};
 for(int i=0;i<80;i++)for(int j=0;j<80;j++)for(int axis=0;axis<2;axis++){
  offsets[axis*6400+i*80+j]=Bends::amplitude(-50000+i*1250,-50000+j*1250,axis!=0,rx,rz);
 }
 e->SetIntArrayRegion(out,0,12800,offsets.data());
}
extern "C" JNIEXPORT jlong JNICALL Java_tw_neondrive_Main_create(JNIEnv* e,jclass,jobject surface,jobject assets,jstring store,jint renderHeight){
 std::string path;
 if(store)if(const char* text=e->GetStringUTFChars(store,nullptr)){path=text;e->ReleaseStringUTFChars(store,text);}
 // With rays; without them; and without shared shading too.
 for(int attempt=plain?1:0;attempt<3;attempt++){
  auto r=new Renderer();r->attempt=attempt;
  r->cachePath=path;r->renderHeight=renderHeight;
  try{
   r->init(ANativeWindow_fromSurface(e,surface),AAssetManager_fromJava(e,assets),attempt==0,attempt<2&&stumbles<4);
   if(!path.empty()){
    sessionFile=path+".session";
    Renderer::Saved saved;
    if(ND::SessionStore<Renderer::Saved>::take(sessionFile,saved)&&!forgotten&&!session.valid){
     session.sim=saved.sim;session.parked=saved.parked;session.theme=saved.theme;
     session.weather=saved.weather;session.rays=saved.rays;session.skyTime=saved.skyTime;session.wetness=saved.wetness;
     session.touring=false;session.valid=true;
    }
    forgotten=false;
   }
   // Next to the settings, not in the cache, which the system may clear.
   if(!path.empty()){
    const auto cut=path.rfind("/cache/");
    r->rubberPath=cut==std::string::npos?path+".road":path.substr(0,cut)+"/files/road.bin";
    r->rubber.load(r->rubberPath);
   }
   r->resume(session);
   if(r->sim.real()&&!r->openCity())r->sim.reset();
   return (jlong)r;
  }catch(const std::exception& ex){
   trouble=std::string("start: ")+ex.what();__android_log_print(ANDROID_LOG_ERROR,"NeonDrive","%s",ex.what());bool retry=(r->rt||r->pairs)&&!leaving;
   delete r;if(!retry)break;
  }
 }
 return 0;
}
// The world made from map tiles (World.java): where the next trip into it
// starts, and the folder the tiles are fetched into. Town 1000 is it.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_worldStart(JNIEnv* e,jclass,jstring folder,jdouble lon,jdouble lat){
 std::string dir;if(folder)if(const char* text=e->GetStringUTFChars(folder,nullptr)){dir=text;e->ReleaseStringUTFChars(folder,text);}
 ND::world().begin(dir,lon,lat);Renderer::townWanted=Renderer::WorldTown;Renderer::worldFresh=true;
}
// Builds the piece of the world around a spot ahead of time; null forgets it.
extern "C" JNIEXPORT jboolean JNICALL Java_tw_neondrive_Main_worldPrime(JNIEnv* e,jclass,jstring folder,jdouble lon,jdouble lat){
 std::string dir;if(folder)if(const char* text=e->GetStringUTFChars(folder,nullptr)){dir=text;e->ReleaseStringUTFChars(folder,text);}
 return ND::world().prime(dir,lon,lat);
}
extern "C" JNIEXPORT jlongArray JNICALL Java_tw_neondrive_Main_worldWanted(JNIEnv* e,jclass){
 const auto list=ND::world().wanted();jlongArray out=e->NewLongArray(jsize(list.size()));
 if(out&&!list.empty())e->SetLongArrayRegion(out,0,jsize(list.size()),reinterpret_cast<const jlong*>(list.data()));
 return out;
}
// The paper map of what is loaded, when it is another than the one numbered
// `have`; null otherwise. It begins with its number and, as floats, the latitude
// and longitude, the share of houses that are made up, and tiles missing.
extern "C" JNIEXPORT jbyteArray JNICALL Java_tw_neondrive_Main_worldPaper(JNIEnv* e,jclass,jint have){
 auto& w=ND::world();std::vector<uint8_t> all;
 {std::lock_guard<std::mutex> hold(w.lock);
  if(w.paperVersion==have||w.paper.empty())return nullptr;
  auto put=[&](uint32_t b){for(int s=24;s>=0;s-=8)all.push_back(uint8_t(b>>s));};auto real=[&](float v){uint32_t b;std::memcpy(&b,&v,4);put(b);};
  put(uint32_t(w.paperVersion));real(float(w.atLat));real(float(w.atLon));real(w.inventedShare);real(float(w.missing));
  all.insert(all.end(),w.paper.begin(),w.paper.end());
 }
 jbyteArray out=e->NewByteArray(jsize(all.size()));if(out)e->SetByteArrayRegion(out,0,jsize(all.size()),reinterpret_cast<const jbyte*>(all.data()));
 return out;
}
// Latitude and longitude of the car in the world made from map tiles.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_worldAt(JNIEnv* e,jclass,jdoubleArray out){
 auto& w=ND::world();double v[2];{std::lock_guard<std::mutex> hold(w.lock);v[0]=w.atLat;v[1]=w.atLon;}
 if(out&&e->GetArrayLength(out)>=2)e->SetDoubleArrayRegion(out,0,2,v);
}
// The next start in a city sets the car down here and keeps it moving.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_hop(JNIEnv*,jclass,jfloat x,jfloat z,jboolean carry){
 std::lock_guard<std::mutex> hold(Renderer::hopLock);Renderer::hopping=true;Renderer::hopCarry=carry;Renderer::hopX=x;Renderer::hopZ=z;
}
// Where the home panel stands (Main.java): x of its left edge and its height.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_glass(JNIEnv*,jclass,jfloat left,jfloat tall){
 Renderer::glassPane=tall>0?std::floor(std::max(0.f,std::min(1.f,left))*4095.f)+std::min(tall,.999f):0.f;
}
// Which town the next trip into the real city goes to. 0 is the one inside the app.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_town(JNIEnv* e,jclass,jint id,jbyteArray city,jbyteArray rail,jfloatArray places){
 auto next=std::make_unique<Renderer::Pack>();next->id=id;
 auto bytes=[&](jbyteArray from,std::vector<uint8_t>& to){if(!from)return;to.resize(size_t(e->GetArrayLength(from)));e->GetByteArrayRegion(from,0,jsize(to.size()),reinterpret_cast<jbyte*>(to.data()));};
 bytes(city,next->city);bytes(rail,next->rail);
 if(places){next->places.resize(size_t(e->GetArrayLength(places)));e->GetFloatArrayRegion(places,0,jsize(next->places.size()),next->places.data());}
 std::lock_guard<std::mutex> hold(Renderer::packLock);
 if(id)Renderer::pack=std::move(next);else Renderer::pack.reset();
 Renderer::townWanted=id;
}
extern "C" JNIEXPORT jfloat JNICALL Java_tw_neondrive_Main_loading(JNIEnv*,jclass){
 // The start itself, then the first frames behind the opening.
 return std::min(startDone.load(),mapRead?1000:960)*.00072f+(startDone>=1000?warmDone.load():0)*.00028f;}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_warm(JNIEnv*,jclass,jboolean on){warming=on;}
// Another size for the scene, without a new renderer.
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_size(JNIEnv*,jclass,jlong p,jint height){
 try{if(p)((Renderer*)p)->resizeScene(height);}catch(const std::exception& e){__android_log_print(ANDROID_LOG_ERROR,"NeonDrive","%s",e.what());}
}
// What a frame costs the graphics chip the way it is drawn now, or 0.
extern "C" JNIEXPORT jfloat JNICALL Java_tw_neondrive_Main_cost(JNIEnv*,jclass,jlong p){
 if(!p)return 0;const auto& c=Renderer::choices[((Renderer*)p)->dressedCity];return c.settled()?std::max(0.f,c.cost(c.now())):0.f;}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_leave(JNIEnv*,jclass,jboolean on){leaving=on;}
extern "C" JNIEXPORT jstring JNICALL Java_tw_neondrive_Main_model(JNIEnv* e,jclass,jlong p){return e->NewStringUTF(((Renderer*)p)->model.c_str());}
extern "C" JNIEXPORT jboolean JNICALL Java_tw_neondrive_Main_step(JNIEnv* e,jclass,jlong p,jfloat steer,jint buttons,jint cmd,jfloatArray arr,jlong targetRX,jlong targetRZ,jlongArray region,jfloat yaw,jfloat lift,jfloat zoom){
 try{
  float stats[tw_neondrive_Main_METRICS];auto* r=(Renderer*)p;
  if(e->GetArrayLength(arr)<tw_neondrive_Main_METRICS||e->GetArrayLength(region)<2)return false;
  r->render(steer,buttons,cmd,stats,targetRX,targetRZ,yaw,lift,zoom);
  jlong coords[2]={r->sim.regionX,r->sim.regionZ};
  e->SetFloatArrayRegion(arr,0,tw_neondrive_Main_METRICS,stats);e->SetLongArrayRegion(region,0,2,coords);
  return true;
 }
 catch(const std::exception& ex){trouble=ex.what();if(++stumbles>=2)plain=true;__android_log_print(ANDROID_LOG_ERROR,"NeonDrive","%s",ex.what());return false;}
}
extern "C" JNIEXPORT jboolean JNICALL Java_tw_neondrive_Main_loadRoute(JNIEnv* e,jclass,jlong p,jfloatArray pairs,jint theme){
 if(!p||!pairs)return false;
 jsize n=e->GetArrayLength(pairs);
 if(n<4||n%2||n>120000)return false;
 try{
  std::vector<float> xy(n);
  e->GetFloatArrayRegion(pairs,0,n,xy.data());
  return !e->ExceptionCheck()&&((Renderer*)p)->loadRoute(xy,theme);
 }catch(const std::exception&){return false;}
}
extern "C" JNIEXPORT jboolean JNICALL Java_tw_neondrive_Main_race(JNIEnv*,jclass,jlong p,jint kind,jint number,jint city,jint tier,jint hour,jint sky){
 if(!p)return false;
 auto* r=(Renderer*)p;
 if(kind<0){if(r->race.state!=Race::Idle)r->endRace();return true;}
 return kind<=Race::Passing&&r->startRace(kind,number,city&3,tier,hour,sky);
}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_dress(JNIEnv*,jclass,jlong p,jint parts,jint paint,jint glow){
 if(!p)return;
 auto* r=(Renderer*)p;auto level=[&](int k){return std::min(3,(parts>>(2*k))&3);};
 r->sim.parts={level(0),level(1),level(2),level(3)};r->parkedCity.parts=r->sim.parts;
 r->paint=uint32_t(paint)&0xffffffu;r->underglow=uint32_t(glow)&0xffffffu;
}
// The way as pairs of x and z, for the map. Returns how many numbers there are.
extern "C" JNIEXPORT jint JNICALL Java_tw_neondrive_Main_course(JNIEnv* e,jclass,jlong p,jfloatArray out){
 if(!p||!out)return 0;
 const auto& q=((Renderer*)p)->race;float xy[2*Race::mostLegs+4];int n=0;
 if(q.state==Race::Idle||!q.routed())return 0;
 for(int k=1;k<q.legs;k++)if(q.leg[k-1].from+q.leg[k-1].length>q.progress+4.f){xy[n++]=q.leg[k].x;xy[n++]=q.leg[k].z;}
 const auto f=q.pose(q.length,0);xy[n++]=f.x;xy[n++]=f.z;
 if(e->GetArrayLength(out)<n)return 0;
 e->SetFloatArrayRegion(out,0,n,xy);return n;
}
// Navigation: the goal in the metres of the map on show, called some five times a
// second by the thread that draws. out: metres left, metres to the next turn (-1: none),
// its angle, the street after it, 1 if the way reaches the goal; then x, z of the way ahead.
extern "C" JNIEXPORT jint JNICALL Java_tw_neondrive_Main_guide(JNIEnv* e,jclass,jlong p,jfloat x,jfloat z,jboolean on,jfloatArray out){
 if(!p)return 0;auto& g=((Renderer*)p)->sim;
 if(!on||!g.real()){guide.stop();g.led=false;if(g.automatic)g.pilotFree();return 0;}
 guide.to(x,z);g.led=true;if(g.automatic)g.pilotTo(x,z);if(!guide.tick(g.x,g.alt,g.z,g.heading,g.gliding,.2f))return 0;
 const int room=e->GetArrayLength(out);std::vector<float> v{guide.left,guide.turn.in,guide.turn.angle,float(guide.turn.name),guide.whole?1.f:0.f};
 // Close by every point, further on fewer and fewer.
 float last=-1e9f,here=guide.way.empty()?0.f:guide.way[guide.at].along;
 for(size_t i=guide.way.empty()?0:guide.at+1;i<guide.way.size()&&int(v.size())+2<=room;i++){const auto& q=guide.way[i];const float d=q.along-here;if(i+1<guide.way.size()&&q.along-last<std::max(0.f,(d-700.f)*.03f))continue;last=q.along;v.push_back(q.x);v.push_back(q.z);}
 e->SetFloatArrayRegion(out,0,jsize(v.size()),v.data());return jint(v.size());
}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_destroy(JNIEnv*,jclass,jlong p){
 auto* r=(Renderer*)p;
 if(r){
  r->keep(session);r->rubber.save(r->rubberPath);
  // A tour owns a route that only Java can reload, so it stays in memory only.
  if(session.valid&&!session.touring){
   const Renderer::Saved saved{session.sim,session.parked,session.theme,session.weather,session.rays,session.skyTime,session.wetness};
   ND::SessionStore<Renderer::Saved>::save(sessionFile,saved);
  }else if(!sessionFile.empty())remove(sessionFile.c_str());
 }
 delete r;
}
// The reason for the last failure, or an empty text. Asking is taken as all being well again.
extern "C" JNIEXPORT jstring JNICALL Java_tw_neondrive_Main_trouble(JNIEnv* e,jclass,jboolean over){if(over)stumbles=0;return e->NewStringUTF((trouble+(plain?" [plain]":"")+(Renderer::without.empty()?"":" "+Renderer::without)).c_str());}
extern "C" JNIEXPORT void JNICALL Java_tw_neondrive_Main_forget(JNIEnv*,jclass){session.valid=false;forgotten=true;}
