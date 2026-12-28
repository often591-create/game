package tw.neondrive;
import java.util.ArrayList;
import java.util.Locale;

// One drive for the diary: the way it went and what happened on it.
final class Trip {
 static final int POINTS=220;
 long began,rx,rz;                     // clock time, region of the first point
 float metres,seconds,top,angle,slide;
 int faults,struck,splashes,passes,slides;
 float hour,lastHour;boolean rained,night,day;
 String zone="",lastZone="";
 // x, z, km/h, and what happened there: 0 nothing, 1 slide, 2 crash.
 final ArrayList<float[]> way=new ArrayList<>();
 private float step=22,sx,sz;private boolean started;private int mark;
 private int faults0,struck0,passes0;private float metres0;
 private boolean splashing;

 void sample(CoDriver.Sight v,long clock,float dt,String where){
  if(!started){
   started=true;began=clock;rx=v.rx;rz=v.rz;hour=v.hour;zone=where;metres0=v.metres;
   faults0=v.impacts;struck0=v.struck;passes0=v.passes;sx=v.x;sz=v.z;way.add(new float[]{v.x,v.z,v.kmh,0});
  }
  // The counters start again after a jump to another place.
  if(v.metres<metres0+metres-1){metres0=v.metres-metres;}
  if(v.impacts<faults0+faults)faults0=v.impacts-faults;
  if(v.struck<struck0+struck)struck0=v.struck-struck;
  if(v.passes<passes0+passes)passes0=v.passes-passes;
  if(v.impacts-faults0>faults)mark=2;
  metres=v.metres-metres0;faults=v.impacts-faults0;struck=v.struck-struck0;passes=v.passes-passes0;
  seconds+=dt;top=Math.max(top,v.kmh);lastHour=v.hour;lastZone=where;
  rained|=v.rain>.3f;if(v.light<.25f)night=true;if(v.light>.6f)day=true;
  if(v.splash>.4f&&!splashing){splashes++;splashing=true;}else if(v.splash<.15f)splashing=false;
  float a=Math.abs(v.angle);if(v.loose&&a>16&&v.kmh>30){slide=Math.max(slide,a);if(mark==0)mark=1;}
  if(v.rx!=rx||v.rz!=rz)return;       // The drawing stays with its first region.
  double gone=Math.hypot(v.x-sx,v.z-sz);
  if(gone>=step){
   if(gone>step+160)mark=4;                // Carried there, not driven.
   way.add(new float[]{v.x,v.z,v.kmh,mark});mark=0;sx=v.x;sz=v.z;
   if(way.size()>POINTS)thin();
  }
 }
 // Twice as far apart, but nothing that happened is dropped.
 private void thin(){
  for(int i=way.size()-2;i>0;i-=2){
   float[] gone=way.remove(i),next=way.get(i);
   if(gone[3]>next[3])next[3]=gone[3];
  }
  step*=2;
 }
 void slid(float best){slides++;angle=Math.max(angle,best);}
 boolean worth(){return metres>=600&&way.size()>5;}
 // The last line of the page. True, short, and about this drive only.
 String line(){
  String when=night&&day?(rained?"開過白天黑夜，中間還下了雨。":"從白天開到黑夜，都在路上。"):night?(rained?"雨夜。":"夜裡。"):rained?"遇上一場雨。":"天氣很好。";
  if(angle>=35)return when+"最漂亮的一次甩了 "+Math.round(angle)+"°。";
  if(faults==0&&metres>4000)return when+"整趟沒撞到任何東西。";
  if(faults>=6)return when+"撞了 "+faults+" 次，但還是開到了最後。";
  if(top>=250)return when+"最快的時候，一秒 "+Math.round(top/3.6f)+" 公尺。";
  if(splashes>=12)return when+"壓過 "+splashes+" 個水坑，大概都是故意的。";
  if(slides>0)return when+"甩了 "+slides+" 次，最大 "+Math.round(angle)+"°。";
  if(passes>=15)return when+"超過 "+passes+" 台車。";
  if(top<90)return when+"開得很慢，像在散步。";
  return when+"就是一段好好的路。";
 }
 String save(){
  StringBuilder b=new StringBuilder(String.format(Locale.US,"%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%.2f|%.2f|%d|%s|%s|",
   began,rx,rz,metres,seconds,top,angle,slide,faults,struck,splashes,passes,slides,hour,lastHour,(rained?1:0)|(night?2:0)|(day?4:0),zone,lastZone));
  int px=0,pz=0;
  for(float[] w:way){
   int dx=Math.round(w[0]-px),dz=Math.round(w[1]-pz);px+=dx;pz+=dz;
   b.append(dx).append(',').append(dz).append(',').append(Math.round(w[2])).append(',').append((int)w[3]).append(' ');
  }
  return b.toString();
 }
 static Trip load(String s){
  try{
   String[] f=s.split("\\|",-1);Trip t=new Trip();t.started=true;
   t.began=Long.parseLong(f[0]);t.rx=Long.parseLong(f[1]);t.rz=Long.parseLong(f[2]);t.metres=Float.parseFloat(f[3]);t.seconds=Float.parseFloat(f[4]);
   t.top=Float.parseFloat(f[5]);t.angle=Float.parseFloat(f[6]);t.slide=Float.parseFloat(f[7]);t.faults=Integer.parseInt(f[8]);t.struck=Integer.parseInt(f[9]);
   t.splashes=Integer.parseInt(f[10]);t.passes=Integer.parseInt(f[11]);t.slides=Integer.parseInt(f[12]);t.hour=Float.parseFloat(f[13]);t.lastHour=Float.parseFloat(f[14]);
   int k=Integer.parseInt(f[15]);t.rained=(k&1)!=0;t.night=(k&2)!=0;t.day=(k&4)!=0;t.zone=f[16];t.lastZone=f[17];
   float px=0,pz=0;
   for(String q:f[18].trim().split(" ")){
    String[] w=q.split(",");px+=Float.parseFloat(w[0]);pz+=Float.parseFloat(w[1]);
    t.way.add(new float[]{px,pz,Float.parseFloat(w[2]),Float.parseFloat(w[3])});
   }
   return t.way.size()>1?t:null;
  }catch(RuntimeException damaged){return null;}
 }
}
