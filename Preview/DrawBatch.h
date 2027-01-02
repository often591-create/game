// Included inside Renderer. The indirect buffer has one host-coherent
// region per flight. The selected flight's fence has signalled before use.
ND::DrawPlan cityPlan;
Visibility fine;
std::array<Visibility::Mesh,Stream::base[3]> tileBounds;
Visibility::Mesh routeBounds;
unsigned indirectLimit=0;
static constexpr size_t fineStride=sizeof(VkDrawIndirectCommand)*Visibility::limit;
Buf cityDraws{};
bool multiCity=false,computeCity=false;
struct CullResources {
 VkDescriptorSetLayout setLayout{};
 VkDescriptorPool pool{};
 VkDescriptorSet set{};
 VkPipelineLayout layout{};
 VkPipeline pipeline{};
} cull;
static constexpr size_t cityStride=sizeof(VkDrawIndirectCommand)*ND::DrawPlan::capacity;
static_assert(sizeof(ND::DrawPlan::Command)==sizeof(VkDrawIndirectCommand));
static_assert(offsetof(ND::DrawPlan::Command,firstInstance)==offsetof(VkDrawIndirectCommand,firstInstance));
std::array<uint64_t,2> uploadedCity{};

void enableDrawBatch(const VkPhysicalDeviceProperties& properties,VkPhysicalDeviceFeatures& enabled,VkQueueFlags flags){
 VkPhysicalDeviceFeatures supported{};
 vkGetPhysicalDeviceFeatures(gpu,&supported);
 indirectLimit=properties.limits.maxDrawIndirectCount;
 multiCity=supported.multiDrawIndirect&&supported.drawIndirectFirstInstance&&
           properties.limits.maxDrawIndirectCount>=ND::DrawPlan::capacity;
 if(multiCity)enabled.multiDrawIndirect=enabled.drawIndirectFirstInstance=VK_TRUE;
 computeCity=multiCity&&(flags&VK_QUEUE_COMPUTE_BIT);
}

void releaseCityCompute(){
 vkDestroyPipeline(dev,cull.pipeline,nullptr);
 vkDestroyPipelineLayout(dev,cull.layout,nullptr);
 vkDestroyDescriptorPool(dev,cull.pool,nullptr);
 vkDestroyDescriptorSetLayout(dev,cull.setLayout,nullptr);
 cull={};
}
void initCityCompute(){
 VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
 VkDescriptorSetLayoutCreateInfo sl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
 sl.bindingCount=1;sl.pBindings=&binding;
 CK(vkCreateDescriptorSetLayout(dev,&sl,nullptr,&cull.setLayout));
 VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};
 VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
 poolInfo.maxSets=poolInfo.poolSizeCount=1;poolInfo.pPoolSizes=&size;
 CK(vkCreateDescriptorPool(dev,&poolInfo,nullptr,&cull.pool));
 VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
 alloc.descriptorPool=cull.pool;alloc.descriptorSetCount=1;alloc.pSetLayouts=&cull.setLayout;
 CK(vkAllocateDescriptorSets(dev,&alloc,&cull.set));
 VkDescriptorBufferInfo storage{cityDraws.b,0,VK_WHOLE_SIZE};
 VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
 write.dstSet=cull.set;write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
 write.pBufferInfo=&storage;
 vkUpdateDescriptorSets(dev,1,&write,0,nullptr);
 VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(ND::DrawPlan::Push)};
 VkPipelineLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
 layoutInfo.setLayoutCount=layoutInfo.pushConstantRangeCount=1;
 layoutInfo.pSetLayouts=&cull.setLayout;layoutInfo.pPushConstantRanges=&push;
 CK(vkCreatePipelineLayout(dev,&layoutInfo,nullptr,&cull.layout));
 VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
 info.layout=cull.layout;info.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
 info.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;info.stage.pName="main";info.stage.module=shader("city.comp.spv");
 auto status=vkCreateComputePipelines(dev,pipelineCache,1,&info,nullptr,&cull.pipeline);
 vkDestroyShaderModule(dev,info.stage.module,nullptr);
 CK(status);
}
void initDrawBatch(){
 const VkDeviceSize bytes=uploadedCity.size()*(cityStride+fineStride);
 if(computeCity)try{
  cityDraws=buffer(bytes,VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT|VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,true);
  initCityCompute();
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_WARN,"NeonDrive","City compute fallback: %s",e.what());
  releaseCityCompute();
  computeCity=false;
 }
 if(multiCity&&!cityDraws.b)try{
  cityDraws=buffer(bytes,VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,true);
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_WARN,"NeonDrive","City indirect fallback: %s",e.what());
  multiCity=false;
 }
 __android_log_print(ANDROID_LOG_INFO,"NeonDrive","City multiDrawIndirect=%d compute=%d",int(multiCity),int(computeCity));
}
void destroyDrawBatch(){releaseCityCompute();drop(cityDraws);}

