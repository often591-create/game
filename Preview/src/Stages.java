package tw.neondrive;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Picture;
import android.graphics.Shader;
import android.graphics.Typeface;

/** Course selection, live gate guidance and per-car results. Native code owns the clock. */
public final class Stages {
 public static final int NONE=-1,DRIVE=-2,BACK=-3,PAUSE=-4,RESUME=-5,PICK=-6,CAMERA=-7,GHOST=-8,LIGHTS=-9;
 private static final String[] TITLE={"霓虹環廊","跨海大橋","三連髮夾"};
 private static final String[] LIGHT={"深夜","夕照","晨曦"},DIST={"800 m","1,600 m","4,578 m"};
 private static final String[] ENTER={"前往起點    /    6 道門","前往起點    /    8 道門","前往起點    /    16 道門"};
 private static final int[] COLOR={0xff70f1ff,0xffffb978,0xff90f1c1};
 private static final int DARK=0xff081423,SLATE=0xff24364e,PANEL=0xff14263b,GLASS=0xda091525,
  WHITE=0xfff5f9ff,GRAY=0xffb6cadd,MINT=0xff72ffe1,GOLD=0xffffc76e,RED=0xffff836f;
 private static final float LIMIT=7.7f,TOLERANCE=3.25f;
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 private final Typeface bold=Typeface.create("sans-serif",Typeface.BOLD);
 private final Typeface body=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 private final Typeface digits=Typeface.create("sans-serif-black",Typeface.ITALIC);
 private final Path path=new Path();
 private final Picture[] artwork=new Picture[3];
 private final Main host;
 private final SharedPreferences prefs;
 private final int[] best=new int[3];
 private final String[] bestText=new String[3];
 private int car=-1,course=-1,previous,passed,missed;
 private boolean recorded,lastMiss;
 private float feedbackUntil;

 public Stages(Activity activity){
  host=(Main)activity;
  prefs=activity.getSharedPreferences("stages",Activity.MODE_PRIVATE);
  for(int id=0;id<3;id++){
   artwork[id]=new Picture();
   poster(artwork[id].beginRecording(220,116),id);
   artwork[id].endRecording();
  }
 }
 public void reset(){
  recorded=false;course=-1;passed=missed=previous=0;feedbackUntil=0;
 }
 private String key(int id){return "best_ms_"+car+"_"+id;}
 private static String clock(int ms){
  int sec=ms/1000%60,f=ms%1000;
  return ms/60000+":"+(sec<10?"0":"")+sec+"."+(f<10?"00":f<100?"0":"")+f;
 }
 private void enter(int id,int model){
  if(car!=model){
   car=model;
   for(int i=0;i<3;i++){
    best[i]=prefs.getInt(key(i),0);
    bestText[i]=best[i]>0?clock(best[i]):"尚無紀錄";
   }
  }
  reset();course=id;
 }
 private void finish(int id,int ms){
  host.buttons=0;host.steering=0;
  recorded=true;previous=best[id];
  if(previous>0&&ms>=previous)return;
  best[id]=ms;bestText[id]=clock(ms);
  prefs.edit().putInt(key(id),ms).apply();
 }

