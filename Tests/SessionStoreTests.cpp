#include <cassert>
#include <cstdio>
#include "../Preview/SessionStore.h"
struct State {float x=0,z=0;int weather=0;};
int main(){
 using Store=ND::SessionStore<State>;
 const std::string path="session-test.bin";
 State out;
 assert(!Store::take(path,out));
 State in;in.x=12.5f;in.z=-7.f;in.weather=2;
 assert(Store::save(path,in));
 assert(Store::take(path,out)&&out.x==in.x&&out.z==in.z&&out.weather==2);
 assert(!Store::take(path,out)); // consumed once
 assert(Store::save(path,in));
 FILE* f=fopen(path.c_str(),"r+b");assert(f);fseek(f,-1,SEEK_END);fputc(0x5a,f);fclose(f);
 out=State{};
 assert(!Store::take(path,out)&&out.x==0); // damaged file changes nothing
 puts("SessionStore tests passed");
}