// Outside the render pass. Only the selected flight's region is accessed.
void prepareCity(unsigned slot,float x,float z,float sa,float ca,float tanFov,bool reference){
 ND::DrawPlan::Camera camera{x,z,sa,ca,tanFov};
 if(reference||!computeCity){cityPlan.prepare(camera);return;}
 ND::DrawPlan::Push push;
 if(!cityPlan.prepareGpu(slot,camera,cityDraws.ptr,push))return;
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,cull.pipeline);
 vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,cull.layout,0,1,&cull.set,0,nullptr);
 vkCmdPushConstants(cb,cull.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(push),&push);
 vkCmdDispatch(cb,(push.count+63)/64,1,1);
 VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
 barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;
 barrier.dstAccessMask=VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT,0,
                      1,&barrier,0,nullptr,0,nullptr);
}
void drawCity(unsigned slot,bool reference){
 const auto n=!reference&&computeCity?cityPlan.total():cityPlan.count();
 if(!n)return;
 if(reference||!multiCity){
  // Direct draws support nonzero firstInstance independently of the
  // drawIndirectFirstInstance feature. Both routes use the same vertex shader.
  for(uint32_t i=0;i<n;i++){
   const auto& d=cityPlan.data()[i];
   vkCmdDraw(cb,d.vertexCount,d.instanceCount,d.firstVertex,d.firstInstance);
  }
  return;
 }
 VkDeviceSize offset=slot*cityStride;
 if(!computeCity&&uploadedCity[slot]!=cityPlan.generation()){
  memcpy(static_cast<char*>(cityDraws.ptr)+offset,cityPlan.data(),n*sizeof(VkDrawIndirectCommand));
  uploadedCity[slot]=cityPlan.generation();
 }
 vkCmdDrawIndirect(cb,cityDraws.b,offset,n,sizeof(VkDrawIndirectCommand));
}

