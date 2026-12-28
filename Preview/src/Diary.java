package tw.neondrive;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Locale;

// The drives so far, one page each: the way that was driven, coloured by
// speed, with slides and crashes where they happened.
final class Diary {
 static final int KEPT=60;
 private static final int INK=0xfa071120,PAGE=0xff0f1e31,ROW=0xff13263b,PICK=0xff1f4153,WHITE=0xfff4f9ff,MUTED=0xffa9bdd1,MINT=0xff72ffe1,GOLD=0xffffc481,ROSE=0xffff5d7d;
 final ArrayList<Trip> trips=new ArrayList<>();
 Trip now;                             // The drive that is still going on.
 boolean open;
 int marks;                            // Pieces of rubber on the road.
 private int picked,from;
 private float downY,moved;
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 private final Path path=new Path();
 private final Typeface heavy=Typeface.create("sans-serif",Typeface.BOLD),plain=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 private final SimpleDateFormat date=new SimpleDateFormat("M 月 d 日  HH:mm",Locale.TAIWAN);

 void read(File f){
  trips.clear();
  if(!f.exists())return;
  try(FileInputStream in=new FileInputStream(f)){
   byte[] all=new byte[(int)Math.min(f.length(),4000000)];int n=0,r;
   while(n<all.length&&(r=in.read(all,n,all.length-n))>0)n+=r;
   for(String s:new String(all,0,n,StandardCharsets.UTF_8).split("\n")){Trip t=Trip.load(s);if(t!=null&&trips.size()<KEPT)trips.add(t);}
  }catch(IOException unreadable){/* An empty diary is a fresh start. */}
 }
 void write(File f){
  StringBuilder b=new StringBuilder();
  for(Trip t:pages())b.append(t.save()).append('\n');
  File part=new File(f.getPath()+".part");
  try(FileOutputStream out=new FileOutputStream(part)){out.write(b.toString().getBytes(StandardCharsets.UTF_8));}
  catch(IOException full){part.delete();return;}
  if(!part.renameTo(f))part.delete();
 }
 // Newest first, the current drive on top.
 ArrayList<Trip> pages(){
  ArrayList<Trip> all=new ArrayList<>();
  if(now!=null&&now.worth())all.add(now);
  for(Trip t:trips)if(all.size()<KEPT)all.add(t);
  return all;
 }
 void finish(){
  if(now!=null&&now.worth()){trips.add(0,now);while(trips.size()>KEPT)trips.remove(trips.size()-1);}
  now=null;
 }
 void show(){open=true;picked=from=0;}

 private void box(Canvas c,float x,float y,float w,float h,int color,float r){p.setStyle(Paint.Style.FILL);p.setColor(color);c.drawRoundRect(x,y,x+w,y+h,r,r,p);}
 private void word(Canvas c,String t,float x,float y,float size,int color,boolean bold,Paint.Align a){
  p.setStyle(Paint.Style.FILL);p.setTypeface(bold?heavy:plain);p.setTextSize(size);p.setTextAlign(a);p.setColor(color);c.drawText(t,x,y,p);
 }
 static String far(float m){return m<10000?String.format(Locale.US,"%.1f 公里",m/1000):Math.round(m/1000)+" 公里";}
 static String clock(float h){int m=Math.round(h*60)%1440;return String.format(Locale.US,"%02d:%02d",m/60,m%60);}
 private static int blend(int a,int b,float t){
  int r=0;for(int k=0;k<32;k+=8){int x=a>>>k&255,y=b>>>k&255;r|=Math.round(x+(y-x)*t)<<k;}return r;
 }
 static int pace(float kmh){return kmh<90?blend(0xff3f7fae,MINT,kmh/90):kmh<200?blend(MINT,GOLD,(kmh-90)/110):blend(GOLD,ROSE,Math.min(1,(kmh-200)/150));}