 private void fill(int color){p.setColor(color);p.setStyle(Paint.Style.FILL);}
 private void panel(Canvas c,float x,float y,float w,float h,int color){
  fill(color);c.drawRoundRect(x,y,x+w,y+h,9,9,p);
 }
 private void line(Canvas c,float x,float y,float u,float v,float weight,int color){
  p.setColor(color);p.setStrokeWidth(weight);c.drawLine(x,y,u,v,p);
 }
 private void text(Canvas c,String s,float x,float y,float size,int color,Paint.Align align){
  fill(color);p.setTextAlign(align);p.setTextSize(size);
  p.setTypeface(size>=20&&Character.isDigit(s.charAt(0))?digits:size>=14?bold:body);
  c.drawText(s,x,y,p);
 }
 private void left(Canvas c,String s,float x,float y,float size,int color){text(c,s,x,y,size,color,Paint.Align.LEFT);}
 private void right(Canvas c,String s,float x,float y,float size,int color){text(c,s,x,y,size,color,Paint.Align.RIGHT);}
 private void mid(Canvas c,String s,float x,float y,float size,int color){text(c,s,x,y,size,color,Paint.Align.CENTER);}
 private void key(Canvas c,String s,float x,float y,float w,float h,int color){
  panel(c,x,y,w,h,color);mid(c,s,x+w*.5f,y+h*.5f+5,14,color==SLATE?WHITE:DARK);
 }
 private void poly(Canvas c,int color,float... xy){
  fill(color);path.rewind();path.moveTo(xy[0],xy[1]);
  for(int k=2;k<xy.length;k+=2)path.lineTo(xy[k],xy[k+1]);
  path.close();c.drawPath(path,p);
 }
 private void trace(Canvas c,float width,int color){
  p.setStyle(Paint.Style.STROKE);p.setColor(color);p.setStrokeWidth(width);c.drawPath(path,p);
 }
 // Record the route illustrations once. They are drawn only in the picker.
 private void poster(Canvas c,int id){
  int sky=id==0?0xff191648:id==1?0xff72496e:0xff317899;
  int horizon=id==0?0xff9d4fb1:id==1?0xffff9551:0xffffd6a3;
  fill(WHITE);p.setShader(new LinearGradient(0,0,0,73,sky,horizon,Shader.TileMode.CLAMP));
  c.drawRect(0,0,220,116,p);p.setShader(null);
  if(id==2){
   fill(0xffffeabe);c.drawCircle(139,38,15,p);
   poly(c,0xff879ba5,0,66,28,41,41,46,85,15,112,37,127,33,155,51,192,26,220,47,220,85,0,85);
   poly(c,0xfff5f8ec,59,34,85,15,108,34,91,29,85,35,78,29);
   poly(c,0xfff1f5e8,175,38,192,26,212,41,193,35,188,39);
   poly(c,0xff40667a,0,55,35,37,80,62,122,45,154,61,220,47,220,97,0,97);
   poly(c,0xff215360,0,52,65,75,122,58,168,69,220,53,220,116,0,116);
   path.rewind();path.moveTo(116,61);
   path.cubicTo(164,65,171,69,97,74);path.cubicTo(22,79,32,87,120,88);
   path.cubicTo(223,89,160,98,92,120);
   trace(c,8,0xff8eb9b5);trace(c,6,DARK);trace(c,1.1f,GOLD);
   for(int k=0;k<18;k++){
    int x=k<9?k*7:164+(k-9)*8,y=88+((k*23)%32),h=11+k%4*5;
    poly(c,0xff112e38,x-8,y,x,y-h,x+8,y);
   }
   return;
  }
  if(id==0){
   fill(0xffecd9ff);c.drawCircle(123,23,9,p);
   for(int j=0;j<21;j++)c.drawCircle(j*11,4+(j*13)%27,.6f,p);
   for(int j=0;j<16;j++){
    int x=14*j,y=7+Math.abs(j*11%43)+Math.max(0,4-Math.abs(j-8))*10;
    fill(j%2==0?0xff232451:0xff101d3b);c.drawRect(x,y,x+13,85,p);
    int tint=j%3==0?0xffff64bf:COLOR[0];
    line(c,x+11,y,x+11,74,1,tint);
    for(int k=y+5;k<69;k+=7)line(c,x+2,k,x+7,k,1,0x80ffe8c9);
   }
   fill(DARK);c.drawRect(0,75,220,116,p);
   line(c,56,48,56,86,6,DARK);line(c,164,48,164,86,6,DARK);
   path.rewind();path.addOval(33,33,187,58,Path.Direction.CW);
   trace(c,11,0xff12213e);trace(c,6,0xff15a3cf);trace(c,3,0xff263e78);
   line(c,84,62,136,62,2,0xffff6cd0);
  }else{
   fill(0xffffdd9f);c.drawCircle(128,46,20,p);
   fill(0xff714b64);c.drawRect(0,70,220,116,p);
   for(int k=0;k<18;k++){
    int x=k*61%217;line(c,x,73+k*2,x+26,73+k*2,1,0xffe59676);
   }
   for(int side=-1;side<=1;side+=2){
    int x=110+side*44;
    for(int k=-5;k<=5;k++)line(c,x,18,x+7*k,78,.92f,0xffffd9a1);
    line(c,x,13,x,101,6,0xff322a47);line(c,x-side*3,13,x-side*3,82,1,COLOR[1]);
    line(c,110+side*13,55,110+side*13,75,2.8f,0xff4e3b55);
   }
   line(c,66,29,154,29,4,0xff322a47);
  }
  poly(c,0xff141e37,102,71,118,71,214,116,6,116);
  for(int d=-1;d<=1;d+=2){
   line(c,110+d*7,71,110+d*100,116,2,d<0&&id==0?0xffff68b8:COLOR[id]);
   line(c,110+d*7,73,110+d*68,116,1,0x90ffffff);
   line(c,110+d*40,105,110+d*52,116,2,WHITE);
   line(c,110+d*17,84,110+d*26,92,1,WHITE);
  }
 }

