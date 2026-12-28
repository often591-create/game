package tw.neondrive;
import java.util.ArrayList;
import java.util.Locale;

// What happened where. Only things the player really did are kept: a crash of
// their own, a clean slide, and later a clean pass through the same place.
// Plain Java, stored as one string, so it can be tested on a computer.
final class CityMemory {
 static final int MOST=240;
 static final float SAME=45,NEAR=58,LEFT=85;
 static final class Place {
  long rx,rz,last;float x,z,angle;int crashes,cleans;
 }
 final ArrayList<Place> places=new ArrayList<>();
 boolean dirty;
 private Place here;private boolean hurt,announced;
 private int faults=-1;

 private static float away(Place p,long rx,long rz,float x,float z){
  return p.rx!=rx||p.rz!=rz?Float.MAX_VALUE:(float)Math.hypot(p.x-x,p.z-z);
 }
 private Place at(long rx,long rz,float x,float z,float reach){
  Place best=null;float d=reach;
  for(Place p:places){float a=away(p,rx,rz,x,z);if(a<d){d=a;best=p;}}
  return best;
 }
 private Place make(long rx,long rz,float x,float z){
  Place p=at(rx,rz,x,z,SAME);
  if(p!=null)return p;
  if(places.size()>=MOST){
   // The place seen longest ago is forgotten first.
   Place old=places.get(0);for(Place q:places)if(q.last<old.last)old=q;
   places.remove(old);
  }
  p=new Place();p.rx=rx;p.rz=rz;p.x=x;p.z=z;places.add(p);return p;
 }
 void crashed(long rx,long rz,float x,float z,long clock){
  Place p=make(rx,rz,x,z);p.crashes++;p.cleans=0;p.last=clock;dirty=true;
  if(p==here)hurt=true;
 }
 void slid(long rx,long rz,float x,float z,float angle,long clock){
  Place p=make(rx,rz,x,z);if(angle>p.angle)p.angle=angle;p.last=clock;dirty=true;
 }
 // Remarks for the passenger. Nothing about a place left minutes ago.
 String pass(long rx,long rz,float x,float z,float kmh,long clock,boolean mayTalk){
  if(here!=null&&away(here,rx,rz,x,z)>LEFT){
   Place p=here;here=null;
   if(!hurt&&p.crashes>0&&announced&&kmh>25){
    p.cleans++;p.last=clock;dirty=true;
    if(mayTalk)return p.cleans==1?"剛剛那裡你撞過，這次過得很漂亮。":"又一次乾淨地過了那裡。這個點算你的了。";
   }
   p.last=Math.max(p.last,clock);return null;
  }
  if(here!=null)return null;
  Place p=at(rx,rz,x,z,NEAR);
  if(p==null)return null;
  boolean old=clock-p.last>4*60000L;
  here=p;hurt=false;announced=old;
  if(!old||!mayTalk||kmh<20)return null;
  if(p.crashes>0&&p.cleans<2)return p.crashes==1?"前面這裡，你撞過一次。":"前面這裡，你撞過 "+p.crashes+" 次。慢一點看看。";
  if(p.angle>=24)return "你在這裡甩過 "+Math.round(p.angle)+"°。地上那幾道還是你的。";
  return null;
 }
 String save(){
  StringBuilder b=new StringBuilder("1");
  for(Place p:places)b.append(';').append(p.rx).append(',').append(p.rz).append(',')
   .append(String.format(Locale.US,"%.0f,%.0f,%.0f",p.x,p.z,p.angle)).append(',').append(p.crashes).append(',').append(p.cleans).append(',').append(p.last);
  dirty=false;return b.toString();
 }
 void load(String s){
  places.clear();here=null;
  if(s==null||!s.startsWith("1"))return;
  String[] rows=s.split(";");
  for(int i=1;i<rows.length&&places.size()<MOST;i++)try{
   String[] f=rows[i].split(",");Place p=new Place();
   p.rx=Long.parseLong(f[0]);p.rz=Long.parseLong(f[1]);p.x=Float.parseFloat(f[2]);p.z=Float.parseFloat(f[3]);p.angle=Float.parseFloat(f[4]);
   p.crashes=Integer.parseInt(f[5]);p.cleans=Integer.parseInt(f[6]);p.last=Long.parseLong(f[7]);places.add(p);
  }catch(RuntimeException damaged){/* One bad row loses one place. */}
 }
}
