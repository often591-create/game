package tw.neondrive;

import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;
import android.graphics.Typeface;

/** Canvas overlay for the live vehicle preview. IDs match the native vehicle table. */
public final class Garage {
 public static final String[] NAME={
  "鯤鵬 T1","跳火 H4","霜脊 RX","晴帆 S4","暮刃 T6","銀弧 GT",
  "森徑 W6","雷鳴 V8","曜岩 X8","赤銅 P8","潮汐 X10","白鰭 P12",
  "Mazda MX-5","Toyota GR Supra","Porsche 911 GT3 RS","Lamborghini Huracán STO"
 };
 public static final int[] TOP={600,245,278,255,340,310,295,315,270,210,430,390,219,250,296,310};
 public static final int[] SOUND={3,0,0,0,1,1,1,2,2,2,3,3,4,5,6,7};
 public int selected=12;
 private int stockId=12,originalId;
 private static final String[] MAKE={"MAZDA    /    ND","TOYOTA    /    A90","PORSCHE    /    992","LAMBORGHINI"};
 private static final String[] MODEL={"MX-5 2.0 Roadster","GR Supra 3.0","911 GT3 RS","Huracán STO"};
 static final String[] SHORT={"MX-5","GR Supra","911 GT3 RS","Huracán STO"};
 private static final String[] DRIVE={
  "2.0 L 直四    /    6MT    /    後輪驅動","3.0 L 直六渦輪    /    8AT    /    後輪驅動",
  "4.0 L 水平對臥六缸    /    7PDK    /    後輪驅動","5.2 L V10    /    7LDF    /    後輪驅動"
 };
 private static final String[] POWER={"184","340","525","640"};
 private static final String[] ACCEL={"6.5","4.3","3.2","3.0"};

 private static final String[] BODY={
  "三棲神車","性能掀背車","拉力房車","雙座敞篷車","日系雙門跑車","豪華跑旅 GT",
  "競速旅行車","美式肌肉車","豪華休旅車","越野皮卡","極限超跑","耐久原型賽車"
 };
 private static final String[] ENGINE={
  "渦扇＋泵噴推進","直列四缸渦輪","水平對臥四缸","四缸雙凸輪軸","六缸渦輪","六缸引擎",
  "六缸引擎","V8 引擎","V8 引擎","V8 引擎","V10 引擎","V12 引擎"
 };
 private static final int[] PAINT={
  0xffff8539,0xffff495a,0xff519aff,0xfff6f8ff,0xffb17afa,0xffbfcad5,
  0xff46d699,0xffffd455,0xff525e74,0xffcf8a53,0xff49e3fd,0xfff8fafc,
  0xffec3e51,0xffffce32,0xfff3f6ff,0xff38aff5
 };
 private static final String[] NUM={"01","02","03","04","05","06","07","08","09","10","11","12"};
 private static final int WHITE=0xfff5f9ff,GRAY=0xffbacadb,MINT=0xff72ffe1,DARK=0xff091527;
 private static final float RAIL=82,ARROW=40;
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 private final Typeface bold=Typeface.create("sans-serif",Typeface.BOLD);
 private final Typeface medium=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 private final Typeface racing=Typeface.create("sans-serif-black",Typeface.ITALIC);
 private final Path[] bodies=new Path[16],windows=new Path[16];
 private final String[] speeds=new String[16],position=new String[12];
 private final LinearGradient shade=new LinearGradient(0,0,0,102,
   new int[]{0xf9091322,0xeb091322,0x00091322},new float[]{0,.735f,1},Shader.TileMode.CLAMP);

