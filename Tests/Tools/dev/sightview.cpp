// Draws landmarks without Vulkan, for shaping them: one sheet, each from the front at an angle, below it the
// far version small. sightview out.ppm columns kind,halfW,halfD,height ... (true metres). See sightview.sh.
#include "RoadSim.h"
#include "Mesh.h"
#include "RealMesh.h"
#include <cstdio>
#include <cstdlib>
using namespace ND;
static constexpr int W=300,H=300,Small=75;
static void draw(std::vector<uint8_t>& img,int SW,int ox,int oy,int w,int h,const std::vector<V>& m,float R,float tall,float a,float e){
 std::vector<float> depth(size_t(w)*h,1e9f);const float fx=-std::sin(a)*std::cos(e),fy=-std::sin(e),fz=-std::cos(a)*std::cos(e),rx=-std::cos(a),rz=std::sin(a),ux=-std::sin(a)*std::sin(e),uy=std::cos(e),uz=-std::cos(a)*std::sin(e);
 const float sc=std::min(w*.46f/R,h*.92f/(tall*std::cos(e)+2*R*std::sin(e)*.9f));
 for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int k=0;k<3;k++)img[(size_t(oy+y)*SW+ox+x)*3+k]=uint8_t((k==2?215:k?190:160)-y*50/h);
 for(size_t i=0;i+2<m.size();i+=3){float X[3],Y[3],Z[3];for(int k=0;k<3;k++){const auto& p=m[i+k];const float y=p.y-tall*.5f;X[k]=w*.5f-(p.x*rx+p.z*rz)*sc*-1;Y[k]=h*.5f-(p.x*ux+y*uy+p.z*uz)*sc;Z[k]=p.x*fx+y*fy+p.z*fz;}
  const float A=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(std::abs(A)<1e-6f)continue;
  for(int y=std::max(0,int(std::min({Y[0],Y[1],Y[2]})));y<=std::min(h-1,int(std::max({Y[0],Y[1],Y[2]})));y++)for(int x=std::max(0,int(std::min({X[0],X[1],X[2]})));x<=std::min(w-1,int(std::max({X[0],X[1],X[2]})));x++){
   const float px=x+.5f,py=y+.5f,b=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))/A,c=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))/A,g=1-b-c;if(g<0||b<0||c<0)continue;const float d=g*Z[0]+b*Z[1]+c*Z[2];if(d>=depth[size_t(y)*w+x])continue;depth[size_t(y)*w+x]=d;
   const auto& q=m[i];const float ny=q.kind==35?0:q.ny,away=q.nx*fx+ny*fy+q.nz*fz,lit=.42f+.18f*(ny*.5f+.5f)+.75f*std::max(0.f,q.nx*.55f+ny*.62f+q.nz*.56f);
   for(int k=0;k<3;k++){float C=float(q.rgb>>(16-8*k)&255)/255;if(q.kind!=3)C*=lit;if(q.kind==39)C/=.52f*1.35f;if(q.kind==35){const float hy=g*m[i].y+b*m[i+1].y+c*m[i+2].y;if(std::fmod(hy,5.f)<1.5f)C*=.7f;}if(getenv("BACK")&&q.kind!=3&&away>.25f)C=k==1?1:0;img[(size_t(oy+y)*SW+ox+x)*3+k]=uint8_t(255*std::clamp(C,0.f,1.f));}}}
}
int main(int n,char** v){
 const int cols=atoi(v[2]),rows=(n-3+cols-1)/cols,SW=cols*W,SH=rows*H;std::vector<uint8_t> img(size_t(SW)*SH*3,0);const float turn=getenv("TURN")?atof(getenv("TURN")):.6f;
 for(int i=3;i<n;i++){int kind;float w,d,h;if(sscanf(v[i],"%d,%f,%f,%f",&kind,&w,&d,&h)!=4)return 1;w*=2;d*=2;h*=1.3f;
  for(int lod:{0,2}){std::vector<V> m;Real::Painter p{m,0,0};Real::landmark(p,kind,0,0,0,w,d,0,h,lod);const int x=(i-3)%cols*W,y=(i-3)/cols*H;const float R=std::hypot(w,d);
   if(!lod)draw(img,SW,x,y,W,H,m,R,h,turn,.28f);else draw(img,SW,x+W-Small,y,Small,Small,m,R,h,turn,.1f);
   float mw=0,md=0,mh=0;for(const auto& q:m){mw=std::max(mw,std::abs(q.x)/w);md=std::max(md,std::abs(q.z)/d);mh=std::max(mh,q.y/h);}printf("%d lod %d: %zu vertices, reaches %.2f %.2f %.2f\n",kind,lod,m.size(),mw,md,mh);}}
 FILE* f=fopen(v[1],"wb");fprintf(f,"P6\n%d %d\n255\n",SW,SH);fwrite(img.data(),1,img.size(),f);fclose(f);
}