// Compact only raster commands. Reserve a disjoint area after both coarse
// flights, so switching between paths never invalidates a cached GPU list.
bool prepareFine(unsigned slot,const Visibility::View& view,DrawPlan::Camera camera,bool route,
                 const std::vector<V>& actors,const uint32_t* starts,int cars,float ox,float oz,
                 uint32_t dynamicStart,uint32_t extra,unsigned& movingDraws){
 fine.begin();
#ifdef HOST_VIEW
 if(getenv("COARSE"))return false; // The path taken when a view needs too many draws.
#endif
 if(!route)cityPlan.prepare(camera);
 unsigned n=route?1:cityPlan.count();bool standing=route;
 // An occluder must also belong to a submitted tile of this generation.
 auto visit=[&](bool collect){
  for(unsigned i=0;i<n;++i){
   float x=0,z=0;
   auto* mesh=&routeBounds;
   DrawPlan::Command d{roadVertices,1,Stream::maxVertices,0};
   if(!route){
    auto& t=cache.live.chunks[cityPlan.tileIndex(i)];
    x=cache.live.dx(t);z=cache.live.dz(t);
    if(!t.count)continue;
    standing=true;mesh=&tileBounds[t.slot];d=cityPlan.data()[i];
   }
   if(collect){
    for(auto& w:mesh->walls)fine.cover(view,w,x,z);fine.screens(view,*mesh,x,z);
   }else if(!fine.add(view,*mesh,x,z,d))return false;
  }
  return true;
 };
 visit(true);
 if(starts[0])fine.append(Visibility::Keep,dynamicStart,starts[0]);
 for(int i=0;i<cars;i++){
  unsigned first=starts[i],size=starts[i+1]-first;
  if(!size)continue;
  auto b=Visibility::Bounds::of(actors.data()+first,size);
  if(!fine.append(fine.classify(view,b,-ox,-oz),dynamicStart+first,size))return false;
 }
 if(extra)fine.append(Visibility::Keep,dynamicStart+starts[cars],extra);
 movingDraws=fine.count;
 if(!visit(false)||(standing&&!fine.outside&&!fine.hidden))return false;
 if(!route&&sim.real())fine.sort(movingDraws);
 // Cap CPU submissions on devices without multi-draw. Overflow selects
 // the original conservative renderer, never a truncated draw list.
 if(!multiCity&&fine.count>96)return false;
 if(multiCity&&fine.count){
  size_t offset=2*cityStride+slot*fineStride;
  memcpy(static_cast<char*>(cityDraws.ptr)+offset,fine.commands.data(),fine.count*sizeof(VkDrawIndirectCommand));
 }
 return true;
}
uint32_t horizonAt=Stream::maxVertices; // Where the one on show lies.
bool horizonNear=false;                   // It also stands in for tiles close by.
bool tilesSeen=true;                     // Of the nearest cells any is in view.
// Cells of the skyline wherever no detailed tile stands.
std::vector<DrawPlan::Command> horizon;unsigned horizonLand=0,horizonWall=0,horizonSolid=0;
void prepareHorizon(bool real,const Visibility::View& view){
 tilesSeen=horizonNear=false;horizon.clear();horizonLand=horizonWall=horizonSolid=0;if(!real||!distantReady)return;
 const auto& far=Real::skyline();const int lx=cache.live.x,lz=cache.live.z,cx=far.CX-lx,cz=far.CZ-lz;
 const uint32_t shift=(uint32_t(cx)&255u)|((uint32_t(cz)&255u)<<8);
 std::array<bool,81> stands{};bool lacking=false;
 for(const auto& t:cache.live.chunks){const int i=int(cache.live.dx(t)/Stream::width),j=int(cache.live.dz(t)/Stream::width);if(t.count)stands[size_t((j+4)*9+i+4)]=true;else lacking=true;}
 unsigned gap=0;int family=0;
 // Streets and town beyond the detailed tiles are hidden from the ground.
 const bool aloft=view.y-Real::city().terrain(sim.x,sim.z)>25.f;
 for(const auto& c:far.cells){
  for(;family<c.family;family++){(family?horizonWall:horizonLand)=unsigned(horizon.size());gap=1u<<20;} // They come sorted.
  if(c.air&&!aloft&&!lacking){gap=1u<<20;continue;}
  const int ax=c.x-lx,az=c.z-lz;const bool under=std::abs(ax)<=4&&std::abs(az)<=4;
  if(!c.count||under&&stands[size_t((az+4)*9+ax+4)]){gap=1u<<20;continue;}
  const float x=(c.x-lx)*Stream::width,z=(c.z-lz)*Stream::width;
  if(fine.classify(view,{x+c.x0,c.y0,z+c.z0,x+c.x1,c.y1,z+c.z1})!=Visibility::Keep){gap+=c.count;continue;}
  tilesSeen|=under;const uint32_t first=horizonAt+c.first;
  if(!horizon.empty()&&gap<=600&&horizon.back().firstVertex+horizon.back().vertexCount+gap==first)horizon.back().vertexCount+=gap+c.count;
  else horizon.push_back({c.count,1,first,shift});
  gap=0;
 }
 for(;family<2;family++)(family?horizonWall:horizonLand)=unsigned(horizon.size());
 horizonSolid=unsigned(horizon.size());
 horizon.push_back({uint32_t(far.verts.size())-far.water,1,horizonAt+far.water,shift});
}
void drawHorizon(unsigned first,unsigned end){
 for(;first<end;first++){const auto& d=horizon[first];vkCmdDraw(cb,d.vertexCount,1,d.firstVertex,d.firstInstance);}
}
void drawFine(unsigned slot,unsigned first,unsigned end){
 if(!multiCity){
  for(unsigned i=first;i<end;i++){
   const auto& d=fine.commands[i];
   vkCmdDraw(cb,d.vertexCount,1,d.firstVertex,d.firstInstance);
  }
  return;
 }
 while(first<end){
  unsigned count=std::min(indirectLimit,end-first);
  VkDeviceSize offset=2*cityStride+slot*fineStride+first*sizeof(VkDrawIndirectCommand);
  vkCmdDrawIndirect(cb,cityDraws.b,offset,count,sizeof(VkDrawIndirectCommand));
  first+=count;
 }
}
