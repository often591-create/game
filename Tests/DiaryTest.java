package tw.neondrive;
import java.util.Random;
// Trips and places: counting, thinning, saving and loading.
final class DiaryTest {
 static void check(boolean ok,String what){if(!ok)throw new AssertionError(what);}
 // A made-up drive through the grid of streets.
 static Trip drive(int seed,int seconds){
  Random r=new Random(seed);Trip t=new Trip();CoDriver.Sight v=new CoDriver.Sight();
  v.x=2;v.z=-1280;v.loose=true;v.light=seed%2==0?1:0;v.hour=8+seed*1.7f;double a=0;boolean rain=seed%3==1;
  for(int i=0;i<seconds*20;i++){
   v.kmh=(float)(70+60*Math.sin(i*.004+seed)+(seed%4==3?150:0));
   if(i%(20*14)==0&&i>0)a+=(r.nextInt(3)-1)*Math.PI/2;
   v.x+=(float)(Math.sin(a)*v.kmh/72);v.z+=(float)(Math.cos(a)*v.kmh/72);v.metres+=v.kmh/72;
   v.rain=rain&&i>400?1:0;v.hour+=.05f/150;v.angle=i%(20*28)<34&&i>99?26+seed*3:0;if(i%(20*28)==40)t.slid(26+seed*3);
   if(r.nextInt(20*60)==0)v.impacts++;if(r.nextInt(20*9)==0)v.passes++;if(r.nextInt(20*200)==0)v.struck++;v.splash=rain&&i%170<9?.8f:0;
   t.sample(v,1798000000000L-seed*7200000L,.05f,i<seconds*10?"霓虹中心":seed%2==0?"霓虹中心":"東岸碼頭");
  }
  return t;
 }
 public static void main(String[] none){
  for(int s=0;s<12;s++){
   Trip t=drive(s,60+s*180);
   check(t.way.size()<=Trip.POINTS+1,"points "+t.way.size());check(t.worth(),"worth");
   Trip u=Trip.load(t.save());check(u!=null,"loads");
   check(Math.abs(u.metres-t.metres)<1&&u.faults==t.faults&&u.passes==t.passes&&u.slides==t.slides&&u.rained==t.rained&&u.zone.equals(t.zone),"numbers");
   check(u.way.size()==t.way.size(),"way");
   for(int i=0;i<t.way.size();i++){float[] p=t.way.get(i),q=u.way.get(i);check(Math.hypot(p[0]-q[0],p[1]-q[1])<1.6,"drifted "+i);check(p[3]==q[3],"event");}
   check(t.line().length()<=32,"long line "+t.line());
  }
  check(Trip.load("nonsense")==null&&Trip.load("")==null,"damaged");
  // The counters of the game start again after a jump. Nothing goes negative.
  Trip j=new Trip();CoDriver.Sight v=new CoDriver.Sight();
  for(int k=0;k<4;k++){v.metres=0;v.impacts=k==2?1:0;for(int i=0;i<400;i++){v.metres+=2;v.x+=2;j.sample(v,1,.1f,"a");}}
  check(j.metres>3000&&j.metres<3300&&j.faults>=0&&j.faults<=2,"after jumps "+j.metres+" "+j.faults);
  CityMemory c=new CityMemory();long t=1000000;
  c.crashed(0,0,100,100,t);
  check(c.pass(0,0,110,100,60,t+5000,true)==null,"too soon");
  check(c.pass(0,0,400,100,60,t+9000,true)==null,"left");
  t+=600000;String s=c.pass(0,0,130,110,60,t,true);check(s!=null&&s.contains("一次"),"remembers "+s);
  check(c.pass(0,0,120,100,60,t+500,true)==null,"once");
  s=c.pass(0,0,260,100,60,t+3000,true);check(s!=null&&s.contains("漂亮"),"praise "+s);
  c.slid(0,0,900,900,41,t);CityMemory d=new CityMemory();d.load(c.save());
  check(d.places.size()==2,"places");t+=600000;s=d.pass(0,0,905,900,60,t,true);check(s!=null&&s.contains("41"),"slide "+s);
  check(d.pass(5,0,100,100,60,t,true)==null,"other region");
  for(int i=0;i<500;i++)c.crashed(0,0,i*100,5000,t+i);check(c.places.size()==CityMemory.MOST,"bounded");
  d.load("1;rubbish;0,0,1,2,3,4,5,6");check(d.places.size()==1,"one bad row");
  System.out.println("Diary checks passed.");
 }
}
