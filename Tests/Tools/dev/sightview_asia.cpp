// Draws landmarks side by side without Vulkan, as sightview_asia.sh asks: a row a landmark from standard input,
// "kind halfW halfD height", true metres. sightview_asia out.ppm columns cell [lod] [azimuth] [elevation]
#include "RoadSim.h"
#include "Mesh.h"
#include "RealMesh.h"
#include <cstdio>
#include <cstdlib>
int main(int n,char** v){
 const int cols=atoi(v[2]),C=atoi(v[3]),lod=n>4?atoi(v[4]):0;const float a=n>5?atof(v[5]):.55f,e=n>6?atof(v[6]):.28f;
 std::vector<std::array<float,4>> rows;for(std::array<float,4> r;scanf("%f %f %f %f",&r[0],&r[1],&r[2],&r[3])==4;)rows.push_back(r);
 const int lines=int(rows.size()+cols-1)/cols,W=cols*C,H=lines*C;std::vector<uint8_t> img(W*H*3,0);std::vector<float> z(W*H,1e9f);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){auto*o=&img[(y*W+x)*3];const int k=y%C;o[0]=uint8_t(176-k*40/C);o[1]=uint8_t(200-k*40/C);o[2]=uint8_t(220-k*50/C);if(x%C==0||y%C==0)o[0]=o[1]=o[2]=90;}
 // A view from far off: nearly without perspective, so that proportions can be judged.
 const float fx=-std::sin(a)*std::cos(e),fy=-std::sin(e),fz=-std::cos(a)*std::cos(e),rx=-std::cos(a),rz=std::sin(a),ux=-std::sin(a)*std::sin(e),uy=std::cos(e),uz=-std::cos(a)*std::sin(e);
 for(size_t q=0;q<rows.size();q++){
  const auto& r=rows[q];std::vector<ND::V> m;ND::Real::Painter p{m,0,0};const float w=r[1]*2,d=r[2]*2,h=r[3]*1.3f;ND::Real::monument(p,int(r[0]),0,0,0,w,0,h,lod,d);
  float X0=1e9f,X1=-1e9f,Y0=1e9f,Y1=-1e9f;auto sx=[&](const ND::V& k){return -(k.x*rx+k.z*rz);};auto sy=[&](const ND::V& k){return k.x*ux+k.y*uy+k.z*uz;};
  for(auto k:m){k.y=std::max(0.f,k.y);X0=std::min(X0,sx(k));X1=std::max(X1,sx(k));Y0=std::min(Y0,sy(k));Y1=std::max(Y1,sy(k));}
  const float S=C*.90f/std::max(X1-X0,Y1-Y0),cx=(q%cols+.5f)*C,cy=(q/cols+.5f)*C;const int ax=int(q%cols)*C+1,ay=int(q/cols)*C+1;
  printf("%zu: kind %d, %zu vertices\n",q,int(r[0]),m.size());
  for(size_t i=0;i+2<m.size();i+=3){
   float X[3],Y[3],Z[3];for(int k=0;k<3;k++){const auto&c=m[i+k];X[k]=cx+(sx(c)-.5f*(X0+X1))*S;Y[k]=cy-(sy(c)-.5f*(Y0+Y1))*S;Z[k]=c.x*fx+c.y*fy+c.z*fz;}
   const float A=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(std::abs(A)<1e-6f)continue;
   for(int y=std::max(ay,int(std::min({Y[0],Y[1],Y[2]})));y<=std::min(ay+C-2,int(std::max({Y[0],Y[1],Y[2]})));y++)for(int x=std::max(ax,int(std::min({X[0],X[1],X[2]})));x<=std::min(ax+C-2,int(std::max({X[0],X[1],X[2]})));x++){
    const float px=x+.5f,py=y+.5f,b=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))/A,c=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))/A,a_=1-b-c;if(a_<0||b<0||c<0)continue;
    const float t=a_*Z[0]+b*Z[1]+c*Z[2];if(t>=z[y*W+x]||a_*m[i].y+b*m[i+1].y+c*m[i+2].y<-.3f)continue;const auto& V=m[i];
    float nx=V.nx,ny=V.kind==35?0:V.ny,nz=V.nz;const float away=nx*fx+ny*fy+nz*fz;z[y*W+x]=t;const float lit=.42f+.18f*ny+.62f*std::max(0.f,-nx*.45f+ny*.60f+nz*.62f);
    for(int k=0;k<3;k++){float K=float(V.rgb>>(16-8*k)&255)/255;if(V.kind==35){const float hy=a_*m[i].y+b*m[i+1].y+c*m[i+2].y;if(std::fmod(hy+900,4.f)<1.6f)K*=.55f;}else if(V.kind!=3)K=std::min(1.f,K*1.55f);
     if(V.kind!=3)K*=lit;if(getenv("BACK")&&away>.12f)K=k==1?1.f:0.f;img[(y*W+x)*3+k]=uint8_t(255*std::min(1.f,K));}
   }
  }
 }
 FILE* f=fopen(v[1],"wb");fprintf(f,"P6\n%d %d\n255\n",W,H);fwrite(img.data(),1,img.size(),f);fclose(f);
}
