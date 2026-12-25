package tw.neondrive;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.ImageDecoder;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.CancellationSignal;
import android.os.Handler;
import android.os.Looper;
import android.util.Size;
import java.io.IOException;
import java.util.Arrays;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Local photo index. MediaStore owns the originals; each slot stores its latest URI. */
public final class Postcards {
 private static final int DARK=0xff081423,PANEL=0xff13263b,WHITE=0xfff4f9ff,
  MUTED=0xffb2c7da,MINT=0xff72ffe1,AMBER=0xffffc481;
 private static final int[] ACCENT={0xffffc8ac,MINT,0xffffb063,0xffc1baff};
 private static final int[] SKY={0xff635786,0xff126090,0xff67446a,0xff161837};
 private static final int[] LIGHT={0xffffbf96,0xff82e8e1,0xffff8749,0xff474074};
 private static final String[] NUM={"01","02","03","04","05","06","07","08"};
 private static final Size THUMB=new Size(400,220);
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
 private final Typeface title=Typeface.create("sans-serif",Typeface.BOLD);
 private final Typeface normal=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 private final RectF dest=new RectF();
 private final Path path=new Path();
 private final LinearGradient[] sky=new LinearGradient[4];
 private final SharedPreferences prefs;
 private final ContentResolver media;
 private final Handler ui=new Handler(Looper.getMainLooper());
 private final ExecutorService loader=Executors.newSingleThreadExecutor(r->new Thread(r,"Neon.Postcards"));
 private final String[] uri=new String[32],progress=new String[4];
 private final Bitmap[] images=new Bitmap[8];
 private final boolean[] unavailable=new boolean[8];
 private CancellationSignal request;
 private String total;
 private int collected,period,detail=-1;
 private boolean opened;

 public Postcards(Activity host){
  prefs=host.getSharedPreferences("postcards",0);
  media=host.getApplicationContext().getContentResolver();
  for(int i=0;i<32;i++)uri[i]=prefs.getString("photo"+i,null);
  for(int i=0;i<4;i++)sky[i]=new LinearGradient(0,0,0,62,SKY[i],LIGHT[i],Shader.TileMode.CLAMP);
  updateProgress();
 }
 private void updateProgress(){
  collected=0;
  for(int t=0;t<4;t++){
   int n=0;
   for(int i=0;i<8;i++)if(has(t*8+i))n++;
   progress[t]=n+" / 8";collected+=n;
  }
  total="已收集  "+collected+" / 32";
 }
 public int count(){return collected;}
 public boolean has(int slot){return slot>=0&&slot<32&&uri[slot]!=null;}
 public void record(int slot,String link){
  if(slot<0||slot>=32||link==null||!link.startsWith("content://media/"))return;
  if(Looper.myLooper()!=Looper.getMainLooper()){ui.post(()->record(slot,link));return;}
  prefs.edit().putString("photo"+slot,link).apply();
  uri[slot]=link;updateProgress();
  if(opened&&slot/8==period&&(detail<0||detail==slot%8))loadPage();
 }
 public void open(int selected){
  if(loader.isShutdown())return;
  period=Math.max(0,Math.min(3,selected));detail=-1;opened=true;
  loadPage();
 }
 private void discard(){
  if(request!=null)request.cancel();
  request=null;
  Arrays.fill(images,null);Arrays.fill(unavailable,false);
 }
 public void close(){opened=false;detail=-1;discard();}
 public void release(){close();loader.shutdownNow();}

 // At most one visible page in memory. A canceled request must never paint
 // an old photo over another time, site, or replacement shot.
 private void loadPage(){
  discard();
  final CancellationSignal page=new CancellationSignal();
  request=page;
  final boolean large=detail>=0;
  for(int i=0;i<8;i++){
   final int card=i,slot=period*8+i;
   if((detail>=0&&i!=detail)||!has(slot))continue;
   final String link=uri[slot];
   loader.execute(()->{
    if(page.isCanceled())return;
    Bitmap loaded=null;
    try{
     Uri source=Uri.parse(link);
     if(!large)loaded=media.loadThumbnail(source,THUMB,page);
     else loaded=ImageDecoder.decodeBitmap(ImageDecoder.createSource(media,source),(decoder,info,src)->{
      // MediaStore thumbnails on some devices are tiny even for large requests.
      int w=info.getSize().getWidth(),h=info.getSize().getHeight();
      float fit=Math.min(1f,Math.min(1440f/w,900f/h));
      decoder.setTargetSize(Math.max(1,Math.round(w*fit)),Math.max(1,Math.round(h*fit)));
      decoder.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
     });
    }
    catch(IOException|RuntimeException|OutOfMemoryError ignored){}
    if(page.isCanceled())return;
    final Bitmap image=loaded;
    ui.post(()->{
     if(request!=page||!link.equals(uri[slot]))return;
     images[card]=image;unavailable[card]=image==null;
    });
   });
  }
 }

