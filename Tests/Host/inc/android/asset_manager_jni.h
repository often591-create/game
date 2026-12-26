#pragma once
#include <cstdio>
#include <string>
#include <vector>
#include <cstring>
struct AAssetManager{std::string dir;};struct AAsset{std::vector<char> d;size_t p=0;};
enum{AASSET_MODE_BUFFER=3};
inline AAsset* AAssetManager_open(AAssetManager*m,const char*n,int){FILE*f=fopen((m->dir+"/"+n).c_str(),"rb");if(!f)return nullptr;auto*a=new AAsset;fseek(f,0,SEEK_END);a->d.resize(ftell(f));rewind(f);size_t r=fread(a->d.data(),1,a->d.size(),f);(void)r;fclose(f);return a;}
inline long AAsset_getLength(AAsset*a){return a->d.size();}
inline int AAsset_read(AAsset*a,void*b,size_t n){n=std::min(n,a->d.size()-a->p);memcpy(b,a->d.data()+a->p,n);a->p+=n;return n;}
inline void AAsset_close(AAsset*a){delete a;}
