package tw.neondrive;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.MediaStore;
import android.view.MotionEvent;
import android.view.PixelCopy;
import android.view.SurfaceView;
import android.widget.Toast;
import java.io.IOException;
import java.io.OutputStream;
import java.util.Locale;

/** Photo controls are drawn on the HUD. Only the separate renderer surface is copied. */
public final class PhotoMode {
 public volatile float yaw=.72f,height=2.1f,zoom=1f;
 public volatile int look,exposure=2;
 public volatile boolean landscape;
 private final Runnable nextLight;
 private int period,waitingFor=-1;
 private long sentAt;
 private static final String[] LOOKS={"原色","暖片","霓虹","銀鹽"};
 private static final float[] CITY_ANGLES={.64f,.36f,.34f,1.55f};
 private static final String[] EV={"−1.0","−0.5","0.0","+0.5","+1.0"};
 private final Postcards album;
 private int slot=-1;
 private static final int PANEL=0xde081527,WHITE=0xfff4f9ff,CYAN=0xff72ffe1,GRAY=0xffb8cadc;
 private static final int VIEW=0,BACK=1,HIDE=2,RESET=3,MINUS=4,PLUS=5,SHUTTER=6,GRID=7,STYLE=8,LIGHT=9,PERIOD=10,FRAME=11;
 private final Activity host;
 private final SurfaceView surface;
 private final Handler ui=new Handler(Looper.getMainLooper());
 private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 private final Typeface font=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 private boolean hidden,grid,saving,dragged;
 private int pressed=-1;
 private float downX,downY,startYaw,startHeight,pinch,startZoom;
 private long flash;
 private String readout="",magnification="";
 private float oldYaw,oldHeight,oldZoom;

