package tw.neondrive;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;
import java.util.Locale;

// Shared drawing for the event board, the workshop and the race display.
class Board {
 static final int INK=0xf6071120,CARD=0xff13263b,PICK=0xff1f4153,LINE=0xff24384e,WHITE=0xfff4f9ff,MUTED=0xffa9bdd1,MINT=0xff72ffe1,GOLD=0xffffc481,ROSE=0xffff5d7d,DARK=0xff081423,GLASS=0xd2091525;
 static final int[] MEDAL={0xff33475c,0xffd08a52,0xffcfdbe6,0xffffd24a};
 final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 final Path path=new Path();
 final Typeface heavy=Typeface.create("sans-serif",Typeface.BOLD),plain=Typeface.create("sans-serif-medium",Typeface.NORMAL);
 static final Paint.Align L=Paint.Align.LEFT,M=Paint.Align.CENTER,R=Paint.Align.RIGHT;
 void box(Canvas c,float x,float y,float w,float h,int color,float r){p.setStyle(Paint.Style.FILL);p.setColor(color);c.drawRoundRect(x,y,x+w,y+h,r,r,p);}
 void frame(Canvas c,float x,float y,float w,float h,int color,float r,float t){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(t);p.setColor(color);c.drawRoundRect(x,y,x+w,y+h,r,r,p);}
 void word(Canvas c,String t,float x,float y,float size,int color,boolean bold,Paint.Align a){
  p.setStyle(Paint.Style.FILL);p.setTypeface(bold?heavy:plain);p.setTextSize(size);p.setTextAlign(a);p.setColor(color);c.drawText(t,x,y,p);
 }
 void button(Canvas c,String t,float x,float y,float w,float h,int fill,int ink){box(c,x,y,w,h,fill,9);word(c,t,x+w/2,y+h/2+5,14,ink,true,M);}
 void line(Canvas c,float x,float y,float u,float v,float t,int color){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(t);p.setColor(color);c.drawLine(x,y,u,v,p);}
 void medal(Canvas c,float x,float y,float r,int m){
  p.setStyle(Paint.Style.FILL);p.setColor(MEDAL[m]);c.drawCircle(x,y,r,p);
  if(m>0){p.setColor(0x44ffffff);c.drawCircle(x-r*.22f,y-r*.26f,r*.5f,p);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(r*.13f);p.setColor(0x55000000);c.drawCircle(x,y,r*.74f,p);}
 }
 static String cash(long v){return "$"+String.format(Locale.US,"%,d",v);}
 static String time(float s){int t=Math.max(0,Math.round(s*10));return t/600+":"+(t/10%60<10?"0":"")+t/10%60+"."+t%10;}
 static boolean in(float x,float y,float a,float b,float w,float h){return x>=a&&x<=a+w&&y>=b&&y<=b+h;}
}