 // Side elevation in local coordinates, nose to the right. The wheel centres
 // and window outlines are independent of the main silhouette.
 private static final int[][] OUTLINE={
  {1,20,8,16,20,16,33,17,42,12,52,10,62,14,70,20,80,18,91,23,99,31,98,37,8,38,1,32},
  {5,21,10,6,54,6,71,19,91,22,96,29,95,38,4,38},
  {1,21,21,19,32,7,60,7,76,19,94,23,99,31,98,38,2,38},
  {6,23,18,20,31,20,33,15,37,15,42,21,57,21,50,10,54,10,66,21,87,23,96,29,95,37,6,37},
  {0,21,19,20,36,10,58,10,76,21,96,24,99,31,98,38,2,38},
  {2,25,22,18,37,10,58,10,74,20,92,22,99,28,99,38,2,38},
  {0,23,7,7,59,7,77,19,95,23,99,29,99,38,1,38},
  {1,18,18,17,36,8,55,8,69,18,97,19,100,26,99,38,1,38},
  {2,19,9,1,62,1,75,14,96,16,100,24,99,37,1,37},
  {0,15,34,15,35,1,60,1,72,14,97,16,100,22,100,35,0,35},
  {0,26,24,20,38,12,57,12,77,23,95,26,100,35,100,38,2,38},
  {0,22,23,22,39,6,55,6,68,20,79,19,93,21,100,31,100,38,0,38},
  {2,21,13,19,25,19,32,21,37,21,39,15,43,15,47,22,56,22,47,10,50,10,63,21,79,20,93,24,98,29,98,36,91,38,9,38,1,33},
  {3,17,11,18,24,16,34,10,44,8,55,9,73,19,88,21,96,25,99,36,94,38,8,38,2,33},
  {1,25,12,22,25,16,35,10,45,8,56,9,63,13,73,21,86,22,95,26,100,36,96,38,5,38,0,33},
  {0,23,8,21,12,18,27,16,40,12,54,12,77,23,95,27,99,34,99,38,4,38,0,32}
 };
 private static final int[][] GLASS={
  {32,19,42,13,52,11,61,15,68,21},{14,10,51,10,64,20,12,20},
  {28,19,35,10,57,10,69,19},{55,14,57,14,64,21,61,21},
  {28,20,39,13,57,13,69,20},{25,21,39,13,56,13,68,21},
  {11,10,57,10,70,20,9,20},{29,18,39,11,53,11,63,18},
  {13,5,59,5,69,16,10,16},{39,5,58,5,66,15,39,15},
  {31,22,40,15,56,15,68,22},{40,20,46,10,54,10,63,20},
  {50,13,52,13,61,21,57,21},{27,21,37,13,45,11,54,12,66,20,51,20},
  {25,19,37,12,46,11,55,12,66,21,32,21},{31,21,42,14,53,14,69,22,43,22}
 };
 private static final int[] REAR={19,22,19,24,19,20,18,18,20,18,21,18,20,20,20,20};
 private static final int[] FRONT={80,77,78,77,81,80,81,81,81,82,80,82,79,79,80,81};

