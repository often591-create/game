#include "pk.h"
// Puts the places of a town on the nearest street, facing about where they were meant to. Rewrites the file.
int main(int n,char**v){std::ifstream f(v[1],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});auto&c=Real::city();if(!c.load(d.data(),d.size()))return 1;
 std::ifstream t(v[2]);std::string l,out;bool head=true;while(std::getline(t,l)){std::vector<std::string> q(1);for(char k:l)if(k=='\t')q.emplace_back();else q.back()+=k;
  if(!head&&q.size()>6&&atof(q[6].c_str())<.5){float x=atof(q[2].c_str()),z=atof(q[3].c_str()),h=atof(q[4].c_str()),best=1e9;float bx=x,bz=z,bh=h;
   for(size_t i=0;i<c.edges.size();i++){auto&e=c.edges[i];if(e.link()||e.tunnel()||e.kind>4||e.count<8)continue;for(int k=3;k+3<e.count;k++){auto p=c.at(e,k);float D=std::hypot(p.x-x,p.z-z)+e.kind*25.f;if(D>900)continue;float g=c.heading(i,k),a=std::abs(ND::rad(g-h)),b=std::abs(ND::rad(g+3.14159f-h));bool back=b<a&&!e.oneway();float turn=back?b:a;D+=turn*160;if(D<best){best=D;bx=p.x;bz=p.z;bh=ND::rad(back?g+3.14159f:g);}}}
   char b[80];snprintf(b,80,"%.0f",bx);q[2]=b;snprintf(b,80,"%.0f",bz);q[3]=b;snprintf(b,80,"%.2f",bh);q[4]=b;if(best>=1e9)printf("NO ROAD %s\n",q[0].c_str());}
  head=false;for(size_t i=0;i<q.size();i++)out+=(i?"\t":"")+q[i];out+="\n";}
 std::ofstream(v[2],std::ios::binary)<<out;}
