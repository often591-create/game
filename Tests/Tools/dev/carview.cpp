// Draws the player's car from several sides without Vulkan: for shaping a model.
// carview out.ppm wing sweep hull bubble [speed]. See carview.sh.
#include "RoadSim.h"
#include "Mesh.h"
#include "Kunpeng.h"
#include <cstdio>
int main(int n,char** v){
 ND::Game g;g.model=0;g.x=g.z=g.angle=0;g.wing=atof(v[2]);g.sweep=atof(v[3]);g.hull=atof(v[4]);g.bubble=atof(v[5]);g.speed=n>6?atof(v[6]):0;g.clock=.3f;
 std::vector<ND::V> m;Kunpeng::car(g,m);printf("%zu vertices\n",m.size());
 constexpr int W=640,H=420;std::vector<uint8_t> img(W*2*H*3*3,0);
 const float views[6][3]={{.65f,.22f,1},{2.55f,.30f,1},{1.5708f,.04f,1},{0,.05f,1},{3.1416f,.10f,1},{0.f,1.45f,1}};
 for(int q=0;q<6;q++){
  std::vector<float> z(W*H,1e9f);const float a=views[q][0],e=views[q][1],D=q<2?6.6f:9.f,F=q<2?620:n>7?atof(v[7]):900;
  const float fx=-std::sin(a)*std::cos(e),fy=-std::sin(e),fz=-std::cos(a)*std::cos(e),rx=-std::cos(a),rz=std::sin(a),ux=fy*rz,uy=fz*rx-fx*rz,uz=-fy*rx;
  auto* o=&img[(q%2*W+(q/2)*H*W*2)*3];for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int c=0;c<3;c++)o[(y*W*2+x)*3+c]=uint8_t(150-y*60/H);
  for(size_t i=0;i+2<m.size();i+=3){
   float X[3],Y[3],Z[3];bool ok=true;for(int k=0;k<3;k++){const auto&p=m[i+k];const float dx=p.x+fx*D,dy=p.y-.5f+fy*D,dz=p.z+fz*D;Z[k]=dx*fx+dy*fy+dz*fz;if(Z[k]<.1f)ok=false;const float s=F/Z[k];X[k]=W/2-(dx*rx+dz*rz)*-s;Y[k]=H/2+(dx*ux+dy*uy+dz*uz)*(uy>0?-s:s);}
   if(!ok)continue;const float A=(X[1]-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(Y[1]-Y[0]);if(std::abs(A)<1e-6f)continue;
   for(int y=std::max(0,int(std::min({Y[0],Y[1],Y[2]})));y<=std::min(H-1,int(std::max({Y[0],Y[1],Y[2]})));y++)for(int x=std::max(0,int(std::min({X[0],X[1],X[2]})));x<=std::min(W-1,int(std::max({X[0],X[1],X[2]})));x++){
    const float px=x+.5f,py=y+.5f,b=((px-X[0])*(Y[2]-Y[0])-(X[2]-X[0])*(py-Y[0]))/A,c=((X[1]-X[0])*(py-Y[0])-(px-X[0])*(Y[1]-Y[0]))/A,a_=1-b-c;if(a_<0||b<0||c<0)continue;
    const float d=a_*Z[0]+b*Z[1]+c*Z[2];if(d>=z[y*W+x])continue;z[y*W+x]=d;
    float nx=a_*m[i].nx+b*m[i+1].nx+c*m[i+2].nx,ny=a_*m[i].ny+b*m[i+1].ny+c*m[i+2].ny,nz=a_*m[i].nz+b*m[i+1].nz+c*m[i+2].nz;const float l=1/std::max(1e-4f,std::sqrt(nx*nx+ny*ny+nz*nz));nx*=l;ny*=l;nz*=l;
    const float away=nx*fx+ny*fy+nz*fz;const float lit=.25f+.25f*(ny*.5f+.5f)+.6f*std::max(0.f,nx*.45f+ny*.75f+nz*.48f);
    const float hx=.45f-fx,hy=.75f-fy,hz=.48f-fz,hl=1/std::sqrt(hx*hx+hy*hy+hz*hz),sp=std::pow(std::max(0.f,(nx*hx+ny*hy+nz*hz)*hl),60.f)*(m[i].kind==5||m[i].kind==7?.7f:.15f);
    for(int k=0;k<3;k++){float C=float(m[i].rgb>>(16-8*k)&255)/255;C=m[i].kind==3?C:C*lit+sp;if(getenv("BACK")&&away>.25f)C=k==1?1:0;o[(y*W*2+x)*3+k]=uint8_t(255*std::min(1.f,C));}
   }
  }
 }
 FILE* f=fopen(v[1],"wb");fprintf(f,"P6\n%d %d\n255\n",W*2,H*3);fwrite(img.data(),1,img.size(),f);fclose(f);
}