 private void picker(Canvas c,float W,float H){
  c.drawColor(0xf5071120);
  float w=Math.min(880,W),h=Math.min(420,H),pitch=(w-26)/3;
  c.save();c.translate((W-w)/2,(H-h)/2);
  panel(c,18,16,4,26,MINT);left(c,"區間計時賽",32,37,21,WHITE);
  left(c,"封路賽道    /    無需升級",155,35,12,MINT);
  right(c,Garage.NAME[car],w-119,35,13,WHITE);
  key(c,"返回",w-101,11,83,37,SLATE);
  for(int id=0;id<3;id++){
   float x=18+id*pitch,width=pitch-10,bottom=h-55;
   int tint=COLOR[id];
   panel(c,x,60,width,bottom-60,PANEL);
   c.save();c.translate(x,60);
   path.rewind();path.addRoundRect(0,0,width,bottom-60,9,9,Path.Direction.CW);c.clipPath(path);
   c.scale(width/220,(bottom-180)/116);c.drawPicture(artwork[id]);c.restore();
   panel(c,x+9,69,30,20,GLASS);mid(c,"0"+(id+1),x+24,83,12,tint);
   panel(c,x+width-52,69,43,20,GLASS);mid(c,LIGHT[id],x+width-30.5f,83,11,WHITE);
   left(c,TITLE[id],x+13,bottom-92,18,WHITE);
   right(c,DIST[id],x+width-13,bottom-93,13,tint);
   left(c,"本車最佳",x+13,bottom-67,12,GRAY);
   right(c,bestText[id],x+width-13,bottom-66,14,best[id]>0?tint:WHITE);
   key(c,ENTER[id],x+11,bottom-50,width-22,39,tint);
  }
  mid(c,"左右移動穿門，每漏一門加 2 秒。彎道自動對齊，放開加速即可減速。",w/2,h-23,13,GRAY);
  c.restore();
 }

