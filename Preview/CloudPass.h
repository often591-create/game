// Included inside Renderer. The 56-step cloud march is stored in a 360 degree
// sky dome instead of running for every screen pixel every frame. Three layers:
// two finished domes are cross-faded while the third is marched a strip at a
// time. Each dome remembers where and when it was marched, and every lookup is
// re-projected from there, so driving and wind stay continuous. Reflections
// that leave the traced scene read the same dome.
struct CloudPass {
 static constexpr uint32_t width=3072,height=768,layers=3,strips=96;
 // One more layer holds the clouds below the eye as the screen sees them (Clouds.glsl, aboveTap).
 static constexpr uint32_t aboveWidth=592,aboveHeight=268;
 // After a jump the new dome is filled this many strips per frame.
 static constexpr uint32_t urgentStrips=12;
 VkImage image{};VkDeviceMemory memory{};VkImageView all{},layer[layers+1]{};
 VkFramebuffer target[layers+1]{};VkRenderPass pass{};VkPipeline march{},above{};
 Buf view{};
 // Matches CloudView in Clouds.glsl. origin: km and wind seconds.
 struct View {float origin[2][4],info[4],aboveFrom[4],aboveLens[4],aboveTurn[4];ND::Air air;} state{}; // From: km and wind. Lens: yaw, focal, shift, where it begins.
 // The picture from above is made a third at a time beside the one on show, a little wider than the screen.
 static constexpr uint32_t aboveParts=3,aboveStep=640;static constexpr float aboveWider=1.09f;
 Frame aboveSeen[2]{};uint32_t aboveShown=0,abovePart=0;bool aboveReady=false;
 Frame snapshot[layers]{};
 uint32_t older=0,newer=1,building=2,strip=0;
 float hour=0,cover=0,blend=1;
 bool ready=false,filled=false,laidOut=false,urgent=false,quick=false,brisk=false,begun=false;float atX=0,atZ=0;
} cloudPass;

// The descriptors need the image and buffer, so this runs before descriptors().
void initCloudImages(){
 auto& c=cloudPass;
 c.view=buffer(sizeof(CloudPass::View)+sizeof(ND::Signs::Glyph),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT,false);
 VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
 ci.imageType=VK_IMAGE_TYPE_2D;ci.format=VK_FORMAT_R16G16B16A16_SFLOAT;ci.extent={CloudPass::width,CloudPass::height,1};
 ci.mipLevels=1;ci.arrayLayers=CloudPass::layers+1;ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;
 ci.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
 CK(vkCreateImage(dev,&ci,nullptr,&c.image));
 VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,c.image,&req);
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
 ai.allocationSize=req.size;ai.memoryTypeIndex=memType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
 CK(vkAllocateMemory(dev,&ai,nullptr,&c.memory));CK(vkBindImageMemory(dev,c.image,c.memory,0));
 c.all=view(c.image,ci.format,false,false,CloudPass::layers+1);
}

// Needs the scene pipeline layout and must run before the scene pipelines,
// which are specialised on `ready`. On failure they march the sky directly.
void initCloudPipelines(){
 auto& c=cloudPass;
 try{
  VkAttachmentDescription at{};at.format=VK_FORMAT_R16G16B16A16_SFLOAT;at.samples=VK_SAMPLE_COUNT_1_BIT;
  // Only the strip inside the render area changes; the rest of a layer stays.
  at.loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
  at.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
  at.initialLayout=at.finalLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  VkAttachmentReference color{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&color;
  VkSubpassDependency dep[2]{};
  dep[0].srcSubpass=VK_SUBPASS_EXTERNAL;dep[0].srcStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  dep[0].dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;dep[0].dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].dstSubpass=VK_SUBPASS_EXTERNAL;dep[1].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[1].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].dstStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;dep[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rp.attachmentCount=1;rp.pAttachments=&at;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=2;rp.pDependencies=dep;
  CK(vkCreateRenderPass(dev,&rp,nullptr,&c.pass));
  for(uint32_t i=0;i<=CloudPass::layers;i++){
   VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
   vi.image=c.image;vi.viewType=VK_IMAGE_VIEW_TYPE_2D;vi.format=at.format;vi.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,i,1};
   CK(vkCreateImageView(dev,&vi,nullptr,&c.layer[i]));
   c.target[i]=framebuf(c.pass,&c.layer[i],1,{CloudPass::width,CloudPass::height});
  }
  c.march=screenPipeline("cloud.vert.spv","cloud_march.spv",layout,c.pass);
  c.ready=true;
  // Only the real city is seen from up there. Without it every pixel works its clouds out itself.
  const bool before=forCity;forCity=true;
  try{c.above=screenPipeline("cloud.vert.spv","cloud_above.spv",layout,c.pass);}catch(const std::exception&){c.above={};}
  forCity=before;
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Cloud dome unavailable, direct sky: %s",e.what());
 }
}

