package tw.neondrive;

// The passenger seat. Now and then a short remark about something that has
// really just happened, taken from the running simulation. No Android here,
// so Tests/CoDriverTest.java can drive it with a made-up clock.
final class CoDriver {
 static final long GAP=38000,SHOWN=5200;
 // What one look at the road contains.
 static final class Sight {
  float kmh,metres,light,rain,soak,fill,splash,angle,x,z,hour,impact;
  int impacts,struck,passes;boolean loose;long rx,rz,clock;
 }
 private static final int RAIN=0,CLEARED=1,DRYING=2,DRY=3,SPLASH=4,SLIDE=5,KNOCKS=6,CLEAN=7,DUSK=8,DAWN=9,REST=10,FAST=11,LONG=12,STRUCK=13,PLACE=14,COUNT=15;
 private final long[] said=new long[COUNT];
 private final java.util.ArrayDeque<Long> knocks=new java.util.ArrayDeque<>();
 private long last,started,rainEnd,still,calm;
 private boolean known,raining,wasWet,dark,sliding,slideHit;
 private int impacts,struck;
 private float cleanFrom,most,seenMetres;
 // Optional: what this city remembers, and the page being written.
 CityMemory city;Trip trip;
 CoDriver(){java.util.Arrays.fill(said,Long.MIN_VALUE/2);}

 private String say(int what,long now,long again,String line){
  if(now-last<GAP||now-said[what]<again)return null;
  last=now;said[what]=now;return line;
 }
 // Called while driving. Returns a line to show, or null, which is usual.
 String look(Sight v,long now){
  final long minute=60000;
  if(!known||v.metres<seenMetres-1){
   // A new place or a new drive. Nothing to compare with yet.
   if(!known){started=now;last=now-GAP+9000;}
   known=true;raining=v.rain>.25f;wasWet=v.soak>.3f;dark=v.light<.3f;impacts=v.impacts;struck=v.struck;
   cleanFrom=v.metres;seenMetres=v.metres;still=now;sliding=false;knocks.clear();
   return null;
  }
  seenMetres=v.metres;
  String line=null;
  if(v.impacts!=impacts){
   for(int i=impacts;i<v.impacts&&i<impacts+5;i++)knocks.add(now);
   impacts=v.impacts;cleanFrom=v.metres;slideHit=true;
   if(city!=null&&v.impact>7)city.crashed(v.rx,v.rz,v.x,v.z,v.clock);
  }
  if(v.struck!=struck){
   boolean hit=v.struck>struck;struck=v.struck;
   if(hit&&(line=say(STRUCK,now,4*minute,"這下是他撞你，不是你撞他。不扣分。"))!=null)return line;
  }
  while(!knocks.isEmpty()&&now-knocks.peek()>22000)knocks.poll();
  if(knocks.size()>=3){
   line=say(KNOCKS,now,5*minute,"短短二十秒撞了 "+knocks.size()+" 次。早一點鬆油門，車停得比你想的快。");
   if(line!=null){knocks.clear();return line;}
  }
  if(city!=null){
   boolean free=now-last>=GAP;
   String place=city.pass(v.rx,v.rz,v.x,v.z,v.kmh,v.clock,free);
   if(place!=null&&(line=say(PLACE,now,0,place))!=null)return line;
  }
  // A slide is judged when it is over.
  float angle=Math.abs(v.angle);
  if(v.loose&&angle>14&&v.kmh>30){if(!sliding){sliding=true;slideHit=false;most=0;}most=Math.max(most,angle);calm=now;}
  else if(sliding&&now-calm>700){
   sliding=false;
   if(!slideHit&&most>=20&&trip!=null)trip.slid(most);
   if(!slideHit&&most>=24&&city!=null)city.slid(v.rx,v.rz,v.x,v.z,most,v.clock);
   if(!slideHit&&most>=24&&v.kmh>25&&(line=say(SLIDE,now,3*minute,"這次甩了 "+Math.round(most)+"°，出彎很乾淨。"))!=null)return line;
  }
  boolean rains=raining?v.rain>.05f:v.rain>.25f;
  if(rains!=raining){
   raining=rains;
   if(rains){
    if((line=say(RAIN,now,6*minute,"開始下雨了。水會先積在路邊和低窪的地方。"))!=null)return line;
   }else{
    rainEnd=now;
    if((line=say(CLEARED,now,6*minute,v.light>.4f?"雨停了。等太陽曬一下，車輪壓過的地方會先乾。":"雨停了。晚上沒有太陽，路面會濕很久。"))!=null)return line;
   }
  }
  if(!raining&&v.soak>.6f)wasWet=true;
  if(wasWet&&!raining&&v.light>.4f&&v.soak<.40f&&v.soak>.12f&&v.fill>.25f&&
     (line=say(DRYING,now,9*minute,"看路面：高的地方先乾，水窪慢慢縮到最低處。"))!=null)return line;
  if(wasWet&&v.soak<=0&&v.fill<=.12f){
   wasWet=false;
   long took=rainEnd>0?(now-rainEnd)/1000:0;
   if((line=say(DRY,now,9*minute,took>30&&took<1800?"路全乾了，從雨停算起 "+took+" 秒。":"路全乾了。"))!=null)return line;
  }
  if(v.splash>.72f&&v.kmh>55&&(line=say(SPLASH,now,7*minute,"這攤水夠深。"+Math.round(v.kmh)+" km/h 壓過去，水只能往兩邊跑。"))!=null)return line;
  boolean night=dark?v.light<.45f:v.light<.25f;
  if(night!=dark){
   dark=night;
   if((line=night?say(DUSK,now,10*minute,"天黑了。路面只要還濕著，整條街的燈都會倒過來。")
     :say(DAWN,now,10*minute,"天亮了。你開了 "+String.format(java.util.Locale.US,"%.1f",v.metres/1000)+" 公里，我只負責看風景。"))!=null)return line;
  }
  if(v.kmh>240&&(line=say(FAST,now,8*minute,Math.round(v.kmh)+" km/h。眨一次眼，車已經跑了 "+Math.round(v.kmh/3.6f*.3f)+" 公尺。"))!=null)return line;
  if(v.metres-cleanFrom>3000&&(line=say(CLEAN,now,8*minute,"三公里沒碰到任何東西。我有在數。"))!=null)return line;
  if(v.kmh>3)still=now;
  else if(now-still>25000&&(line=say(REST,now,10*minute,"不急，停一下也好。雲還在走。"))!=null)return line;
  if(now-started>25*minute&&(line=say(LONG,now,30*minute,"開了二十幾分鐘了。讓眼睛休息一下，城市不會跑掉。"))!=null)return line;
  return null;
 }
}