 private void fill(int color){p.setStyle(Paint.Style.FILL);p.setColor(color);}
 private void panel(Canvas c,float x,float y,float w,float h,int color){
  fill(color);c.drawRoundRect(x,y,x+w,y+h,9,9,p);
 }
 private void line(Canvas c,float x,float y,float u,float v,float width,int color){
  p.setStrokeWidth(width);p.setColor(color);c.drawLine(x,y,u,v,p);
 }
 private void text(Canvas c,String label,float x,float y,float size,int color,Paint.Align align){
  fill(color);p.setTypeface(size>=15?title:normal);p.setTextAlign(align);p.setTextSize(size);
  c.drawText(label,x,y,p);
 }
 private void left(Canvas c,String s,float x,float y,float size,int color){
  text(c,s,x,y,size,color,Paint.Align.LEFT);
 }
 private void center(Canvas c,String s,float x,float y,float size,int color){
  text(c,s,x,y,size,color,Paint.Align.CENTER);
 }

 // Stylized place illustrations are deliberately distinct from a capture.
 private void landscape(Canvas c,int i){
  final int horizon=0xff273750,ink=0xff122236,a=ACCENT[period];
  fill(WHITE);p.setShader(sky[period]);c.drawRect(0,0,160,80,p);p.setShader(null);
  float sun=period==1?15:period==3?20:33;
  fill(a);c.drawCircle(120,sun,10,p);
  if(period==3){
   fill(SKY[period]);c.drawCircle(124,sun-3,8,p);
   fill(WHITE);for(int k=1;k<11;k++)c.drawCircle(13*k,6+(k*13)%22,.65f,p);
  }
  fill(horizon);path.rewind();path.moveTo(0,50);path.lineTo(32,32);path.lineTo(65,51);
  path.lineTo(97,38);path.lineTo(130,49);path.lineTo(160,39);path.lineTo(160,80);
  path.lineTo(0,80);path.close();c.drawPath(path,p);
  fill(ink);c.drawRect(0,57,160,80,p);
  if(i==0||i==3){
   for(int j=0;j<10;j++){
    int x=16*j,y=27+(j*17+i*4)%26;
    if(i==0&&j==4)y=13;
    fill(ink);c.drawRect(x,y,x+14,62,p);
    if(i==3){fill(0xffd3f5ff);c.drawRect(x,y,x+14,y+2,p);}
    for(int w=y+5;w<54;w+=8)line(c,x+3,w,x+9,w,1,a);
   }
   if(i==0)line(c,71,17,71,5,1.8f,ink);
  }else if(i==1||i==4){
   if(i==1){
    line(c,54,58,54,18,4,ink);line(c,35,21,102,21,3,ink);
    line(c,54,38,81,21,2,ink);line(c,90,21,90,39,1,ink);
    fill(ink);c.drawRect(81,38,100,47,p);c.drawRect(64,50,127,61,p);
   }else{
    for(int x=46;x<=110;x+=64){
     line(c,x,59,x,15,4,ink);
     for(int s=-1;s<=1;s+=2)for(int k=1;k<=3;k++)line(c,x,18,x+s*k*10,48,1.1f,a);
    }
    line(c,0,49,160,49,4,ink);
   }
   for(int j=0;j<5;j++)line(c,81+j*5,60+4*j,143-j*6,60+4*j,1,a);
  }else if(i==2){
   fill(ink);path.rewind();path.moveTo(4,60);path.lineTo(68,11);
   path.lineTo(126,60);path.close();c.drawPath(path,p);
   fill(WHITE);path.rewind();path.moveTo(46,28);path.lineTo(68,11);path.lineTo(88,28);
   path.lineTo(70,22);path.lineTo(63,27);path.lineTo(59,23);path.close();c.drawPath(path,p);
  }else{
   path.rewind();path.moveTo(64,84);
   if(i==5)path.cubicTo(175,48,-35,64,86,36);
   if(i==6)path.lineTo(92,39);
   if(i==7){path.cubicTo(64,-8,166,53,104,55);path.lineTo(0,55);}
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(11);p.setColor(ink);c.drawPath(path,p);
   p.setStrokeWidth(1.5f);p.setColor(a);c.drawPath(path,p);
   if(i==6)for(int x=12;x<60;x+=22)line(c,x,70,x,35,5,ink);
  }
 }
 private void image(Canvas c,int i,float x,float y,float w,float h,boolean fit){
  c.save();
  dest.set(x,y,x+w,y+h);
  path.rewind();path.addRoundRect(dest,7,7,Path.Direction.CW);c.clipPath(path);
  Bitmap bitmap=images[i];
  if(bitmap==null){
   c.translate(x,y);c.scale(w/160,h/80);landscape(c,i);
  }else{
   float sx=w/bitmap.getWidth(),sy=h/bitmap.getHeight();
   float ratio=fit?Math.min(sx,sy):Math.max(sx,sy);
   float dx=(w-bitmap.getWidth()*ratio)*.5f,dy=(h-bitmap.getHeight()*ratio)*.5f;
   dest.set(x+dx,y+dy,x+w-dx,y+h-dy);
   fill(WHITE);c.drawBitmap(bitmap,null,dest,p);
  }
  c.restore();
 }
 private void card(Canvas c,int i,float x,float y,float w,float h){
  panel(c,x,y,w,h,PANEL);
  image(c,i,x+2,y+2,w-4,h-29,false);
  panel(c,x+8,y+8,26,17,0xd4091528);
  center(c,NUM[i],x+21,y+20,10,WHITE);
  left(c,Main.SITES[i],x+10,y+h-9,13,WHITE);
  boolean taken=has(period*8+i);
  if(images[i]!=null){
   line(c,x+w-23,y+h-14,x+w-19,y+h-10,2,MINT);
   line(c,x+w-19,y+h-10,x+w-11,y+h-18,2,MINT);
  }else{
   String status=unavailable[i]?"無法讀取":taken?"載入中":"待拍攝";
   text(c,status,x+w-9,y+h-9,11,unavailable[i]?AMBER:MUTED,Paint.Align.RIGHT);
  }
 }
 private void preview(Canvas c,float w,float h){
  int a=ACCENT[period],i=detail;
  boolean taken=has(period*8+i);
  float x=w-227;
  panel(c,18,62,w-265,h-85,PANEL);
  image(c,i,22,66,w-273,h-93,true);
  left(c,Main.PERIODS_PHOTO[period],x,89,14,a);
  left(c,Main.SITES[i],x,124,24,WHITE);
  String info=unavailable[i]?"原圖無法讀取，拍攝紀錄仍保留。":
    images[i]!=null?"顯示最近一次拍攝的照片。":taken?"正在載入照片…":"抵達後開啟拍照模式，留下風景。";
  left(c,info,x,152,12,MUTED);
  line(c,x,177,w-21,177,1,0xff33465c);
  left(c,"將切到自由駕駛並固定時段，",x,206,13,WHITE);
  left(c,"並將本次行車里程歸零。",x,228,13,AMBER);
  panel(c,x,h-81,205,46,MINT);
  center(c,taken?"前往重拍":"前往拍攝",x+102.5f,h-52,15,DARK);
 }