 private void guidance(Canvas c,float x,float[] s){
  int count=(int)s[Main.ST_COUNT];
  float lane=s[Main.ST_LANE],offset=s[Main.ST_OFFSET];
  boolean align=Math.abs(offset-lane)<=TOLERANCE;
  boolean next=lane!=0&&passed+missed<count;
  float distance=next?s[Main.ST_NEXT]:s[Main.ST_LENGTH]-s[Main.ST_PROGRESS];
  int tint=!next?GOLD:align?MINT:lane<0?COLOR[0]:0xffffaf2b;
  panel(c,x-109,14,218,65,GLASS);
  String hint=!next?"終點":align?"已對準":lane<0?"靠左":"靠右";
  left(c,hint,x-95,39,16,tint);
  right(c,Math.max(0,Math.round(distance))+" m",x+23,39,15,WHITE);
  right(c,next?"第 "+(passed+missed+1)+" / "+count+" 門":"最後直道",x+95,38,11,GRAY);
  if(!next){
   for(int j=0;j<2;j++)for(int i=0;i<38;i++){
    fill(((i+j)&1)==0?WHITE:SLATE);c.drawRect(x-95+i*5,52+j*5,x-90+i*5,57+j*5,p);
   }
   return;
  }
  // The colored interval uses the same lateral units as the gate test.
  float scale=93/LIMIT,lo=x+scale*(lane-TOLERANCE),hi=x+scale*(lane+TOLERANCE);
  line(c,x-95,59,x+95,59,6,SLATE);
  line(c,x,53,x,65,1,GRAY);
  line(c,lo,59,hi,59,6,tint);
  line(c,lo,52,lo,66,2,tint);line(c,hi,52,hi,66,2,tint);
  float mark=x+scale*Math.min(LIMIT,Math.max(-LIMIT,offset));
  fill(DARK);c.drawCircle(mark,59,7,p);fill(WHITE);c.drawCircle(mark,59,5,p);
 }
 private void race(Canvas c,float W,float H,float[] s){
  int good=(int)s[Main.ST_PASS],bad=(int)s[Main.ST_MISS];
  float elapsed=s[Main.ST_TIME];
  if(good+bad>passed+missed){
   lastMiss=bad>missed;feedbackUntil=elapsed+.8f;
  }
  passed=good;missed=bad;
  float x=W/2,length=s[Main.ST_LENGTH],progress=s[Main.ST_PROGRESS];
  panel(c,16,14,172,82,GLASS);
  left(c,TITLE[course],28,34,13,COLOR[course]);
  right(c,bad>0?"+"+bad*2+" 秒":"無罰秒",176,34,12,bad>0?RED:MINT);
  left(c,clock(Math.round(elapsed*1000)),27,60,24,WHITE);
  left(c,Math.round(progress)+" / "+Math.round(length)+" m",28,78,11,GRAY);
  right(c,"通過 "+good+" 門",176,78,11,WHITE);
  line(c,28,86,176,86,3,SLATE);
  if(length>0)line(c,28,86,28+148*Math.min(1,progress/length),86,3,COLOR[course]);
  guidance(c,x,s);
  host.hud.key(c,host.viewName[host.camera],W-155,14,81,36,GLASS,WHITE);
  host.hud.key(c,"Ⅱ",W-65,14,48,36,GLASS,WHITE);
  host.hud.lightButton(c,96);
  if(s[Main.ST_GHOST]>=0){
   int gap=Math.round(progress-s[Main.ST_GHOST]);
   int tint=host.hideGhost?GRAY:gap<0?GOLD:MINT;
   String pace=elapsed==0?"追逐上回車影":gap==0?"與上回並排":(gap>0?"領先上回 ":"落後上回 ")+Math.abs(gap)+" m";
   panel(c,W-155,56,138,34,GLASS);
   mid(c,host.hideGhost?"顯示車影":pace,W-86,78,13,tint);
  }
  host.hud.pad(c,"",64,H-60,36,WHITE,host.steering<-.2f,-1);
  host.hud.pad(c,"",148,H-60,36,WHITE,host.steering>.2f,1);
  host.hud.pad(c,"煞車",W-141,H-57,32,WHITE,(host.buttons&2)!=0,0);
  host.hud.pad(c,"加速",W-69,H-66,38,MINT,(host.buttons&1)!=0,0);
  if(elapsed<=0){
   panel(c,x-124,H-80,248,61,GLASS);
   mid(c,"按住加速起跑",x,H-55,18,MINT);
   mid(c,"將白點移入色帶，穿過第一道門",x,H-34,12,WHITE);
  }else{
   panel(c,x-61,H-62,122,45,GLASS);
   right(c,Integer.toString(Math.round(s[2])),x+9,H-30,28,WHITE);
   left(c,"km/h",x+17,H-32,12,GRAY);
   if(elapsed<feedbackUntil){
    panel(c,x-61,H-99,122,31,GLASS);
    mid(c,lastMiss?"漏門  +2 秒":"成功穿門",x,H-79,14,lastMiss?RED:MINT);
   }
  }
 }