 public PhotoMode(Activity host,SurfaceView surface,Postcards album,Runnable nextLight){
  this.host=host;this.surface=surface;this.album=album;this.nextLight=nextLight;
 }
 private void reset(){yaw=.72f;height=2.1f;zoom=1f;look=0;exposure=2;landscape=false;}
 public void open(int site){
  slot=waitingFor=-1;reset();hidden=grid=dragged=false;pressed=-1;pinch=0;flash=0;
  landscape=site>=0;
  if(landscape&&site<CITY_ANGLES.length){yaw=CITY_ANGLES[site];height=1.44f;zoom=.89f;}
 }
 private static float clamp(float v,float lo,float hi){return Math.max(lo,Math.min(v,hi));}
 private void fill(int color){p.setColor(color);p.setStyle(Paint.Style.FILL);}
 private void panel(Canvas c,float x,float y,float w,float h,int color){
  fill(color);c.drawRoundRect(x,y,x+w,y+h,11,11,p);
 }
 private void text(Canvas c,String label,float x,float y,float size,int color){
  fill(color);p.setTypeface(font);p.setTextSize(size);p.setTextAlign(Paint.Align.CENTER);
  c.drawText(label,x,y,p);
 }
 private void key(Canvas c,int id,String name,float x,float y,float w){
  boolean active=(pressed==id&&!dragged)||(id==GRID&&grid);
  panel(c,x-w/2,y-20,w,40,active?CYAN:PANEL);
  text(c,name,x,y+4.5f,13,active?PANEL:WHITE);
 }
 public void draw(Canvas c,float W,float H,int scene,int time){
  slot=scene;period=time;
  if(waitingFor==time||SystemClock.elapsedRealtime()-sentAt>2000)waitingFor=-1;
  if(hidden)return;
  if(grid){
   fill(0x60ffffff);p.setStrokeWidth(.7f);
   for(int i=1;i<3;i++){
    c.drawLine(W*i/3,0,W*i/3,H,p);c.drawLine(0,H*i/3,W,H*i/3,p);
   }
  }
  if(oldYaw!=yaw||oldHeight!=height||readout.isEmpty()){
   oldYaw=yaw;oldHeight=height;
   int degrees=(Math.round((float)Math.toDegrees(yaw))%360+360)%360;
   readout=String.format(Locale.US,"%03d°   /   %.1f m",degrees,height);
  }
  if(oldZoom!=zoom){oldZoom=zoom;magnification=String.format(Locale.US,"%.2f×",zoom);}
  panel(c,16,16,201,40,PANEL);
  fill(CYAN);c.drawCircle(32,36,3,p);
  text(c,"拍照模式",73,41,14,WHITE);text(c,readout,160,41,12,CYAN);
  key(c,STYLE,"色調  "+LOOKS[look],274,36,99);
  key(c,PERIOD,waitingFor<0?"時段  "+Main.PERIODS_PHOTO[period]:"切換中",374,36,86);
  key(c,FRAME,landscape?"構圖  風景":"構圖  賞車",151,H-96,100);
  if(slot>=0){
   boolean done=album.has(slot);
   panel(c,16,62,201,27,PANEL);
   text(c,Main.SITES[slot%8]+"   /   "+Main.PERIODS_PHOTO[slot/8]+"   ·   "+(done?"已收藏":"待拍攝"),116,80,11,done?CYAN:0xffffcd80);
  }
  key(c,GRID,"格線",W-226,36,61);key(c,HIDE,"隱藏介面",W-141,36,90);key(c,BACK,"返回",W-52,36,70);
  float y=H-47;
  key(c,RESET,"重設",54,y,76);
  key(c,LIGHT,"曝光  "+EV[exposure],151,y,100);
  panel(c,W/2-91,y-21,182,42,PANEL);
  text(c,"－",W/2-67,y+7,21,pressed==MINUS?CYAN:WHITE);
  text(c,magnification,W/2,y+6,16,CYAN);
  text(c,"＋",W/2+67,y+7,21,pressed==PLUS?CYAN:WHITE);
  panel(c,W/2-131,H-24,262,21,PANEL);
  text(c,"左右旋轉   ·   上下升降   ·   雙指縮放",W/2,H-10,11,GRAY);
  float sx=W-65,sy=H-70;
  fill(PANEL);c.drawCircle(sx,sy,44,p);
  p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2.5f);p.setColor(CYAN);c.drawCircle(sx,sy,38,p);
  fill(saving||waitingFor>=0?GRAY:pressed==SHUTTER?CYAN:WHITE);c.drawCircle(sx,sy,31,p);
  text(c,saving?"儲存中":waitingFor>=0?"換光中":"拍照",sx,sy+5,14,PANEL);
  long left=flash-SystemClock.elapsedRealtime();
  if(left>0)c.drawColor(((int)Math.min(90,left*90/180)<<24)|0xffffff);
 }
 private int hit(float x,float y,float W,float H){
  if(hidden)return VIEW;
  if(Math.abs(y-36)<=24){
   if(Math.abs(x-274)<=51)return STYLE;
   if(Math.abs(x-374)<=45)return PERIOD;
   if(Math.abs(x-W+52)<=38)return BACK;
   if(Math.abs(x-W+141)<=47)return HIDE;
   if(Math.abs(x-W+226)<=35)return GRID;
  }
  if(Math.hypot(x-W+65,y-H+70)<=44)return SHUTTER;
  if(Math.abs(y-H+96)<=23&&Math.abs(x-151)<=52)return FRAME;
  if(Math.abs(y-H+47)<=25){
   if(Math.abs(x-54)<=41)return RESET;
   if(Math.abs(x-151)<=52)return LIGHT;
   if(Math.abs(x-W/2+67)<=25)return MINUS;
   if(Math.abs(x-W/2-67)<=25)return PLUS;
  }
  return VIEW;
 }
 private static float span(MotionEvent ev){
  return (float)Math.hypot(ev.getX(1)-ev.getX(0),ev.getY(1)-ev.getY(0));
 }
 public boolean touch(MotionEvent ev,float x,float y,float W,float H){
  switch(ev.getActionMasked()){
   case MotionEvent.ACTION_DOWN:
    downX=x;downY=y;startYaw=yaw;startHeight=height;pinch=0;dragged=false;
    pressed=hit(x,y,W,H);break;
   case MotionEvent.ACTION_POINTER_DOWN:
    dragged=true;pressed=VIEW;pinch=span(ev);startZoom=zoom;break;
   case MotionEvent.ACTION_MOVE:
    if(ev.getPointerCount()>1){
     if(pinch>1)zoom=clamp(startZoom*span(ev)/pinch,.72f,1.22f);
     break;
    }
    float dx=x-downX,dy=y-downY;
    if(dx*dx+dy*dy>16)dragged=true;
    if(pressed==VIEW&&dragged){
     yaw=(float)Math.IEEEremainder(startYaw+dx*2*Math.PI/W,2*Math.PI);
     height=clamp(startHeight-3.2f*dy/H,1.2f,3.6f);
    }
    break;
   case MotionEvent.ACTION_POINTER_UP:
   case MotionEvent.ACTION_CANCEL:
    pressed=-1;dragged=true;pinch=0;break;
   case MotionEvent.ACTION_UP:
    int action=pressed;pressed=-1;
    if(dragged||action!=hit(x,y,W,H)||Math.hypot(x-downX,y-downY)>8)break;
    if(hidden){hidden=false;break;}
    switch(action){
     case BACK:return true;
     case HIDE:hidden=true;note("輕點畫面可恢復拍照介面");break;
     case GRID:grid=!grid;break;
     case RESET:reset();break;
     case STYLE:look=(look+1)%LOOKS.length;break;
     case LIGHT:exposure=(exposure+1)%EV.length;break;
     case FRAME:landscape=!landscape;break;
     case PERIOD:
      if(waitingFor<0&&!saving){
       waitingFor=(period+1)%Main.PERIODS_PHOTO.length;sentAt=SystemClock.elapsedRealtime();nextLight.run();
      }
      break;
     case MINUS:zoom=clamp(zoom-.1f,.72f,1.22f);break;
     case PLUS:zoom=clamp(zoom+.1f,.72f,1.22f);break;
     case SHUTTER:if(!saving&&waitingFor<0)capture();break;
    }
    break;
  }
  return false;
 }
 private void note(String text){
  if(!host.isFinishing()&&!host.isDestroyed())Toast.makeText(host,text,Toast.LENGTH_SHORT).show();
 }
 private void capture(){
  Rect frame=surface.getHolder().getSurfaceFrame();
  if(!surface.getHolder().getSurface().isValid()||frame==null||frame.isEmpty()){
   note("畫面還沒準備好，請稍後重試");return;
  }
  final Bitmap image;
  try{image=Bitmap.createBitmap(frame.width(),frame.height(),Bitmap.Config.ARGB_8888);}
  catch(RuntimeException|OutOfMemoryError e){note("影像記憶體不足，無法拍照");return;}
  // Freeze the stamp at shutter time. The player may leave while the PNG is written.
  final int stamp=slot;
  saving=true;
  try{
   PixelCopy.request(surface,image,result->{
    if(result!=PixelCopy.SUCCESS){
     image.recycle();saving=false;note("無法擷取畫面，請再試一次");return;
    }
    flash=SystemClock.elapsedRealtime()+180;
    new Thread(()->{
     Uri saved=publish(host.getContentResolver(),image);
     image.recycle();
     ui.post(()->{
      saving=false;
      if(saved==null){note("儲存失敗，請確認可用空間");return;}
      if(stamp<0){note("照片已存至 Pictures/NeonDrive");return;}
      boolean previous=album.has(stamp);
      album.record(stamp,saved.toString());
      android.util.Log.i("NeonDrive","Photo saved stamp="+stamp+" collected="+album.count());
      note((previous?"已更新  ":"已收藏  ")+Main.SITES[stamp%8]+" · "+Main.PERIODS_PHOTO[stamp/8]+"    "+album.count()+" / 32");
     });
    },"Neon.SavePhoto").start();
   },ui);
  }catch(RuntimeException e){image.recycle();saving=false;note("畫面已切換，請重新拍照");}
 }
 // File work only. No Android view or camera state is touched on the encoder thread.
 private static Uri publish(ContentResolver resolver,Bitmap image){
  Uri uri=null;boolean done=false;
  try{
   ContentValues values=new ContentValues();
   values.put(MediaStore.Images.Media.DISPLAY_NAME,"NeonDrive_"+System.currentTimeMillis()+".png");
   values.put(MediaStore.Images.Media.MIME_TYPE,"image/png");
   values.put(MediaStore.Images.Media.RELATIVE_PATH,Environment.DIRECTORY_PICTURES+"/NeonDrive");
   values.put(MediaStore.Images.Media.IS_PENDING,1);
   uri=resolver.insert(MediaStore.Images.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY),values);
   if(uri==null)return null;
   try(OutputStream out=resolver.openOutputStream(uri,"w")){
    if(out==null||!image.compress(Bitmap.CompressFormat.PNG,100,out))return null;
   }
   values.clear();values.put(MediaStore.Images.Media.IS_PENDING,0);
   done=resolver.update(uri,values,null,null)>0;
   return done?uri:null;
  }catch(IOException|RuntimeException|OutOfMemoryError e){return null;}
  finally{
   if(!done&&uri!=null)try{resolver.delete(uri,null,null);}catch(RuntimeException ignored){}
  }
 }
}
