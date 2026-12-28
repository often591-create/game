package tw.neondrive;
// Drives the passenger with a made-up clock and checks how often it speaks.
final class CoDriverTest {
 static void check(boolean ok,String what){if(!ok)throw new AssertionError(what);}
 static int count;static long lastAt;static String lastLine="";
 static String step(CoDriver d,CoDriver.Sight v,long now){
  String s=d.look(v,now);
  if(s!=null){
   check(count==0||now-lastAt>=CoDriver.GAP,"too soon: "+s);
   check(s.length()<=34,"too long: "+s);
   System.out.printf("%6.1f s  %s%n",now/1000.,s);count++;lastAt=now;lastLine=s;
  }
  return s;
 }
 public static void main(String[] a){
  CoDriver d=new CoDriver();CoDriver.Sight v=new CoDriver.Sight();
  v.light=1;v.kmh=80;v.loose=true;long now=1000;
  // An ordinary half hour: rain every three minutes, some knocks and slides.
  for(int i=0;i<18000;i++,now+=100){
   double t=i*.1;
   v.metres+=v.kmh/36;v.rain=t%180<45&&t>60?1:0;
   v.soak=(float)Math.max(0,Math.min(1,v.rain>0?1:1-(t%180-45)/83));v.fill=(float)Math.max(0,.7-(t%180)/200);
   v.light=t%900<600?1:0;v.kmh=t%240>205?0:t%300<20?260:90;
   v.angle=t%70>66?31:0;v.splash=t%50>49?.9f:0;if(i%2500<4)v.impacts++;
   step(d,v,now);
  }
  check(count>=12&&count<=48,"lines in half an hour: "+count);
  // A dry, dull stretch stays nearly silent.
  int before=count;CoDriver q=new CoDriver();v=new CoDriver.Sight();v.light=1;v.kmh=60;count=0;
  for(int i=0;i<1200;i++,now+=100){v.metres+=1;step(q,v,now);}
  check(count<=1,"chatter: "+count);
  System.out.println("Co-driver checks passed, "+before+" lines in 30 minutes.");
 }
}