// A full-screen triangle without vertex input, depth or blending. Shaders that
// do not declare the specialization constant ignore it.
VkPipeline screenPipeline(const char* vertex,const char* fragment,VkPipelineLayout use,VkRenderPass into){
 if(leaving)throw std::runtime_error("Leaving");
 VkShaderModule vs=shader(vertex),fs=shader(fragment);
 const VkBool32 chosen[2]={lightCache.ready,forCity};
 const VkSpecializationMapEntry entry[2]={{0,0,sizeof(VkBool32)},{2,sizeof(VkBool32),sizeof(VkBool32)}};
 const VkSpecializationInfo special{2,entry,sizeof(chosen),chosen};
 VkPipelineShaderStageCreateInfo stages[2]{};
 for(int j=0;j<2;j++){auto& s=stages[j];s.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;s.module=j?fs:vs;s.pName="main";s.stage=j?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;}
 stages[1].pSpecializationInfo=&special;
 VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
 VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
 VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
 VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.lineWidth=1;rs.polygonMode=VK_POLYGON_MODE_FILL;
 VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
 VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
 VkPipelineColorBlendAttachmentState blend{};blend.colorWriteMask=15;
 VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};bs.attachmentCount=1;bs.pAttachments=&blend;
 VkDynamicState dyn[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};
 VkPipelineDynamicStateCreateInfo dyns{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dyns.dynamicStateCount=2;dyns.pDynamicStates=dyn;
 VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};info.stageCount=2;info.pStages=stages;info.pVertexInputState=&vi;info.pInputAssemblyState=&ia;
 info.pViewportState=&vp;info.pRasterizationState=&rs;info.pMultisampleState=&ms;info.pDepthStencilState=&ds;info.pColorBlendState=&bs;info.pDynamicState=&dyns;
 info.layout=use;info.renderPass=into;
 VkPipeline result{};const auto status=vkCreateGraphicsPipelines(dev,pipelineCache,1,&info,nullptr,&result);
 vkDestroyShaderModule(dev,vs,nullptr);vkDestroyShaderModule(dev,fs,nullptr);CK(status);return result;
}

void marchDome(uint32_t which,uint32_t first,uint32_t count){
 auto& c=cloudPass;
 const uint32_t w=CloudPass::width/CloudPass::strips;
 VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};bi.renderPass=c.pass;bi.framebuffer=c.target[which];
 bi.renderArea={{int32_t(first*w),0},{count*w,CloudPass::height}};
 vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
 VkViewport vp{0,0,float(CloudPass::width),float(CloudPass::height),0,1};vkCmdSetViewport(cb,0,1,&vp);vkCmdSetScissor(cb,0,1,&bi.renderArea);
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,c.march);
 vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&rtSet,0,nullptr);
 vkCmdPushConstants(cb,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&c.snapshot[which]);
 vkCmdDraw(cb,3,1,0,0);
 vkCmdEndRenderPass(cb);
}

