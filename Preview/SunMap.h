// Included inside Renderer. Two depth pictures of the streets as the sun sees
// them: one of the blocks around the car, one of the whole neighbourhood. Near
// the car shadows are traced. Further away they come from here, where a ray per
// pixel through a dense town cost more than everything else in the frame.
//
// A picture is only taken again when the car has moved on, the sun has turned
// or other tiles have come into view. The new one grows a few tiles per frame
// next to the old one, which stays in use until then, so no frame has to carry
// it all. Moving cars and people have a small picture of their own, taken anew
// in every frame. So beyond a few car lengths no shadow needs a ray.
struct SunMap {
 static constexpr uint32_t side=2048,layers=2;
 // Half the width covered, how far ahead of the camera its middle lies, how
 // far that may drift before the next picture, and the depth covered.
 struct Reach {float half,ahead,drift,depth;};
 static constexpr Reach reach[layers]={{124.f,52.f,20.f,520.f},{520.f,300.f,90.f,1500.f}};
 static constexpr uint32_t budget=180000; // Corners per frame.
 static constexpr uint32_t count=layers*2+1,movers=layers*2,small=side/2; // The last is for what moves.
 static constexpr Reach moving={74.f,62.f,0.f,260.f};
 VkImage image{};VkDeviceMemory memory{};VkImageView all{},view[count]{};VkFramebuffer target[count]{};
 VkSampler sampler{};VkRenderPass pass{},more{};VkPipelineLayout layout{};VkPipeline pipeline{};Buf data{};
 bool ready=false;uint32_t extent=1;unsigned revision=0;
 // What each picture shows. The middle is kept in the coordinates of a region.
 struct Shot {bool valid=false;uint32_t at=0;double x=0,z=0;float y=0;int64_t rx=0,rz=0;float sun[3]{},right[3]{},up[3]{};unsigned revision=0;} shot[layers],next;
 int building=-1,rest[layers]{};bool filled=false;std::vector<std::pair<int,int>> drawn;
 // As in street.frag.
 struct Block {float right[layers+1][4],up[layers+1][4],dir[layers+1][4],centre[layers+1][4];} block{};
} sunMap;
struct SunPush {float right[4],up[4],dir[4],centre[4];};
void destroySunMap(){
 auto& m=sunMap;
 vkDestroyPipeline(dev,m.pipeline,nullptr);vkDestroyPipelineLayout(dev,m.layout,nullptr);
 for(uint32_t i=0;i<SunMap::count;i++){vkDestroyFramebuffer(dev,m.target[i],nullptr);vkDestroyImageView(dev,m.view[i],nullptr);}
 vkDestroyImageView(dev,m.all,nullptr);vkDestroyImage(dev,m.image,nullptr);vkFreeMemory(dev,m.memory,nullptr);
 vkDestroyRenderPass(dev,m.pass,nullptr);vkDestroyRenderPass(dev,m.more,nullptr);vkDestroySampler(dev,m.sampler,nullptr);if(m.data.b)drop(m.data);
 m=SunMap{};
}
// The shaders need legal pictures even where the format cannot be compared with
// filtering. Then they hold one texel and SUNMAP stays false: all rays.
void initSunMap(){
 auto& m=sunMap;VkFormatProperties support{};vkGetPhysicalDeviceFormatProperties(gpu,VK_FORMAT_D16_UNORM,&support);
 const auto needed=VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT|VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT;
 if((support.optimalTilingFeatures&needed)!=needed)throw std::runtime_error("No sampled depth");
 m.ready=(support.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)!=0;m.extent=m.ready?SunMap::side:1;
#ifdef HOST_VIEW
 if(getenv("NOSUNMAP"))for(auto& c:choices)c.force(0);
 if(getenv("SUNMAPS"))for(auto& c:choices)c.force(atoi(getenv("SUNMAPS")));
#endif
 VkSamplerCreateInfo sam{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sam.minFilter=sam.magFilter=m.ready?VK_FILTER_LINEAR:VK_FILTER_NEAREST;
 sam.addressModeU=sam.addressModeV=sam.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;sam.compareEnable=VK_TRUE;sam.compareOp=VK_COMPARE_OP_LESS_OR_EQUAL;
 CK(vkCreateSampler(dev,&sam,nullptr,&m.sampler));
 VkAttachmentDescription at{};at.format=VK_FORMAT_D16_UNORM;at.samples=VK_SAMPLE_COUNT_1_BIT;at.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;at.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
 at.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;at.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;at.finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
 VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.pDepthStencilAttachment=&ref;
 const VkPipelineStageFlags tests=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
 VkSubpassDependency dep[2]={{VK_SUBPASS_EXTERNAL,0,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|tests,tests,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT|VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,0},
  {0,VK_SUBPASS_EXTERNAL,tests,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT,0}};
 VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=1;rp.pAttachments=&at;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=2;rp.pDependencies=dep;
 CK(vkCreateRenderPass(dev,&rp,nullptr,&m.pass));
 at.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;at.initialLayout=at.finalLayout;CK(vkCreateRenderPass(dev,&rp,nullptr,&m.more));
 VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};ci.imageType=VK_IMAGE_TYPE_2D;ci.format=VK_FORMAT_D16_UNORM;ci.extent={m.extent,m.extent,1};ci.mipLevels=1;ci.arrayLayers=SunMap::count;
 ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;ci.usage=VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
 CK(vkCreateImage(dev,&ci,nullptr,&m.image));VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,m.image,&req);
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.allocationSize=req.size;ai.memoryTypeIndex=memType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
 CK(vkAllocateMemory(dev,&ai,nullptr,&m.memory));CK(vkBindImageMemory(dev,m.image,m.memory,0));
 VkImageViewCreateInfo vc{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};vc.image=m.image;vc.format=ci.format;vc.viewType=VK_IMAGE_VIEW_TYPE_2D_ARRAY;vc.subresourceRange={VK_IMAGE_ASPECT_DEPTH_BIT,0,1,0,SunMap::count};
 CK(vkCreateImageView(dev,&vc,nullptr,&m.all));vc.viewType=VK_IMAGE_VIEW_TYPE_2D;vc.subresourceRange.layerCount=1;
 for(uint32_t i=0;i<SunMap::count;i++){
  vc.subresourceRange.baseArrayLayer=i;CK(vkCreateImageView(dev,&vc,nullptr,&m.view[i]));
  VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};fi.renderPass=m.pass;fi.attachmentCount=1;fi.pAttachments=&m.view[i];fi.width=fi.height=m.extent;fi.layers=1;CK(vkCreateFramebuffer(dev,&fi,nullptr,&m.target[i]));
 }
 m.data=buffer(sizeof(SunMap::Block),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT,false);
 VkPushConstantRange push{VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(SunPush)};VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.pushConstantRangeCount=1;li.pPushConstantRanges=&push;
 CK(vkCreatePipelineLayout(dev,&li,nullptr,&m.layout));
 VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stage.stage=VK_SHADER_STAGE_VERTEX_BIT;stage.module=shader("sun.vert.spv");stage.pName="main";
 VkVertexInputBindingDescription bind{0,sizeof(V),VK_VERTEX_INPUT_RATE_VERTEX};VkVertexInputAttributeDescription attr{0,0,VK_FORMAT_R32G32B32_SFLOAT,0};
 VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};vi.vertexBindingDescriptionCount=vi.vertexAttributeDescriptionCount=1;vi.pVertexBindingDescriptions=&bind;vi.pVertexAttributeDescriptions=&attr;
 VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
 VkViewport port{0,0,float(m.extent),float(m.extent),0,1};VkRect2D cut{{0,0},{m.extent,m.extent}};
 VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;vp.pViewports=&port;vp.pScissors=&cut;
 VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.lineWidth=1;rs.polygonMode=VK_POLYGON_MODE_FILL;rs.depthBiasEnable=VK_TRUE;rs.depthBiasConstantFactor=2.f;rs.depthBiasSlopeFactor=1.6f;
 VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
 VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};ds.depthTestEnable=ds.depthWriteEnable=VK_TRUE;ds.depthCompareOp=VK_COMPARE_OP_LESS;
 VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};info.stageCount=1;info.pStages=&stage;info.pVertexInputState=&vi;info.pInputAssemblyState=&ia;info.pViewportState=&vp;
 info.pRasterizationState=&rs;info.pMultisampleState=&ms;info.pDepthStencilState=&ds;info.layout=m.layout;info.renderPass=m.pass;
 VkDynamicState free[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};dy.dynamicStateCount=2;dy.pDynamicStates=free;info.pDynamicState=&dy;
 const auto status=vkCreateGraphicsPipelines(dev,pipelineCache,1,&info,nullptr,&m.pipeline);vkDestroyShaderModule(dev,stage.module,nullptr);CK(status);
}
// Adds tiles to the picture in the making, up to a number of corners. True once
// nothing is missing. A tile that was exchanged meanwhile counts as drawn; the
// revision noted at the start brings on the next picture.
bool growSunMap(uint32_t layer,double ox,double oz,uint32_t budget,bool fresh){
 auto& m=sunMap;auto& s=m.next;const auto& r=SunMap::reach[layer];const float* e=s.right;const float* f=s.up;
 SunPush p{};for(int k=0;k<3;k++){p.right[k]=e[k]/r.half;p.up[k]=f[k]/r.half;p.dir[k]=-s.sun[k]/(2.f*r.depth);}
 p.centre[0]=float(s.x-ox);p.centre[1]=s.y;p.centre[2]=float(s.z-oz);
 VkClearValue clear{};clear.depthStencil={1,0};VkRenderPassBeginInfo b{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};b.renderPass=fresh?m.pass:m.more;b.framebuffer=m.target[s.at];b.renderArea.extent={m.extent,m.extent};b.clearValueCount=1;b.pClearValues=&clear;
 vkCmdBeginRenderPass(cb,&b,VK_SUBPASS_CONTENTS_INLINE);
 VkViewport port{0,0,float(m.extent),float(m.extent),0,1};vkCmdSetViewport(cb,0,1,&port);vkCmdSetScissor(cb,0,1,&b.renderArea);
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,m.pipeline);vkCmdPushConstants(cb,m.layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(p),&p);
 VkDeviceSize off=0;vkCmdBindVertexBuffers(cb,0,1,&town.b,&off);
 bool complete=true;uint32_t used=0;
 for(const auto& t:cache.live.chunks){
  if(!t.count)continue;const float dx=cache.live.dx(t),dz=cache.live.dz(t);
  // A tile counts if its box, with the towers on it, touches the picture.
  const float qx=dx+125.f-p.centre[0],qz=dz+125.f-p.centre[2],a=std::abs(qx*e[0]+qz*e[2]),c0=qx*f[0]+qz*f[2];
  const float wide=125.f*(std::abs(e[0])+std::abs(e[2])),deep=125.f*(std::abs(f[0])+std::abs(f[2])),low=(-20.f-s.y)*f[1],high=(330.f-s.y)*f[1];
  if(a>r.half+wide+30.f||c0-deep-30.f+std::min(low,high)>r.half||c0+deep+30.f+std::max(low,high)<-r.half)continue;
  const std::pair<int,int> cell{int(std::llround((ox+dx)/Stream::width)),int(std::llround((oz+dz)/Stream::width))};
  if(std::find(m.drawn.begin(),m.drawn.end(),cell)!=m.drawn.end())continue;
  if(used&&used+t.count>budget){complete=false;continue;}
  used+=t.count;m.drawn.push_back(cell);
  const int cx=int(std::lround(dx/Stream::width)),cz=int(std::lround(dz/Stream::width));
  vkCmdDraw(cb,t.count,1,t.offset(),(uint32_t(cx)&255u)|((uint32_t(cz)&255u)<<8));
 }
 vkCmdEndRenderPass(cb);return complete;
}
// Outside every render pass, once per frame. sun: towards the light. x, z: the
// camera in the coordinates of the drawing, whose origin lies at ox, oz.
void refreshSunMap(const float* sun,float x,float y,float z,float yaw,double ox,double oz,bool wanted,uint32_t firstMoving,uint32_t moving){
 auto& m=sunMap;const int64_t rx=sim.regionX,rz=sim.regionZ;const bool use=m.ready&&wanted;
 if(!m.filled){
  m.filled=true;VkClearValue clear{};clear.depthStencil={1,0};
  for(auto t:m.target){VkRenderPassBeginInfo b{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};b.renderPass=m.pass;b.framebuffer=t;b.renderArea.extent={m.extent,m.extent};b.clearValueCount=1;b.pClearValues=&clear;vkCmdBeginRenderPass(cb,&b,VK_SUBPASS_CONTENTS_INLINE);vkCmdEndRenderPass(cb);}
 }
 if(!use)m.building=-1;
 for(uint32_t i=0;use&&i<SunMap::layers;i++){
  auto& s=m.shot[i];const auto& r=SunMap::reach[i];if(m.rest[i]>0)m.rest[i]--;
  const double wx=ox+x+std::sin(yaw)*r.ahead,wz=oz+z+std::cos(yaw)*r.ahead;
  const float level=sun[0]*s.sun[0]+sun[1]*s.sun[1]+sun[2]*s.sun[2];const double gone=std::hypot(wx-s.x,wz-s.z);
  const bool lost=!s.valid||s.rx!=rx||s.rz!=rz||level<.9995f||(i&&gone>r.half);
  if(m.building==int(i)&&!lost){
   if(growSunMap(i,ox,oz,SunMap::budget,false)){s=m.next;m.building=-1;m.rest[i]=i?45:15;}
   continue;
  }
  const bool moved=gone>r.drift||std::abs(y-s.y)>r.drift,old=(s.revision!=m.revision||level<(i?.999994f:.999997f))&&!m.rest[i];
  if(!lost&&(m.building>=0||!(moved||old)))continue;
  auto& t=m.next;const uint32_t at=s.valid?(s.at+SunMap::layers)%(SunMap::layers*2):i;
  t={};t.valid=true;t.at=at;t.revision=m.revision;t.rx=rx;t.rz=rz;
  float* e=t.right;float* f=t.up;const float flat=std::max(1e-3f,std::hypot(sun[0],sun[2]));
  e[0]=sun[2]/flat;e[1]=0;e[2]=-sun[0]/flat;
  f[0]=sun[1]*e[2]-sun[2]*e[1];f[1]=sun[2]*e[0]-sun[0]*e[2];f[2]=sun[0]*e[1]-sun[1]*e[0];
  for(int k=0;k<3;k++)t.sun[k]=sun[k];
  // Whole texels only, so that edges stand still from one picture to the next.
  const double texel=2.*r.half/m.extent,u=wx*e[0]+wz*e[2],v=wx*f[0]+y*f[1]+wz*f[2];
  const double du=std::round(u/texel)*texel-u,dv=std::round(v/texel)*texel-v;
  t.x=wx+du*e[0]+dv*f[0];t.y=float(y+dv*f[1]);t.z=wz+du*e[2]+dv*f[2];
  m.drawn.clear();
  // Nothing usable there: all of it at once. Otherwise in portions.
  if(lost)m.building=-1;
  if(growSunMap(i,ox,oz,lost?~0u>>1:SunMap::budget,true)){s=t;m.rest[i]=i?45:15;}else m.building=int(i);
 }
 for(uint32_t i=0;i<SunMap::layers;i++){
  const auto& s=m.shot[i];const auto& r=SunMap::reach[i];
  for(int k=0;k<3;k++){m.block.right[i][k]=s.right[k]/r.half;m.block.up[i][k]=s.up[k]/r.half;m.block.dir[i][k]=-s.sun[k]/(2.f*r.depth);}
  m.block.right[i][3]=2.f*r.half/float(m.extent);m.block.up[i][3]=float(s.at);
  m.block.centre[i][0]=float(s.x-ox);m.block.centre[i][1]=s.y;m.block.centre[i][2]=float(s.z-oz);m.block.centre[i][3]=use&&s.valid?1.f:0.f;
 }
 // What moves, in a quarter of the last layer.
 if(use&&moving){
  const auto& r=SunMap::moving;const float flat=std::max(1e-3f,std::hypot(sun[0],sun[2]));const float e[3]={sun[2]/flat,0,-sun[0]/flat};
  const float f[3]={sun[1]*e[2]-sun[2]*e[1],sun[2]*e[0]-sun[0]*e[2],sun[0]*e[1]-sun[1]*e[0]};SunPush p{};
  p.centre[0]=x+std::sin(yaw)*r.ahead;p.centre[1]=y;p.centre[2]=z+std::cos(yaw)*r.ahead;
  for(int k=0;k<3;k++){p.right[k]=e[k]/r.half;p.up[k]=f[k]/r.half;p.dir[k]=-sun[k]/(2.f*r.depth);}
  VkClearValue clear{};clear.depthStencil={1,0};VkRenderPassBeginInfo b{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};b.renderPass=m.pass;b.framebuffer=m.target[SunMap::movers];b.renderArea.extent={SunMap::small,SunMap::small};b.clearValueCount=1;b.pClearValues=&clear;
  vkCmdBeginRenderPass(cb,&b,VK_SUBPASS_CONTENTS_INLINE);
  VkViewport port{0,0,float(SunMap::small),float(SunMap::small),0,1};vkCmdSetViewport(cb,0,1,&port);vkCmdSetScissor(cb,0,1,&b.renderArea);
  vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,m.pipeline);vkCmdPushConstants(cb,m.layout,VK_SHADER_STAGE_VERTEX_BIT,0,sizeof(p),&p);
  VkDeviceSize off=0;vkCmdBindVertexBuffers(cb,0,1,&town.b,&off);vkCmdDraw(cb,moving,1,firstMoving,0);
  vkCmdEndRenderPass(cb);
  const uint32_t i=SunMap::layers;std::copy_n(p.right,3,m.block.right[i]);std::copy_n(p.up,3,m.block.up[i]);std::copy_n(p.dir,3,m.block.dir[i]);std::copy_n(p.centre,3,m.block.centre[i]);
  m.block.right[i][3]=2.f*r.half/float(SunMap::small);m.block.up[i][3]=float(SunMap::movers);
 }
 m.block.centre[SunMap::layers][3]=use&&moving?1.f:0.f;
 VkMemoryBarrier w{VK_STRUCTURE_TYPE_MEMORY_BARRIER};w.srcAccessMask=VK_ACCESS_UNIFORM_READ_BIT;w.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,1,&w,0,nullptr,0,nullptr);
 vkCmdUpdateBuffer(cb,m.data.b,0,sizeof(m.block),&m.block);
 w.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;w.dstAccessMask=VK_ACCESS_UNIFORM_READ_BIT;
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&w,0,nullptr,0,nullptr);
}
