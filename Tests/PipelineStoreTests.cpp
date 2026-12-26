#undef NDEBUG
#include "../Preview/PipelineStore.h"
#include <cassert>
using ND::PipelineStore;
static std::vector<uint8_t> read(const char* p){
 std::vector<uint8_t> d;FILE* f=fopen(p,"rb");assert(f);
 for(int c;(c=fgetc(f))!=EOF;)d.push_back(uint8_t(c));
 fclose(f);return d;
}
static void write(const char* p,const std::vector<uint8_t>& d){
 FILE* f=fopen(p,"wb");assert(f);if(!d.empty())assert(fwrite(d.data(),1,d.size(),f)==d.size());fclose(f);
}
int main(){
 const char* path="pipeline-store-test.bin";
 uint8_t uuid[16];for(int i=0;i<16;i++)uuid[i]=uint8_t(i*7+1);
 PipelineStore::Device device{0x5143,0x44050000,uuid};
 std::vector<uint8_t> blob(4096);
 uint32_t head[4]={32,1,device.vendor,device.model};
 memcpy(blob.data(),head,16);memcpy(blob.data()+16,uuid,16);
 for(size_t i=32;i<blob.size();i++)blob[i]=uint8_t(i*31>>3);
 remove(path);
 assert(PipelineStore::load(path,device).empty()&&PipelineStore::load("",device).empty());
 assert(PipelineStore::save(path,blob)&&PipelineStore::load(path,device)==blob);
 assert(PipelineStore::save(path,blob)); // Replaces an existing file.
 const auto file=read(path);
 // A changed byte, any truncation or trailing data is a cold start.
 for(size_t i=0;i<file.size();i+=17){auto bad=file;bad[i]^=0x40;write(path,bad);assert(PipelineStore::load(path,device).empty());}
 for(size_t n:{size_t(0),size_t(5),size_t(24),file.size()-1}){write(path,{file.begin(),file.begin()+n});assert(PipelineStore::load(path,device).empty());}
 {auto bad=file;bad.push_back(0);write(path,bad);assert(PipelineStore::load(path,device).empty());}
 write(path,file);assert(PipelineStore::load(path,device)==blob);
 // Another GPU or driver never receives this data.
 auto other=device;other.model++;assert(PipelineStore::load(path,other).empty());
 uint8_t updated[16];memcpy(updated,uuid,16);updated[15]^=1;other=device;other.uuid=updated;
 assert(PipelineStore::load(path,other).empty());
 assert(!PipelineStore::save("missing-directory/x.bin",blob)&&!PipelineStore::save(path,{}));
 remove(path);puts("Pipeline store validation passed.");
}
