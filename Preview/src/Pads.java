package tw.neondrive;
import java.util.Locale;

// Where the driving buttons are and how large. The player can move every one of
// them. Kept as a shift from the usual place, so it fits any screen shape.
final class Pads {
 static final int GAS=0,BRAKE=1,HAND=2,GUN=3,ROCKET=4,UP=5,DOWN=6,WHEEL=7,RISE=8,SINK=9,COUNT=10;
 static final String[] NAME={"加速","煞車","手煞","機槍","火箭","升檔","降檔","方向","上升","下降"};
 private static final float[] RIGHT={69,141,212,164,226,44,104,0,214,214},LOW={66,57,52,126,112,158,158,60,122,54},R={38,32,27,28,25,24,24,36,31,31};
 static final float LEAST=.7f,MOST=1.6f;
 final float[] dx=new float[COUNT],dy=new float[COUNT],size=new float[COUNT];
 int chosen=-1;float aside; // Room for the weapons: how far up and down move over.
 private float grabX,grabY;
 Pads(){reset();}
 void reset(){for(int i=0;i<COUNT;i++){dx[i]=dy[i]=0;size[i]=1;}chosen=-1;}
 boolean moved(){for(int i=0;i<COUNT;i++)if(dx[i]!=0||dy[i]!=0||size[i]!=1)return true;return false;}
 // The wheel is a pair of arrows, so it is twice as wide as it is high.
 private float half(int i){return (i==WHEEL?78:R[i])*size[i];}
 float r(int i){return R[i]*size[i];}
 float x(int i,float w){float h=half(i);return Math.max(h+4,Math.min(w-h-4,(i==WHEEL?106:w-RIGHT[i]-(i>=RISE&&dx[i]==0&&dy[i]==0?aside:0))+dx[i]));}
 float y(int i,float h){return Math.max(r(i)+4,Math.min(h-r(i)-4,h-LOW[i]+dy[i]));}
 // The pad under a finger. A miss by a little still counts for the nearest one.
 int at(float px,float py,float w,float h,int shown,float slack){
  int best=-1;float near=slack;
  for(int i=0;i<COUNT;i++)if(i!=WHEEL&&(shown>>i&1)!=0){
   float d=(float)Math.hypot(px-x(i,w),py-y(i,h))-r(i);
   if(d<near){near=d;best=i;}
  }
  return best;
 }
 // --- arranging them
 void grab(float px,float py,float w,float h){
  float near=14;chosen=-1;
  for(int i=0;i<COUNT;i++){
   float ax=Math.abs(px-x(i,w)),ay=Math.abs(py-y(i,h));
   float d=i==WHEEL?Math.max(ax-half(i),ay-r(i)):(float)Math.hypot(ax,ay)-r(i);
   if(d<near){near=d;chosen=i;}
  }
  if(chosen>=0){grabX=px-x(chosen,w);grabY=py-y(chosen,h);}
 }
 void drag(float px,float py,float w,float h){
  if(chosen<0)return;int i=chosen;
  // Never under the row of buttons at the top of this screen.
  float X=px-grabX,Y=Math.max(66+r(i),py-grabY);
  dx[i]=X-(i==WHEEL?106:w-RIGHT[i]);dy[i]=Y-(h-LOW[i]);
  dx[i]+=x(i,w)-((i==WHEEL?106:w-RIGHT[i])+dx[i]);dy[i]+=y(i,h)-(h-LOW[i]+dy[i]);
 }
 void grow(float by){if(chosen>=0)size[chosen]=Math.max(LEAST,Math.min(MOST,size[chosen]+by));}
 // Two pads on top of each other: said while arranging, never forbidden.
 boolean crowded(float w,float h){
  for(int i=0;i<COUNT;i++)for(int j=i+1;j<COUNT;j++)if(i!=WHEEL&&j!=WHEEL&&Math.hypot(x(i,w)-x(j,w),y(i,h)-y(j,h))<(r(i)+r(j))*.82f)return true;
  return false;
 }
 String save(){
  StringBuilder b=new StringBuilder();
  for(int i=0;i<COUNT;i++)b.append(String.format(Locale.ROOT,"%.1f,%.1f,%.2f;",dx[i],dy[i],size[i]));
  return b.toString();
 }
 void load(String s){
  reset();if(s==null)return;
  try{
   String[] all=s.split(";");if(all.length<=WHEEL)return;
   for(int i=0;i<COUNT&&i<all.length;i++){
    String[] v=all[i].split(",");float a=Float.parseFloat(v[0]),b=Float.parseFloat(v[1]),c=Float.parseFloat(v[2]);
    if(!(Math.abs(a)<4000&&Math.abs(b)<4000&&c>=LEAST-.01f&&c<=MOST+.01f)){reset();return;}
    dx[i]=a;dy[i]=b;size[i]=c;
   }
  }catch(RuntimeException broken){reset();}
 }
}