 private void stat(Canvas c,float x,String label,String value,int tint){
  left(c,label,x,151,12,GRAY);left(c,value,x,177,16,tint);
 }
 private void summary(Canvas c,float W,float H,float[] s,boolean done){
  int result=Math.round(s[Main.ST_RESULT]*1000),elapsed=Math.round(s[Main.ST_TIME]*1000);
  if(done&&!recorded)finish(course,result);
  boolean improved=done&&(previous<=0||result<previous);
  int reference=done?previous:best[course],miss=(int)s[Main.ST_MISS];
  c.drawColor(0x73050b18);c.save();c.translate(W/2-222,H/2-136);
  panel(c,0,0,444,272,0xf70a1526);
  left(c,!done?"已暫停":improved?"本車新紀錄":"完成計時",21,33,20,improved?MINT:WHITE);
  right(c,TITLE[course]+"    /    "+Garage.NAME[car],422,31,12,COLOR[course]);
  left(c,done?"總成績":"行駛時間",21,63,12,GRAY);
  left(c,clock(done?result:elapsed),19,108,37,WHITE);
  left(c,done?"先前最佳":"本車最佳",261,63,12,GRAY);
  left(c,reference==0?"尚無紀錄":clock(reference),260,94,22,GOLD);
  if(done&&reference>0){
   String delta=reference==result?"追平紀錄":(improved?"快 ":"慢 ")+clock(Math.abs(result-reference));
   left(c,delta,261,113,12,improved?MINT:GRAY);
  }
  line(c,21,126,423,126,1,SLATE);
  stat(c,21,done?"行駛時間":"剩餘距離",done?clock(elapsed):Math.round(s[Main.ST_LENGTH]-s[Main.ST_PROGRESS])+" m",WHITE);
  stat(c,136,"漏門罰秒","+"+miss*2+" 秒",miss>0?RED:MINT);
  stat(c,231,"通過門數",(int)s[Main.ST_PASS]+" / "+(int)s[Main.ST_COUNT],WHITE);
  stat(c,326,done?"終點速度":"目前速度",Math.round(done?s[Main.ST_TRAP]:s[2])+" km/h",WHITE);
  key(c,"返回選單",25,210,126,42,SLATE);
  key(c,done?"重跑追車影":"重跑",159,210,126,42,done?MINT:SLATE);
  key(c,done?"另選賽道":"繼續",293,210,126,42,done?SLATE:MINT);
  c.restore();
 }

 public void draw(Canvas c,float W,float H,float[] s,int model,boolean paused){
  int id=(int)s[Main.STAGE];
  boolean done=s[Main.ST_RESULT]>0;
  if(id!=course||car!=model||recorded&&!done)enter(id,model);
  if(id<0)picker(c,W,H);
  else if(paused||done)summary(c,W,H,s,done);
  else race(c,W,H,s);
 }
 public int tap(float x,float y,float W,float H,float[] s,boolean paused){
  int id=(int)s[Main.STAGE];
  if(id<0){
   float w=Math.min(880,W),h=Math.min(420,H),pitch=(w-26)/3;
   x-=(W-w)/2;y-=(H-h)/2;
   if(x>=w-104&&x<=w-15&&y>=8&&y<=51)return BACK;
   if(x<18||x>w-18||y<60||y>h-55||(x-18)%pitch>pitch-10)return NONE;
   return (int)((x-18)/pitch);
  }
  boolean done=s[Main.ST_RESULT]>0;
  if(paused||done){
   if(Math.abs(y-H/2-95)>22)return NONE;
   x-=W/2;
   if(Math.abs(x+134)<=63)return BACK;
   if(Math.abs(x)<=63)return id;
   if(Math.abs(x-134)<=63)return done?PICK:RESUME;
   return NONE;
  }
  if(y<=56&&x>=W-69)return PAUSE;
  if(y<=56&&x>=W-158)return CAMERA;
  if(y>56&&y<=94&&x>=W-158&&s[Main.ST_GHOST]>=0)return GHOST;
  if(y>=94&&y<132&&x>=W-110)return LIGHTS;
  return DRIVE;
 }
}
