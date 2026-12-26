#pragma once
#include <cstdio>
#include <string>
#include <type_traits>
#include "PipelineStore.h"
namespace ND {
// One plain-data record that survives the process being reclaimed. A missing,
// damaged or different-build file is an ordinary fresh start. Reading consumes
// the file, so a state that cannot be drawn is not restored again and again.
template<class T> struct SessionStore {
 static_assert(std::is_trivially_copyable<T>::value,"Session record must be plain data");
 struct Head {uint32_t magic,build;uint64_t bytes,sum;};
 static constexpr uint32_t magic=0x4e445353;
 static bool save(const std::string& path,const T& value){
  if(path.empty())return false;
  const std::string part=path+".part";
  FILE* f=fopen(part.c_str(),"wb");
  if(!f)return false;
  const auto* data=reinterpret_cast<const uint8_t*>(&value);
  Head h{magic,PipelineStore::build,sizeof(T),PipelineStore::digest(data,sizeof(T))};
  bool ok=fwrite(&h,sizeof(h),1,f)==1&&fwrite(data,1,sizeof(T),f)==sizeof(T);
  ok=!fclose(f)&&ok;
#ifdef _WIN32
  if(ok)remove(path.c_str()); // Host tests only. POSIX rename replaces the file.
#endif
  ok=ok&&!rename(part.c_str(),path.c_str());
  if(!ok)remove(part.c_str());
  return ok;
 }
 static bool take(const std::string& path,T& value){
  FILE* f=path.empty()?nullptr:fopen(path.c_str(),"rb");
  if(!f)return false;
  Head h{};std::vector<uint8_t> data(sizeof(T));
  bool ok=fread(&h,sizeof(h),1,f)==1&&h.magic==magic&&h.build==PipelineStore::build&&h.bytes==sizeof(T)&&
   fread(data.data(),1,data.size(),f)==data.size()&&fgetc(f)==EOF&&
   PipelineStore::digest(data.data(),data.size())==h.sum;
  fclose(f);remove(path.c_str());
  if(ok)memcpy(&value,data.data(),sizeof(T));
  return ok;
 }
};
}