 public void draw(Canvas c,float W,float H){
  if(!opened)return;
  c.drawColor(DARK);
  int accent=ACCENT[period];
  panel(c,18,13,4,28,accent);
  left(c,"風景手冊",32,34,19,WHITE);
  left(c,total,148,33,13,MINT);
  float end=Math.min(W-134,408);
  line(c,246,28,end,28,4,0xff314358);
  if(collected>0)line(c,246,28,246+(end-246)*collected/32,28,4,MINT);
  panel(c,W-99,10,81,36,PANEL);
  center(c,detail<0?"關閉":"返回相簿",W-58.5f,33,13,WHITE);
  if(detail>=0){preview(c,W,H);return;}
  float pitch=(W-28)*.25f,row=(H-126)*.5f;
  for(int t=0;t<4;t++){
   float x=18+pitch*t;
   boolean on=t==period;
   panel(c,x,55,pitch-8,38,on?accent:PANEL);
   fill(on?DARK:ACCENT[t]);c.drawCircle(x+16,74,3.5f,p);
   left(c,Main.PERIODS_PHOTO[t],x+28,79,14,on?DARK:WHITE);
   text(c,progress[t],x+pitch-22,78,12,on?DARK:MUTED,Paint.Align.RIGHT);
  }
  for(int i=0;i<8;i++)card(c,i,18+(i%4)*pitch,102+(i/4)*row,pitch-8,row-8);
  center(c,"輕點明信片查看照片，或前往拍攝地點",W*.5f,H-11,12,MUTED);
 }

 public boolean back(){
  if(!opened||detail<0)return false;
  detail=-1;loadPage();return true;
 }
 public int tap(float x,float y,float W,float H){
  if(!opened)return -2;
  if(x>=W-99&&x<=W-18&&y>=8&&y<=48)return back()?-2:-1;
  if(detail>=0){
   if(x>=W-227&&x<=W-22&&y>=H-81&&y<=H-35)return period*8+detail;
   return -2;
  }
  float pitch=(W-28)*.25f,row=(H-126)*.5f;
  if(x<18||x>W-18||(x-18)%pitch>pitch-8)return -2;
  int col=(int)((x-18)/pitch);
  if(y>=55&&y<=93&&col!=period){
   period=col;loadPage();
  }else if(y>=102&&y<=H-32&&(y-102)%row<=row-8){
   detail=col+4*(int)((y-102)/row);loadPage();
  }
  return -2;
 }
}
