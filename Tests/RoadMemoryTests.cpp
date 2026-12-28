// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/RoadMemoryTests.cpp -o roadmemory
// Rubber that stays: kept across a save, bounded, worn by rain, never damaged.
#include "../Preview/RoadMemory.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 const std::string path="road-memory-test.bin";remove(path.c_str());
 auto g=std::make_unique<Game>();auto t=std::make_unique<TyreTrails>();RoadMemory m;CHECK(!m.load(path));
 g->reset();g->cruise=true;g->trafficLevel=0;g->teleport(2,-1280,0);g->model=12;g->loose=true;
 for(int i=0;i<60*60;i++){
  g->loose=true;g->step(1/60.f,i%240<50?1.f:i%240<100?-.5f:0,true,false,i%240<40);
  t->tick(*g,*g,1/60.f);for(int k=0;k<2;k++)if(t->laid[k])m.add(t->fresh[k],k,g->regionX,g->regionZ);
  m.tick(1/60.f,0);
 }
 std::printf("%zu pieces from a minute of sliding\n",m.marks.size());
 CHECK(m.marks.size()>40&&m.marks.size()<3000);
 CHECK(m.save(path)&&!m.save(path));RoadMemory n;CHECK(n.load(path)&&n.marks.size()==m.marks.size());
 for(size_t i=0;i<m.marks.size();i++)CHECK(n.marks[i].x1==m.marks[i].x1&&n.marks[i].a1==m.marks[i].a1);
 std::vector<V> out;const auto& q=n.marks[n.marks.size()/2];
 n.draw(out,q.rx,q.rz,q.x0,q.z0);CHECK(!out.empty()&&out.size()%6==0&&out.size()<=size_t(RoadMemory::visible)*6);
 for(const auto& v:out)CHECK(std::isfinite(v.x)&&v.nz>=0&&v.nz<=1);
 out.clear();n.draw(out,q.rx+1,q.rz,q.x0,q.z0);CHECK(out.empty());
 const float before=n.marks[0].a0;for(int i=0;i<5400;i++)n.tick(1,1);CHECK(n.marks[0].a0<before*.6f&&n.marks[0].a0>before*.4f);
 for(int i=0;i<30000;i++)n.put({float(i),0,float(i)+1,0,0,1,1,1,0},0,0);
 CHECK(n.marks.size()==RoadMemory::most);n.dirty=true;CHECK(n.save(path));RoadMemory o;CHECK(o.load(path)&&o.next==n.next);
 FILE* f=fopen(path.c_str(),"r+b");fseek(f,500,SEEK_SET);fputc(77,f);fclose(f);RoadMemory bad;CHECK(!bad.load(path)&&bad.marks.empty());
 remove(path.c_str());std::printf("Road memory checks passed.\n");
}
