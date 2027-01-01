// Puts the starting places found by find_spots.py on the nearest good street, looking
// along it at what they are named after, and writes places.txt.
//   ./places city.bin spots.tsv > places.txt
#include "../../Preview/Mesh.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <iostream>
using namespace ND;
int main(int,char** v){
 auto& c=Real::city();{std::ifstream f(v[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});if(!c.load(d.data(),d.size()))return 1;}
 std::ifstream f(v[2]);std::string line;
 while(std::getline(f,line)){
  std::vector<std::string> q;std::stringstream s(line);for(std::string a;std::getline(s,a,'\t');)q.push_back(a);
  if(q[0]=="heart"){std::printf("heart\t\t0\t0\t%s\t%s\t0\n",q[1].c_str(),q[2].c_str());continue;}
  const float X=std::stof(q[2])*Real::Wide,Z=std::stof(q[3])*Real::Wide;
  // A wide street counts for more than a near one, and it should run towards the place.
  float best=1e9f,bx=0,bz=0,ba=0;std::string on;
  for(const auto& e:c.edges){if(e.tunnel()||e.link()||e.bridge()||e.kind>5)continue;
   for(int k=0;k+1<e.count;k++){const auto&a=c.at(e,k);const auto&b=c.at(e,k+1);const float x=(a.x+b.x)*.5f,z=(a.z+b.z)*.5f,d=std::hypot(x-X,z-Z);if(d>900)continue;
    if(c.overhead(x,z,(a.y+b.y)*.5f)<(a.y+b.y)*.5f+40.f||c.terrain(x,z)<.5f)continue;
    float h=std::atan2(b.x-a.x,b.z-a.z);const float to=std::atan2(X-x,Z-z);float off=std::abs(std::remainder(to-h,6.2831853f));
    if(!e.oneway()&&off>1.5708f){h=std::remainder(h+3.14159265f,6.2831853f);off=3.14159265f-off;}
    int gone=0;for(float q=40;q<=280;q+=40)gone+=c.ground(x+std::sin(h)*q,z+std::cos(h)*q,(a.y+b.y)*.5f+1.f).edge<0; // A street to drive on, not a stub.
    const float cost=std::abs(d-190.f)*.7f+off*130.f+std::max(0.f,16.f-e.width)*16.f+(d<60?60:0)+gone*45.f;
    if(cost<best){best=cost;bx=x;bz=z;ba=h;on=c.names[e.name];}}}
  if(best>8e8f){std::cerr<<"no street near "<<q[0]<<"\n";continue;}
  std::printf("%s\t%s\t%.0f\t%.0f\t%.2f\t%s\t0\n",q[0].c_str(),q[1].c_str(),bx,bz,ba,q[4].c_str());std::cerr<<q[0]<<" on "<<on<<", "<<int(std::hypot(bx-X,bz-Z)/Real::Wide)<<" m away\n";
 }
}
