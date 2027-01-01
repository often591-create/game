#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace ND {
// Driver pipeline data kept in the app's private cache directory. Never pass a
// damaged or foreign file to the driver. Any mismatch is an ordinary cold start.
struct PipelineStore {
 static constexpr size_t limit=64u<<20;
 struct Head {uint32_t magic,build;uint64_t bytes,sum;};
 // Fixed layout of VkPipelineCacheHeaderVersionOne.
 struct Device {uint32_t vendor,model;const uint8_t* uuid;};
 static constexpr size_t uuidBytes=16;
 static constexpr uint32_t magic=0x4e445043,build=151;
 static uint64_t digest(const uint8_t* p,size_t n){
  uint64_t h=1469598103934665603ull;
  for(size_t i=0;i<n;i++)h=(h^p[i])*1099511628211ull;
  return h;
 }
 static bool matches(const std::vector<uint8_t>& data,const Device& p){
  uint32_t head[4];
  if(data.size()<sizeof(head)+uuidBytes)return false;
  memcpy(head,data.data(),sizeof(head));
  return head[0]>=sizeof(head)+uuidBytes&&head[0]<=data.size()&&head[1]==1&&
         head[2]==p.vendor&&head[3]==p.model&&!memcmp(data.data()+sizeof(head),p.uuid,uuidBytes);
 }
 static std::vector<uint8_t> load(const std::string& path,const Device& p){
  std::vector<uint8_t> data;
  FILE* f=path.empty()?nullptr:fopen(path.c_str(),"rb");
  if(!f)return data;
  Head h{};
  bool ok=fread(&h,sizeof(h),1,f)==1&&h.magic==magic&&h.build==build&&h.bytes&&h.bytes<=limit;
  if(ok){data.resize(size_t(h.bytes));ok=fread(data.data(),1,data.size(),f)==data.size()&&fgetc(f)==EOF;}
  fclose(f);
  if(!ok||digest(data.data(),data.size())!=h.sum||!matches(data,p))data.clear();
  return data;
 }
 // Rename a complete file into place. A killed process leaves the old one.
 static bool save(const std::string& path,const std::vector<uint8_t>& data){
  if(path.empty()||data.empty()||data.size()>limit)return false;
  const std::string part=path+".part";
  FILE* f=fopen(part.c_str(),"wb");
  if(!f)return false;
  Head h{magic,build,data.size(),digest(data.data(),data.size())};
  bool ok=fwrite(&h,sizeof(h),1,f)==1&&fwrite(data.data(),1,data.size(),f)==data.size();
  ok=!fclose(f)&&ok;
#ifdef _WIN32
  if(ok)remove(path.c_str()); // Host tests only. POSIX rename replaces the file.
#endif
  ok=ok&&!rename(part.c_str(),path.c_str());
  if(!ok)remove(part.c_str());
  return ok;
 }
};
}