 void draw(Canvas c,float W,float H){
  c.drawColor(INK);
  ArrayList<Trip> all=pages();
  float total=0,best=0;for(Trip t:all){total+=t.metres;best=Math.max(best,t.angle);}
  word(c,"行車日記",20,34,20,WHITE,true,Paint.Align.LEFT);
  String sum=all.isEmpty()?"還沒有可以寫的":all.size()+" 趟  ·  "+far(total)+(best>0?"  ·  最大甩尾 "+Math.round(best)+"°":"")+(marks>0?"  ·  留在路上的胎痕 "+marks+" 段":"");
  word(c,sum,118,33,12,MUTED,false,Paint.Align.LEFT);
  box(c,W-84,12,68,32,ROW,8);word(c,"返回",W-50,33,13.5f,WHITE,true,Paint.Align.CENTER);
  if(all.isEmpty()){
   word(c,"開超過六百公尺，這裡就會有第一頁。",W/2,H/2,14,MUTED,false,Paint.Align.CENTER);return;
  }
  picked=Math.max(0,Math.min(picked,all.size()-1));
  int rows=rows(H);from=Math.max(0,Math.min(from,all.size()-rows));
  for(int i=0;i<rows&&from+i<all.size();i++){
   Trip t=all.get(from+i);float y=56+i*48;boolean on=from+i==picked;
   box(c,16,y,226,44,on?PICK:ROW,9);if(on)box(c,16,y+9,3,26,MINT,1.5f);
   word(c,t==now?"正在開的這趟":date.format(new Date(t.began)),30,y+19,12.5f,on?WHITE:0xffdbe8f3,true,Paint.Align.LEFT);
   String road=t.zone.equals(t.lastZone)?t.zone:t.zone+" → "+t.lastZone;
   word(c,far(t.metres)+"  ·  "+road,30,y+35,10.5f,MUTED,false,Paint.Align.LEFT);
  }
  if(all.size()>rows){
   float span=rows*48-5,h=Math.max(24,span*rows/all.size());
   box(c,247,56+(span-h)*from/Math.max(1,all.size()-rows),3,h,0xff35516b,1.5f);
  }
  page(c,all.get(picked),260,56,W-276,H-72);
 }
 static int rows(float H){return Math.max(1,(int)((H-56-12)/48));}
 private void page(Canvas c,Trip t,float x,float y,float w,float h){
  box(c,x,y,w,h,PAGE,14);
  float foot=78,mapH=h-foot;
  route(c,t,x+16,y+32,w-32,mapH-42);
  word(c,"「"+t.line()+"」",x+16,y+h-foot+14,14,GOLD,true,Paint.Align.LEFT);
  String[] name={"距離","時間","最快","甩尾","超車","碰撞"};
  int min=Math.round(t.seconds/60);
  String[] value={far(t.metres),min<1?"不到 1 分":min+" 分",Math.round(t.top)+" km/h",t.slides>0?t.slides+" 次 "+Math.round(t.angle)+"°":"—",String.valueOf(t.passes),t.faults+(t.struck>0?"（被撞 "+t.struck+"）":"")};
  float col=(w-32)/6;
  for(int i=0;i<6;i++){
   word(c,name[i],x+16+i*col,y+h-foot+36,10,MUTED,false,Paint.Align.LEFT);
   word(c,value[i],x+16+i*col,y+h-foot+54,12.5f,WHITE,true,Paint.Align.LEFT);
  }
  word(c,"遊戲時間 "+clock(t.hour)+" – "+clock(t.lastHour)+(t.rained?"  ·  有雨":""),x+w-16,y+22,10.5f,MUTED,false,Paint.Align.RIGHT);
 }
 private void route(Canvas c,Trip t,float x,float y,float w,float h){
  float x0=Float.MAX_VALUE,x1=-x0,z0=x0,z1=-x0;
  for(float[] q:t.way){x0=Math.min(x0,q[0]);x1=Math.max(x1,q[0]);z0=Math.min(z0,q[1]);z1=Math.max(z1,q[1]);}
  // A drive that went north and south lies down, so the page is well used.
  boolean turn=(z1-z0)>(x1-x0)*1.25f;
  float a=turn?z1-z0:x1-x0,b=turn?x1-x0:z1-z0,k=Math.min((w-24)/Math.max(60,a),(h-24)/Math.max(60,b));
  float cx=(x0+x1)/2,cz=(z0+z1)/2,mx=x+w/2,my=y+h/2;
  int n=t.way.size();float[] X=new float[n],Y=new float[n];
  for(int i=0;i<n;i++){float[] q=t.way.get(i);X[i]=mx+(turn?q[1]-cz:q[0]-cx)*k;Y[i]=my+(turn?q[0]-cx:-(q[1]-cz))*k;}
  p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);p.setStyle(Paint.Style.STROKE);
  path.rewind();path.moveTo(X[0],Y[0]);for(int i=1;i<n;i++)if(t.way.get(i)[3]==4)path.moveTo(X[i],Y[i]);else path.lineTo(X[i],Y[i]);
  p.setStrokeWidth(9);p.setColor(0xff1b3047);c.drawPath(path,p);
  for(int i=1;i<n;i++)if(t.way.get(i)[3]!=4){p.setStrokeWidth(3.4f);p.setColor(pace(t.way.get(i)[2]));c.drawLine(X[i-1],Y[i-1],X[i],Y[i],p);}
  for(int i=1;i<n;i++)if(t.way.get(i)[3]==1){p.setStrokeWidth(7.5f);p.setColor(GOLD);c.drawLine(X[i-1],Y[i-1],X[i],Y[i],p);}
  for(int i=1;i<n;i++)if(t.way.get(i)[3]==2){
   p.setStrokeWidth(2.2f);p.setColor(ROSE);c.drawLine(X[i]-4,Y[i]-4,X[i]+4,Y[i]+4,p);c.drawLine(X[i]-4,Y[i]+4,X[i]+4,Y[i]-4,p);
  }
  p.setStyle(Paint.Style.FILL);p.setColor(PAGE);c.drawCircle(X[0],Y[0],5.5f,p);
  p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2.2f);p.setColor(WHITE);c.drawCircle(X[0],Y[0],5.5f,p);
  p.setStyle(Paint.Style.FILL);p.setColor(WHITE);c.drawCircle(X[n-1],Y[n-1],5.5f,p);
  p.setStrokeCap(Paint.Cap.BUTT);
  // Key to the drawing, in the lower corner of the page.
  float lx=x,ly=y-14;
  p.setColor(GOLD);c.drawCircle(lx+4,ly,3.2f,p);word(c,"甩尾",lx+12,ly+4,10,MUTED,false,Paint.Align.LEFT);
  p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.8f);p.setColor(ROSE);c.drawLine(lx+44,ly-3,lx+50,ly+3,p);c.drawLine(lx+44,ly+3,lx+50,ly-3,p);
  word(c,"碰撞",lx+56,ly+4,10,MUTED,false,Paint.Align.LEFT);
  for(int i=0;i<5;i++)box(c,lx+90+i*9,ly-2,9,4,pace(20+i*75),0);
  word(c,"慢 → 快",lx+141,ly+4,10,MUTED,false,Paint.Align.LEFT);
 }
 // Returns true when the diary was closed.
 boolean down(float x,float y,float W,float H){
  downY=y;moved=0;
  if(x>=W-90&&y<=50){open=false;return true;}
  return false;
 }
 void drag(float y){
  float d=downY-y;
  if(Math.abs(d)>=48){int k=(int)(d/48);from+=k;downY-=k*48;moved+=Math.abs(k);}
 }
 void up(float x,float y,float H){
  if(moved>0||x>246||y<56)return;
  int i=(int)((y-56)/48);if(i<rows(H)&&from+i<pages().size())picked=from+i;
 }
}
