// Included inside Renderer. The glow around bright pixels and the light shafts
// across silhouettes read about sixty texels per pixel and are smooth, so they
// are computed once at half the scene size and read back with one filtered tap.
struct GlowPass {
 VkImage image{};VkDeviceMemory memory{};VkImageView view{};
 VkFramebuffer target{};VkRenderPass pass{};VkPipeline spill{},screen{};
 VkExtent2D extent{};
 bool ready=false;
} glowPass;

// The descriptors need the view, so this runs before descriptors().
void initGlowImage(){
 auto& g=glowPass;
 g.extent={std::max(1u,internal.width/2),std::max(1u,internal.height/2)};
 VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
 ci.imageType=VK_IMAGE_TYPE_2D;ci.format=VK_FORMAT_R8G8B8A8_UNORM;ci.extent={g.extent.width,g.extent.height,1};
 ci.mipLevels=ci.arrayLayers=1;ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;
 ci.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT;
 CK(vkCreateImage(dev,&ci,nullptr,&g.image));
 VkMemoryRequirements req;vkGetImageMemoryRequirements(dev,g.image,&req);
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
 ai.allocationSize=req.size;ai.memoryTypeIndex=memType(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
 CK(vkAllocateMemory(dev,&ai,nullptr,&g.memory));CK(vkBindImageMemory(dev,g.image,g.memory,0));
 g.view=view(g.image,ci.format);
}

// On failure the full resolution post pass keeps being used.
void initGlowPipelines(){
 auto& g=glowPass;
 try{
  VkAttachmentDescription at{};at.format=VK_FORMAT_R8G8B8A8_UNORM;at.samples=VK_SAMPLE_COUNT_1_BIT;
  at.loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
  at.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
  at.finalLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  VkAttachmentReference color{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&color;
  VkSubpassDependency dep[2]{};
  dep[0].srcSubpass=VK_SUBPASS_EXTERNAL;dep[0].srcStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[0].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[0].dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;dep[0].dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].dstSubpass=VK_SUBPASS_EXTERNAL;dep[1].srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[1].srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].dstStageMask=VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;dep[1].dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rp.attachmentCount=1;rp.pAttachments=&at;rp.subpassCount=1;rp.pSubpasses=&sub;rp.dependencyCount=2;rp.pDependencies=dep;
  CK(vkCreateRenderPass(dev,&rp,nullptr,&g.pass));
  g.target=framebuf(g.pass,&g.view,1,g.extent);
  g.spill=screenPipeline("post.vert.spv","post_glow.spv",screenLayout,g.pass);
  g.screen=pipeline(Pass::PostFast);
  g.ready=true;
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_WARN,"NeonDrive","Half size glow unavailable: %s",e.what());
 }
}

// Between the scene pass and the final pass.
void drawGlow(VkDescriptorSet images,const Frame& frame){
 auto& g=glowPass;
 VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};bi.renderPass=g.pass;bi.framebuffer=g.target;bi.renderArea.extent=g.extent;
 vkCmdBeginRenderPass(cb,&bi,VK_SUBPASS_CONTENTS_INLINE);
 VkViewport vp{0,0,float(g.extent.width),float(g.extent.height),0,1};vkCmdSetViewport(cb,0,1,&vp);vkCmdSetScissor(cb,0,1,&bi.renderArea);
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,g.spill);
 vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,screenLayout,0,1,&images,0,nullptr);
 vkCmdPushConstants(cb,screenLayout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame),&frame);
 vkCmdDraw(cb,3,1,0,0);
 vkCmdEndRenderPass(cb);
}

void destroyGlowPass(){
 auto& g=glowPass;
 vkDestroyPipeline(dev,g.spill,nullptr);vkDestroyPipeline(dev,g.screen,nullptr);
 vkDestroyFramebuffer(dev,g.target,nullptr);vkDestroyRenderPass(dev,g.pass,nullptr);
 vkDestroyImageView(dev,g.view,nullptr);vkDestroyImage(dev,g.image,nullptr);vkFreeMemory(dev,g.memory,nullptr);
 g={};
}
