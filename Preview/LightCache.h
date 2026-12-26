// Included inside Renderer. Two GPU-only textures, rewritten every frame from the
// current sun and cloud cover before any sky sample reads them. There is no
// invalidation rule to get wrong. The grids are finer than the 128 texel source.
struct LightCache {
 static constexpr uint32_t side=256,heights=48,plane=1024;
 Img depth{},shaft{};
 VkSampler sampler{};
 VkDescriptorSetLayout setLayout{};
 VkDescriptorPool pool{};
 VkDescriptorSet set{};
 VkPipelineLayout layout{};
 VkPipeline pipeline{};
 bool ready=false;
 // Sun direction and cover the tables were last computed for.
 std::array<float,4> built{};
} lightCache;
struct LightPush {float sun[4];int32_t size[4];};

static bool lightFormats(VkPhysicalDevice device){
 VkFormatProperties p{};
 vkGetPhysicalDeviceFormatProperties(device,VK_FORMAT_R16_SFLOAT,&p);
 const auto needed=VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
 VkPhysicalDeviceFeatures f{};
 vkGetPhysicalDeviceFeatures(device,&f);
 return (p.optimalTilingFeatures&needed)==needed&&f.shaderStorageImageExtendedFormats;
}
Img lightImage(VkImageType type,VkExtent3D extent){
 Img i{};
 VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
 ci.imageType=type;ci.format=VK_FORMAT_R16_SFLOAT;ci.extent=extent;ci.mipLevels=ci.arrayLayers=1;
 ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;
 ci.usage=VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
 try{
  CK(vkCreateImage(dev,&ci,nullptr,&i.im));
  VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,i.im,&req);
  VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize=req.size;ai.memoryTypeIndex=memType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  CK(vkAllocateMemory(dev,&ai,nullptr,&i.mem));CK(vkBindImageMemory(dev,i.im,i.mem,0));
  i.view=view(i.im,ci.format,false,type==VK_IMAGE_TYPE_3D);
 }catch(...){dropImage(i);throw;}
 return i;
}
void dropImage(Img& i){
 vkDestroyImageView(dev,i.view,nullptr);vkDestroyImage(dev,i.im,nullptr);vkFreeMemory(dev,i.mem,nullptr);i={};
}
void releaseLightCompute(){
 auto& c=lightCache;
 vkDestroyPipeline(dev,c.pipeline,nullptr);vkDestroyPipelineLayout(dev,c.layout,nullptr);
 vkDestroyDescriptorPool(dev,c.pool,nullptr);vkDestroyDescriptorSetLayout(dev,c.setLayout,nullptr);
 c.pipeline={};c.layout={};c.pool={};c.set={};c.setLayout={};
}
void destroyLightCache(){
 releaseLightCompute();
 dropImage(lightCache.depth);dropImage(lightCache.shaft);
 vkDestroySampler(dev,lightCache.sampler,nullptr);
 lightCache={};
}
// The sky descriptors always need legal images. Without storage support they
// hold one texel and CACHED_LIGHT stays false, which is the direct evaluation.
void initLightCache(){
 auto& c=lightCache;
 VkSamplerCreateInfo sam{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
 sam.minFilter=sam.magFilter=VK_FILTER_LINEAR;
 sam.addressModeU=sam.addressModeV=VK_SAMPLER_ADDRESS_MODE_REPEAT;sam.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
 CK(vkCreateSampler(dev,&sam,nullptr,&c.sampler));
 if(lightStorage)try{
  c.depth=lightImage(VK_IMAGE_TYPE_3D,{LightCache::side,LightCache::side,LightCache::heights});
  c.shaft=lightImage(VK_IMAGE_TYPE_2D,{LightCache::plane,LightCache::plane,1});
  VkDescriptorSetLayoutBinding b[6]{};
  for(uint32_t i=0;i<6;i++)b[i]={i+2,i<4?VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
  VkDescriptorSetLayoutCreateInfo sl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  sl.bindingCount=6;sl.pBindings=b;
  CK(vkCreateDescriptorSetLayout(dev,&sl,nullptr,&c.setLayout));
  VkDescriptorPoolSize sizes[]={{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,4},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,2}};
  VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  pi.maxSets=1;pi.poolSizeCount=2;pi.pPoolSizes=sizes;
  CK(vkCreateDescriptorPool(dev,&pi,nullptr,&c.pool));
  VkDescriptorSetAllocateInfo al{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  al.descriptorPool=c.pool;al.descriptorSetCount=1;al.pSetLayouts=&c.setLayout;
  CK(vkAllocateDescriptorSets(dev,&al,&c.set));
  const VkImageView views[]={clouds.view,beam.view,erosion.view,lightField.view,c.depth.view,c.shaft.view};
  VkDescriptorImageInfo info[6]{};VkWriteDescriptorSet write[6]{};
  for(uint32_t i=0;i<6;i++){
   info[i]={i<4?cloudSampler:VK_NULL_HANDLE,views[i],i<4?VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:VK_IMAGE_LAYOUT_GENERAL};
   write[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;write[i].dstSet=c.set;write[i].dstBinding=i+2;
   write[i].descriptorCount=1;write[i].descriptorType=b[i].descriptorType;write[i].pImageInfo=&info[i];
  }
  vkUpdateDescriptorSets(dev,6,write,0,nullptr);
  VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(LightPush)};
  VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  li.setLayoutCount=li.pushConstantRangeCount=1;li.pSetLayouts=&c.setLayout;li.pPushConstantRanges=&push;
  CK(vkCreatePipelineLayout(dev,&li,nullptr,&c.layout));
  VkComputePipelineCreateInfo info2{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
  info2.layout=c.layout;info2.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  info2.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;info2.stage.pName="main";info2.stage.module=shader("light.comp.spv");
  auto status=vkCreateComputePipelines(dev,pipelineCache,1,&info2,nullptr,&c.pipeline);
  vkDestroyShaderModule(dev,info2.stage.module,nullptr);
  CK(status);
  c.ready=true;
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Light cache unavailable, direct evaluation: %s",e.what());
  releaseLightCompute();dropImage(c.depth);dropImage(c.shaft);
 }
 if(!c.ready){
  c.depth=image(VK_FORMAT_R8G8B8A8_UNORM,false,1);
  c.shaft=image(VK_FORMAT_R8G8B8A8_UNORM,false,0,1);
 }
 __android_log_print(ANDROID_LOG_INFO,"NeonDrive","Light cache=%d",int(c.ready));
}
void lightBarrier(VkImageLayout from,VkImageLayout to,VkAccessFlags src,VkAccessFlags dst,VkPipelineStageFlags a,VkPipelineStageFlags b){
 VkImageMemoryBarrier m[2]{};
 for(int i=0;i<2;i++){
  m[i].sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;m[i].srcQueueFamilyIndex=m[i].dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
  m[i].image=i?lightCache.shaft.im:lightCache.depth.im;m[i].subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  m[i].oldLayout=from;m[i].newLayout=to;m[i].srcAccessMask=src;m[i].dstAccessMask=dst;
 }
 vkCmdPipelineBarrier(cb,a,b,0,0,nullptr,0,nullptr,2,m);
}
// Outside every render pass. The previous frame may still be reading, so wait
// for its fragment work before discarding the old contents.
void refreshLight(const float* sun,float cover){
 auto& c=lightCache;
 if(!c.ready)return;
 // The tables depend only on the sun and the cloud cover. Keep the last ones
 // until the sun has turned about a quarter degree or the cover has changed.
 auto& last=c.built;
 if(last[0]*sun[0]+last[1]*sun[1]+last[2]*sun[2]>.99999f&&std::abs(last[3]-cover)<.004f)return;
 last={sun[0],sun[1],sun[2],cover};
 lightBarrier(VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL,0,VK_ACCESS_SHADER_WRITE_BIT,
              VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,c.pipeline);
 vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,c.layout,0,1,&c.set,0,nullptr);
 LightPush push{{sun[0],sun[1],sun[2],cover},{int32_t(LightCache::side),int32_t(LightCache::side),int32_t(LightCache::heights),0}};
 vkCmdPushConstants(cb,c.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(push),&push);
 vkCmdDispatch(cb,LightCache::side/8,LightCache::side/8,LightCache::heights);
 push.size[0]=push.size[1]=int32_t(LightCache::plane);push.size[2]=0;
 vkCmdPushConstants(cb,c.layout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(push),&push);
 vkCmdDispatch(cb,LightCache::plane/8,LightCache::plane/8,1);
 lightBarrier(VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_ACCESS_SHADER_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT,
              VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
}