 public Garage(){
  for(int i=0;i<NAME.length;i++){
   bodies[i]=polygon(OUTLINE[i]);windows[i]=polygon(GLASS[i]);
   speeds[i]=Integer.toString(TOP[i]);if(i<12)position[i]=NUM[i]+"  /  12";
  }
 }
 private static Path polygon(int[] xy){
  Path path=new Path();path.moveTo(xy[0],xy[1]);
  for(int j=2;j<xy.length;j+=2)path.lineTo(xy[j],xy[j+1]);
  path.close();return path;
 }
 private void fill(int color){p.setStyle(Paint.Style.FILL);p.setColor(color);}
 private void box(Canvas c,float x,float y,float w,float h,float r,int color){
  fill(color);c.drawRoundRect(x,y,x+w,y+h,r,r,p);
 }
 private void line(Canvas c,float x,float y,float tx,float ty,float width,int color){
  p.setStyle(Paint.Style.STROKE);p.setColor(color);p.setStrokeWidth(width);
  c.drawLine(x,y,tx,ty,p);
 }
 private void type(Canvas c,String s,float x,float y,float size,int color,Typeface face,Paint.Align align){
  fill(color);p.setTextAlign(align);p.setTypeface(face);p.setTextSize(size);c.drawText(s,x,y,p);
 }
 private void wheel(Canvas c,float x,float radius){
  fill(0xff08111e);c.drawCircle(x,35,radius,p);
  fill(0xff9bafc5);c.drawCircle(x,35,radius*.62f,p);
  fill(0xff23364b);c.drawCircle(x,35,radius*.31f,p);
 }
 private void icon(Canvas c,int i,float x,float y,float size){
  c.save();c.translate(x-size*.5f,y);c.scale(size/100,size/100);
  int paint=PAINT[i];
  fill(paint);c.drawPath(bodies[i],p);
  fill(0xff112337);c.drawPath(windows[i],p);
  if(i==1||i==2||i==6||i==8||i==9)line(c,46,7,46,21,3,paint);
  if(i==6||i==8)line(c,24,8,22,20,2,paint);
  if(i==0||i==2||i==11){
   line(c,8,26,8,14,3,paint);line(c,0,13,18,13,4,paint);
  }
  if(i==11)line(c,11,21,40,7,4,paint);
  if(i==7)line(c,2,24,98,24,4,DARK);
  if(i==0||i==10)line(c,35,26,49,34,6,0xff1a2431);
  if(i==9)line(c,2,15,32,15,3,DARK);
  if(i==8)line(c,10,19,88,19,2,0xffa9bed2);
  if(i>=12){
   line(c,28,35,70,35,2.4f,0x8d0b1728);
   line(c,26,24,73,24,1.15f,0x88ffffff);
   if(i==12){
    line(c,36,17,41,17,6,DARK);line(c,48,11,58,22,2.4f,0xffb3e7ff);
    line(c,9,20,26,20,2.6f,DARK);
   }
   if(i==13){
    line(c,41,12,38,21,2,paint);line(c,31,25,30,32,3,DARK);
    line(c,29,31,53,35,1.5f,0xffff9d00);
   }
   if(i>=14){
    line(c,10,22,7,8,3,DARK);line(c,1,8,19,8,4,0xffa3afbd);
    line(c,1,10,19,10,2,DARK);
    if(i==14){
     line(c,35,11,56,9,2.8f,DARK);line(c,33,27,38,22,3,DARK);
     line(c,29,33,71,33,4,0xffeb2338);line(c,69,22,81,22,2,DARK);
    }else{
     line(c,15,18,33,10,3,paint);line(c,31,23,41,33,6,DARK);
     line(c,29,35,70,35,4,0xffff8031);line(c,3,11,13,11,2.6f,0xffff8031);
     line(c,88,36,99,36,4,0xffff8031);
    }
   }
  }
  line(c,90,27,98,27,3,0xffecfeff);
  line(c,4,25,9,25,3,0xffff4959);
  float radius=i==8||i==9?12:9;
  wheel(c,REAR[i],radius);wheel(c,FRONT[i],radius);
  if(i==14){
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);p.setColor(0xffff3b45);
   c.drawCircle(REAR[i],35,6,p);c.drawCircle(FRONT[i],35,6,p);
  }
  c.restore();
 }
 private void arrow(Canvas c,float x,float y,int dir){
  fill(0xd00a182c);c.drawCircle(x,y,24,p);
  p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1);p.setColor(0x7ccde0f0);c.drawCircle(x,y,23.5f,p);
  line(c,x-dir*4,y-8,x+dir*4,y+.5f,2.7f,WHITE);
  line(c,x-dir*4,y+8,x+dir*4,y-.5f,2.7f,WHITE);
 }
 private static float slot(float w,boolean stock){return Math.min(stock?232:78,(w-130)/(stock?4:12));}
 private void fit(Canvas c,String label,float x,float y,float size,float width,int color,Typeface face){
  p.setTypeface(face);p.setTextSize(size);
  type(c,label,x,y,Math.min(size,size*width/Math.max(1,p.measureText(label))),color,face,Paint.Align.LEFT);
 }
 private void spec(Canvas c,String label,String value,float x,float width){
  type(c,label,x+width/2,25,10,GRAY,medium,Paint.Align.CENTER);
  type(c,value,x+width/2,53,24,WHITE,racing,Paint.Align.CENTER);
 }
 private void header(Canvas c,float W,int id){
  if(id>=12){
   int k=id-12;
   float edge=W-194,cell=Math.min(103,(edge-231)/3),sx=edge-3*cell;
   box(c,17,14,4,11,1,PAINT[id]);
   type(c,MAKE[k],28,24,12,MINT,racing,Paint.Align.LEFT);
   fit(c,MODEL[k],16,51,24,sx-30,WHITE,bold);
   fit(c,DRIVE[k],18,70,11.5f,sx-27,GRAY,medium);
   line(c,sx-4,15,sx-4,55,1,0x66546a82);
   spec(c,"動力  PS",POWER[k],sx,cell);
   spec(c,"0–100 km/h  秒",ACCEL[k],sx+cell,cell);
   spec(c,"極速  km/h",speeds[id],sx+cell*2,cell);
   type(c,"車型與性能為遊戲模擬，與原廠無關",W-17,74,10.5f,GRAY,medium,Paint.Align.RIGHT);
  }else{
   float bodyX=(W-190)*.356f+15,speedX=(W-190)*.69f+12;
   line(c,19,24,24,14,4,MINT);line(c,26,24,31,14,4,MINT);
   type(c,"原創車庫",39,24,12,MINT,bold,Paint.Align.LEFT);
   type(c,position[id],99,24,11,GRAY,racing,Paint.Align.LEFT);
   type(c,NAME[id],17,57,25,WHITE,bold,Paint.Align.LEFT);
   line(c,bodyX-13,18,bodyX-13,58,1,0x4457738d);
   type(c,BODY[id],bodyX,30,15,WHITE,bold,Paint.Align.LEFT);
   type(c,ENGINE[id],bodyX,52,12,GRAY,medium,Paint.Align.LEFT);
   type(c,"遊戲加速極速",speedX,23,11,GRAY,medium,Paint.Align.LEFT);
   type(c,speeds[id],speedX-1,57,31,WHITE,racing,Paint.Align.LEFT);
   type(c,"km/h",speedX+65,55,12,MINT,medium,Paint.Align.LEFT);
  }
  box(c,W-185,16,65,42,10,0xff26384d);
  type(c,"返回",W-152.5f,42,14,WHITE,bold,Paint.Align.CENTER);
  box(c,W-111,16,95,42,10,MINT);
  type(c,"選車出發",W-63.5f,42,14,DARK,bold,Paint.Align.CENTER);
 }
 private void tab(Canvas c,String label,float y,boolean active){
  box(c,16,y,90,35,8,active?MINT:0xf41a2c43);
  type(c,label,61,y+22,13,active?DARK:GRAY,bold,Paint.Align.CENTER);
 }
 public void draw(Canvas c,float W,float H){
  int id=selected>=0&&selected<16?selected:12;
  boolean stock=id>=12;
  fill(WHITE);p.setShader(shade);c.drawRect(0,0,W,102,p);
  c.save();c.translate(0,H);c.scale(1,-1);c.drawRect(0,0,W,102,p);c.restore();
  p.setShader(null);
  header(c,W,id);
  box(c,W-111,84,95,34,10,0xe63a3423);type(c,"改裝",W-63.5f,106,14,0xffffc481,bold,Paint.Align.CENTER);
  arrow(c,ARROW,H*.5f,-1);arrow(c,W-ARROW,H*.5f,1);
  float step=slot(W,stock),top=H-RAIL;
  box(c,W/2-71,top-26,142,21,10,0xc90b1728);
  type(c,"左右滑動旋轉車身",W/2,top-12,10.5f,WHITE,medium,Paint.Align.CENTER);
  for(int k=-1;k<=1;k+=2){
   line(c,W/2+60*k,top-15,W/2+56*k,top-19,1.5f,MINT);
   line(c,W/2+60*k,top-15,W/2+56*k,top-11,1.5f,MINT);
  }
  tab(c,"量產車",top,stock);tab(c,"原創 12",top+39,!stock);
  int count=stock?4:12;
  for(int j=0;j<count;j++){
   int i=stock?12+j:j;
   boolean active=id==i;
   float left=116+j*step+2,w=step-4,center=left+w/2;
   box(c,left,top,w,74,8,active?0xff1c3c47:0xed122136);
   if(active){
    p.setStyle(Paint.Style.STROKE);p.setColor(MINT);p.setStrokeWidth(1.5f);
    c.drawRoundRect(left,top,left+w,top+74,8,8,p);
   }
   if(stock){
    type(c,NUM[j],left+7,top+14,10,active?MINT:GRAY,racing,Paint.Align.LEFT);
    box(c,left+w-20,top+9,12,3,1.5f,PAINT[i]);
    icon(c,i,center,top+7,Math.min(w-46,99));
    type(c,SHORT[j],center,top+65,13,active?MINT:WHITE,bold,Paint.Align.CENTER);
   }else{
    type(c,NUM[i],left+6,top+17,11,active?MINT:GRAY,racing,Paint.Align.LEFT);
    box(c,left+w-17,top+11,11,3,1.5f,PAINT[i]);
    icon(c,i,center,top+27,Math.min(w-5,59));
    type(c,speeds[i],center,top+65,10,active?MINT:GRAY,racing,Paint.Align.CENTER);
   }
  }
 }
 /** Coordinates have already been scaled into the HUD's landscape viewport. */
 public int tap(float x,float y,float W,float H){
  if(y>=11&&y<=64){
   if(x>=W-115&&x<=W-10)return 1;
   if(x>=W-190&&x<W-115)return 2;
  }
  if(selected<0||selected>=16)selected=12;
  boolean stock=selected>=12;
  if(stock)stockId=selected;else originalId=selected;
  int base=stock?12:0,count=stock?4:12;
  if(Math.abs(y-H/2)<=36){
   if(x>=5&&x<=ARROW+34)selected=base+(selected-base+count-1)%count;
   else if(x>=W-ARROW-34&&x<=W-5)selected=base+(selected-base+1)%count;
  }
  float step=slot(W,stock),top=H-RAIL;
  if(y>=top-3&&y<=H-4){
   if(x>=11&&x<=110)selected=y<top+37?stockId:originalId;
   else if(x>=116&&x<116+count*step)selected=base+Math.min(count-1,(int)((x-116)/step));
  }
  return 0;
 }
}