// Outside every render pass, after the light cache and before any pass that
// samples the dome. `frame` is this frame's camera; `refresh` is false for the
// garage and Benchmark A, which never read it.
void updateClouds(Frame frame,float wind,bool refresh,bool city=false){
 auto& c=cloudPass;
 if(!c.ready)return;
 if(!c.laidOut){
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;b.image=c.image;
  b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,CloudPass::layers+1};
  b.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;b.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&b);
  c.laidOut=true;
 }
 uint32_t first=0,count=0,into=0;const Frame seen=[&]{Frame f=frame;f.action[2]=wind;return f;}();
 const bool aloft=refresh&&city&&c.above&&c.filled&&frame.eye[1]>600.f;
 if(refresh){
  frame.action[2]=wind;frame.base[0]=0;
  const float hour=frame.cycle[0],cover=frame.cycle[1];
  const Frame& last=c.snapshot[c.urgent||c.strip?c.building:c.newer];
  const float dx=frame.eye[0]+frame.base[2]-last.eye[0]-last.base[2],
              dz=frame.eye[2]+frame.base[3]-last.eye[2]-last.base[3];
  // Hours wrap at 24.
  float passed=std::abs(hour-c.hour);passed=std::min(passed,24.f-passed);
  const float gone=std::sqrt(dx*dx+dz*dz);
  const float ex=frame.eye[0]+frame.base[2],ez=frame.eye[2]+frame.base[3],pace=std::hypot(ex-c.atX,ez-c.atZ);c.atX=ex;c.atZ=ez;
  const auto plan=ND::DomePlan::next(c.strip,CloudPass::strips,CloudPass::urgentStrips,c.urgent,c.filled,gone,pace,
    passed>.25f||std::abs(cover-c.cover)>.06f,!c.begun||passed>1.f||std::abs(cover-c.cover)>.2f,city&&frame.eye[1]>850.f);
  if(plan.restart){
   // A jump: start a new dome at once and fill it over a few frames, so no
   // single frame marches the whole image. The old domes stay on screen.
   c.strip=0;c.begun=true;
   // After a map jump the old domes have no meaningful parallax. Pin them to
   // the new position instead of stretching them across the distance.
   if(gone>3000.f)for(uint32_t i:{c.older,c.newer}){
    std::copy(frame.eye,frame.eye+3,c.snapshot[i].eye);std::copy(frame.base+2,frame.base+4,c.snapshot[i].base+2);
   }
  }else if(plan.commit){
   if(!c.filled){
    c.older=c.newer=c.building;c.building=(c.newer+1)%CloudPass::layers;
    c.filled=true;c.blend=1;
   }else{
    const uint32_t free=c.older==c.newer?3-c.newer-c.building:c.older;
    c.older=c.newer;c.newer=c.building;c.building=free;c.blend=0;
    c.quick=c.urgent||c.brisk;
   }
   c.strip=0;c.brisk=false;
  }
  c.urgent=plan.hurry;
  // The distance test above compares with the dome now being marched.
  if(c.strip==0){c.snapshot[c.building]=frame;c.hour=hour;c.cover=cover;}
  into=c.building;first=c.strip;
  count=plan.strips;if(count>3)c.brisk=true;
  c.strip+=count;
  if(!c.urgent&&c.older!=c.newer)c.blend=std::min(1.f,float(c.strip)/(c.quick?CloudPass::strips/4:CloudPass::strips));
 }
 auto& s=c.state;
 uint32_t part0=0,parts=0,side=0;
 if(!aloft)c.aboveReady=false;
 else{
  Frame wide=seen;wide.lens[0]/=CloudPass::aboveWider;wide.lens[3]=(.154f+seen.lens[3])/CloudPass::aboveWider-.154f;
  const auto apart=[&](const Frame& a){
   const float dx=seen.eye[0]+seen.base[2]-a.eye[0]-a.base[2],dz=seen.eye[2]+seen.base[3]-a.eye[2]-a.base[3],dy=seen.eye[1]-a.eye[1];
   return dx*dx+dz*dz>2600.f*2600.f||dy*dy>420.f*420.f|| // The way flown since is made up for by aboveTap.
    std::abs(std::remainder(seen.eye[3]-a.eye[3],6.2831853f))>.075f||std::abs(wide.lens[0]/a.lens[0]-1.f)>.06f||std::abs(wide.lens[3]-a.lens[3])>.08f||std::abs(std::remainder(seen.cycle[0]-a.cycle[0],24.f))>.12f||std::abs(seen.cycle[1]-a.cycle[1])>.04f;};
  if(!c.aboveReady||apart(c.aboveSeen[c.aboveShown])){side=c.aboveShown;c.aboveSeen[side]=wide;parts=CloudPass::aboveParts;c.abovePart=0;c.aboveReady=true;} // A jump: all of it at once.
  else{side=1-c.aboveShown;if(!c.abovePart)c.aboveSeen[side]=wide;part0=c.abovePart;parts=1;if(++c.abovePart==CloudPass::aboveParts){c.abovePart=0;c.aboveShown=side;}}
  const Frame& f=c.aboveSeen[c.aboveShown];
  s.aboveFrom[0]=(f.eye[0]+f.base[2])*.001f;s.aboveFrom[1]=f.eye[1]*.001f;s.aboveFrom[2]=(f.eye[2]+f.base[3])*.001f;s.aboveFrom[3]=f.action[2];
  s.aboveLens[0]=f.eye[3];s.aboveLens[1]=f.lens[0];s.aboveLens[2]=f.lens[3];s.aboveLens[3]=float(c.aboveShown*CloudPass::aboveStep);
 }
 {float drift=(wind-s.aboveFrom[3])/720.f;drift-=std::floor(drift+.5f);s.aboveTurn[0]=std::sin(s.aboveLens[0]);s.aboveTurn[1]=std::cos(s.aboveLens[0]);s.aboveTurn[2]=10.f*drift;}
 s.air=ND::Air::of(frame.cycle[0],frame.cycle[1],frame.climate[0],frame.sunlight[3],city);
 const uint32_t shown[2]={c.older,c.newer};
 for(int i=0;i<2;i++){
  const Frame& f=c.snapshot[shown[i]];
  s.origin[i][0]=(f.eye[0]+f.base[2])*.001f;s.origin[i][1]=std::min(f.eye[1],700.f)*.001f;
  s.origin[i][2]=(f.eye[2]+f.base[3])*.001f;s.origin[i][3]=f.action[2];
 }
 s.info[0]=float(c.older);s.info[1]=float(c.newer);
 s.info[2]=c.older==c.newer?1.f:c.blend;s.info[3]=c.filled?aloft?2.f:1.f:0.f;
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,0,nullptr);
 vkCmdUpdateBuffer(cb,c.view.b,0,sizeof(s),&s);
 VkMemoryBarrier written{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
 written.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;written.dstAccessMask=VK_ACCESS_UNIFORM_READ_BIT;
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&written,0,nullptr,0,nullptr);
 if(count)marchDome(into,first,count);
 if(aloft){
  VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};bi.renderPass=c.pass;bi.framebuffer=c.target[CloudPass::layers];
  const uint32_t x0=CloudPass::aboveWidth*part0/CloudPass::aboveParts,x1=CloudPass::aboveWidth*(part0+parts)/CloudPass::aboveParts;
  bi.renderArea={{int32_t(side*CloudPass::aboveStep+x0),0},{x1-x0,CloudPass::aboveHeight}};
  vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
  VkViewport vp{float(side*CloudPass::aboveStep),0,float(CloudPass::aboveWidth),float(CloudPass::aboveHeight),0,1};vkCmdSetViewport(cb,0,1,&vp);vkCmdSetScissor(cb,0,1,&bi.renderArea);
  vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,c.above);
  vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&rtSet,0,nullptr);
  vkCmdPushConstants(cb,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&c.aboveSeen[side]);
  vkCmdDraw(cb,3,1,0,0);
  vkCmdEndRenderPass(cb);
 }
}

void destroyCloudPass(){
 auto& c=cloudPass;
 vkDestroyPipeline(dev,c.march,nullptr);vkDestroyPipeline(dev,c.above,nullptr);
 for(uint32_t i=0;i<=CloudPass::layers;i++){vkDestroyFramebuffer(dev,c.target[i],nullptr);vkDestroyImageView(dev,c.layer[i],nullptr);}
 vkDestroyRenderPass(dev,c.pass,nullptr);
 vkDestroyImageView(dev,c.all,nullptr);vkDestroyImage(dev,c.image,nullptr);vkFreeMemory(dev,c.memory,nullptr);
 drop(c.view);c={};
}
