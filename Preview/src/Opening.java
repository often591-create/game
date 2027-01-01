package tw.neondrive;

import android.graphics.*;

// The opening: a night drive towards the city that plays while the shaders are
// compiled and the map is read. It ends when both are done, never before its
// title has been seen and never later than its patience lasts.
final class Opening {
 static final float SHOWN=4.0f,FILM=11.5f,PATIENCE=26f,LEAVE=.7f; // FILM: the length of opening.mp4, seen to its end once.
 private final Paint fill=new Paint(Paint.ANTI_ALIAS_FLAG),line=new Paint(Paint.ANTI_ALIAS_FLAG),letters=new Paint(Paint.ANTI_ALIAS_FLAG);
 private final Path path=new Path();private final Matrix move=new Matrix();
 private final float[] houseX=new float[64],houseW=new float[64],houseH=new float[64];private final int[] lights=new int[64];
 private final float[] dust=new float[60];
 private LinearGradient sky,ground,shine,dim,foot,face;private RadialGradient glow,lamp;private float madeW,madeH;
 private long began,previous;private float leaving=-1,shown,time,rolling=-1; // rolling: when the film began.
 boolean over;

 Opening(){
  int r=20461;
  for(int i=0;i<houseX.length;i++){
   r=r*1103515245+12345;float a=(r>>>16&1023)/1023f;r=r*1103515245+12345;float b=(r>>>16&1023)/1023f;
   houseX[i]=i;houseW[i]=.55f+.45f*a;houseH[i]=.25f+.75f*b*b;r=r*1103515245+12345;lights[i]=r;
  }
  for(int i=0;i<dust.length;i++){r=r*1103515245+12345;dust[i]=(r>>>16&1023)/1023f;}
  letters.setTextAlign(Paint.Align.CENTER);line.setStyle(Paint.Style.STROKE);line.setStrokeCap(Paint.Cap.ROUND);
 }
 // done: how much is loaded, 0 to 1. ready: a frame of the game is on screen.
 void tick(long nanos,float done,boolean ready,boolean tapped,boolean failed){
  if(began==0){began=previous=nanos;}
  float step=Math.min(.05f,(nanos-previous)*1e-9f);previous=nanos;time=(nanos-began)*1e-9f;
  // The bar never jumps and never goes back.
  shown+=(Math.max(shown,done)-shown)*Math.min(1,step*6);
  boolean all=ready&&done>=.999f;
  if(leaving<0&&(failed||ready&&(all&&(rolling<0?time>SHOWN:time-rolling>FILM)||tapped&&time>.8f||time>PATIENCE)))leaving=0;
  if(leaving>=0){leaving+=step/LEAVE;if(leaving>=1)over=true;}
 }
 boolean leaves(){return leaving>=0;}
 float gone(){return leaving<0?0:ease(leaving);}
 private static float ease(float t){t=Math.max(0,Math.min(1,t));return t*t*(3-2*t);}
 private void make(float w,float h){
  if(madeW==w&&madeH==h)return;madeW=w;madeH=h;float horizon=h*.56f;
  dim=new LinearGradient(0,0,0,h*.52f,new int[]{0xb0030610,0x70030610,0x00030610},new float[]{0,.55f,1},Shader.TileMode.CLAMP);
  foot=new LinearGradient(0,h*.78f,0,h,0x00030610,0xc0030610,Shader.TileMode.CLAMP);
  face=new LinearGradient(0,h*.14f,0,h*.325f,new int[]{0xffffffff,0xffffffff,0xffffc79a},new float[]{0,.55f,1},Shader.TileMode.CLAMP);
  sky=new LinearGradient(0,0,0,horizon,new int[]{0xff03060e,0xff0a1730,0xff2a2350,0xff7a3a58},new float[]{0,.55f,.86f,1},Shader.TileMode.CLAMP);
  ground=new LinearGradient(0,horizon,0,h,new int[]{0xff1c1a30,0xff0a0e18,0xff04060b},new float[]{0,.35f,1},Shader.TileMode.CLAMP);
  shine=new LinearGradient(-90,0,90,0,new int[]{0x00ffffff,0xffffffff,0x00ffffff},null,Shader.TileMode.CLAMP);
  glow=new RadialGradient(0,0,1,new int[]{0xb0ff8a5c,0x40ff5a7a,0x00ff5a7a},new float[]{0,.4f,1},Shader.TileMode.CLAMP);
  lamp=new RadialGradient(0,0,1,new int[]{0xffffffff,0x90ff3448,0x00ff2038},new float[]{0,.25f,1},Shader.TileMode.CLAMP);
 }
 private void ball(Canvas c,RadialGradient g,float x,float y,float rx,float ry,int alpha){
  if(alpha<=0)return;c.save();c.translate(x,y);c.scale(rx,ry);fill.setShader(g);fill.setAlpha(alpha);c.drawCircle(0,0,1,fill);fill.setShader(null);fill.setAlpha(255);c.restore();
 }
 private void box(Canvas c,float x,float y,float w,float h,int color){fill.setColor(color);c.drawRect(x,y,x+w,y+h,fill);}
 // The covered area in its own units, from (0,0) to (w,h).
 // film: 0 there is none and the picture is drawn here, 1 it is about to begin,
 // 2 it runs underneath and only the letters are added.
 void draw(Canvas c,float w,float h,Typeface heavy,Typeface plain,int film){
  make(w,h);
  if(film==1&&time<1.5f&&leaving<0){c.drawColor(0xff03060c);return;}
  if(film==2){over(c,w,h,heavy,plain);return;}
  float out=leaving<0?0:ease(leaving),horizon=h*.56f,mid=w/2,enter=ease(time/1.1f);
  int layer=0;if(out>0)layer=c.saveLayerAlpha(0,0,w,h,(int)(255*(1-out)));
  c.save();float zoom=1+.05f*Math.min(1,time/6)+.55f*out*out;c.scale(zoom,zoom,mid,horizon);
  fill.setShader(sky);c.drawRect(-w*.2f,-h*.2f,w*1.2f,horizon+1,fill);fill.setShader(null);
  for(int i=0;i<dust.length;i+=2){fill.setColor(0xffcfe0ff);fill.setAlpha((int)(120*(.4f+.6f*Math.abs(Math.sin(time*(.7f+dust[i])+i)))*(1-dust[i+1]*.8f)));c.drawCircle(w*dust[i],horizon*.80f*dust[i+1],.7f,fill);}
  fill.setAlpha(255);ball(c,glow,mid,horizon,w*.42f,h*.30f,(int)(235*enter));
  // Three rows of towers; the nearer ones drift faster to the sides.
  for(int row=0;row<3;row++){
   float unit=w*(.034f+.013f*row),tall=h*(.20f+.07f*row)*(.35f+.65f*ease((time-.12f*row)/.9f)),spread=1+time*(.006f+.009f*row);
   int body=row==0?0xff251f42:row==1?0xff141a33:0xff090e1c;
   for(int i=0;i<30;i++){
    int k=(i*7+row*19)%64;float x=mid+((i-15+.35f*(k%5)*.2f)*unit*1.18f)*spread,ww=unit*houseW[k],near=Math.min(1,Math.abs(x-mid)/(w*.5f)),hh=tall*houseH[k]*(row==2?.25f+1.15f*near:.62f+.5f*(1-near));
    if(row==2&&Math.abs(x+ww/2-mid)<w*.10f||x>w*1.1f||x+ww<-w*.1f)continue;
    box(c,x,horizon-hh,ww,hh+1,body);
    // Windows come on one after another.
    float pitch=3.6f+1.1f*row;int bits=lights[k];
    for(float y=horizon-hh+3;y<horizon-4;y+=pitch)for(float u=x+2;u<x+ww-2.4f;u+=pitch*.9f){
     bits=bits*1103515245+12345;int v=bits>>>16&255;
     if(v<74&&time>.35f+v*.017f){fill.setColor(v%5==0?0xffbfe0ff:0xffffc67a);fill.setAlpha(row==0?120:row==1?175:225);c.drawRect(u,y,u+1.5f+.25f*row,y+1.5f+.3f*row,fill);}
    }
    fill.setAlpha(255);
    if(hh>tall*.82f&&Math.sin(time*3+i)>.2f){fill.setColor(0xffff4a4a);c.drawCircle(x+ww/2,horizon-hh-1,1.1f,fill);}
   }
  }
  fill.setShader(ground);c.drawRect(-w*.2f,horizon,w*1.2f,h*1.2f,fill);fill.setShader(null);
  // The road runs under the eye faster and faster.
  float run=time*1.5f+.22f*time*time,deep=h-horizon;
  path.rewind();path.moveTo(mid-w*.010f,horizon);path.lineTo(mid+w*.010f,horizon);path.lineTo(mid+w*.62f,h*1.02f);path.lineTo(mid-w*.62f,h*1.02f);path.close();fill.setColor(0xff0c1019);c.drawPath(path,fill);
  for(int side=-1;side<=1;side+=2){
   for(int pass=0;pass<3;pass++){line.setColor(side<0?0xff42f5e6:0xffff4f9a);line.setAlpha(pass==0?36:pass==1?90:255);line.setStrokeWidth(pass==0?11:pass==1?5:1.6f);c.drawLine(mid+side*w*.010f,horizon,mid+side*w*.60f*1.02f,h*1.02f,line);}
   // Lamps along both sides.
   for(int i=0;i<9;i++){float z=i+1-(run*.9f%1),s=1/z;if(z<.45f)continue;float x=mid+side*w*.68f*s*.62f,y=horizon+deep*s*.62f,up=h*.40f*s;
    line.setColor(0xff2a3246);line.setAlpha(255);line.setStrokeWidth(Math.max(.6f,2.6f*s));c.drawLine(x,y,x,y-up,line);c.drawLine(x,y-up,x-side*up*.22f,y-up*1.03f,line);
    ball(c,glow,x-side*up*.22f,y-up*1.02f,Math.max(2,20*s),Math.max(2,15*s),(int)(255*Math.min(1,s*1.6f)));}
  }
  for(int lane=-1;lane<=1;lane+=2)for(int i=0;i<14;i++){
   float z0=(i+1-(run*1.7f%1))*.62f,z1=z0+.26f;if(z0<.30f)continue;float s0=.42f/z0,s1=.42f/z1;
   path.rewind();float a=w*.20f*lane,t=w*.0065f;path.moveTo(mid+(a-t)*s0,horizon+deep*s0);path.lineTo(mid+(a+t)*s0,horizon+deep*s0);path.lineTo(mid+(a+t)*s1,horizon+deep*s1);path.lineTo(mid+(a-t)*s1,horizon+deep*s1);path.close();
   fill.setColor(0xffdfe8f5);fill.setAlpha((int)(215*Math.min(1,s0*1.8f)));c.drawPath(path,fill);
  }
  fill.setAlpha(255);
  // The car pulls away in front, then opens its wings and lifts off at the end.
  float go=ease((time-.2f)/1.3f),wing=ease((shown-.55f)/.35f),rise=ease((shown-.80f)/.20f)*.5f+out,size=h*.0024f*(1.55f-.55f*go)*(1-.45f*out),cx=mid+w*.012f*(float)Math.sin(time*.9f),cy=h*(.99f-.13f*go)-h*.13f*rise-(h*.10f*out)+.5f*(float)Math.sin(time*23)*(1-Math.min(1,rise*3));
  ball(c,lamp,cx,h*(.99f-.13f*go)+6*size,64*size,7*size,(int)(120*(1-.7f*Math.min(1,rise))));
  c.save();c.translate(cx,cy);c.rotate(1.6f*(float)Math.sin(time*.9f+.6f));c.scale(size,size);car(c,wing,rise);c.restore();
  // Streaks of speed.
  for(int i=0;i<16;i++){float t=(dust[i*3]+time*(.35f+.3f*dust[i*3+1])+.1f*time*time)%1,ang=(dust[i*3+2]*2-1)*1.25f,r0=t*t*w*.75f,r1=r0*1.10f+3,sx=(float)Math.sin(ang)*(i%2==0?1:-1),sy=.05f+.30f*(float)Math.cos(ang);
   line.setColor(0xffb8d8ff);line.setAlpha((int)(110*t*enter));line.setStrokeWidth(.5f+1.2f*t);c.drawLine(mid+sx*r0,horizon+sy*r0,mid+sx*r1,horizon+sy*r1,line);}
  c.restore();
  title(c,w,h,heavy,plain,out);
  if(out>0)c.restoreToCount(layer);
 }
 // Over the film: two black bars like in a cinema, a word with every scene, and
 // the name of the game large in the middle once the last scene has begun.
 private static final float[] SCENE={0,2.85f,4.90f,7.15f};
 private static final String[] WORD={"陸","空","海"},SAID={"600 km/h","展翼離地","超空泡 400 km/h"};
 private void over(Canvas c,float w,float h,Typeface heavy,Typeface plain){
  if(rolling<0)rolling=time;
  float t=time-rolling,out=gone();int layer=0;if(out>0)layer=c.saveLayerAlpha(0,0,w,h,(int)(255*(1-out)));
  // It comes up out of the dark.
  float dark=1-ease(t/.9f);if(dark>0){fill.setColor(0xff000000);fill.setAlpha((int)(255*dark));c.drawRect(0,0,w,h,fill);fill.setAlpha(255);}
  float bar=h*.085f*ease(t/1.1f);fill.setColor(0xff000000);c.drawRect(0,0,w,bar,fill);c.drawRect(0,h-bar,w,h,fill);
  float round=t%FILM,left=w*.060f,base=h*.845f;
  for(int i=0;i<3;i++){
   float u=round-SCENE[i]-.30f,long_=SCENE[i+1]-SCENE[i]-.55f;if(u<0||u>long_)continue;
   float a=ease(u/.35f)*ease((long_-u)/.35f),slide=(1-ease(u/.6f))*h*.05f;
   fill.setColor(0xffff6a2a);fill.setAlpha((int)(255*a));c.drawRect(left,base-h*.085f,left+h*.007f,base+h*.004f,fill);fill.setAlpha(255);
   letters.setStyle(Paint.Style.FILL);letters.setTextAlign(Paint.Align.LEFT);letters.setTypeface(heavy);letters.setColor(0xffffffff);letters.setAlpha((int)(255*a));letters.setTextSize(h*.088f);letters.setLetterSpacing(0);
   letters.setShadowLayer(h*.012f,0,h*.003f,0xa0000000);c.drawText(WORD[i],left+h*.030f+slide,base-h*.008f,letters);
   float wide=letters.measureText(WORD[i]);letters.setTypeface(plain);letters.setTextSize(h*.034f);letters.setAlpha((int)(210*a));c.drawText(SAID[i],left+h*.055f+wide+slide*1.5f,base-h*.008f,letters);letters.clearShadowLayer();
  }
  letters.setTextAlign(Paint.Align.CENTER);
  float u=t>FILM?9:round-SCENE[3]-.55f;
  if(u>0){
   // Broad letters that close up as they arrive, with an edge of warm light below.
   float a=ease(u/.8f),size=h*.190f,gap=size*(1.30f-.16f*ease(u/1.8f)),y=h*.310f,mid=w/2;String name="夜弦飛馳";
   fill.setShader(dim);fill.setAlpha((int)(255*a));c.drawRect(0,bar,w,h*.52f,fill);fill.setShader(null);fill.setAlpha(255);
   letters.setTypeface(heavy);letters.setStyle(Paint.Style.FILL);letters.setTextSize(size);letters.setLetterSpacing(0);letters.setColor(0xffffffff);
   for(int i=0;i<4;i++){
    float b=ease((u-.12f*i)/.7f);if(b<=0)continue;String one=name.substring(i,i+1);float x=mid+(i-1.5f)*gap;
    letters.setShader(null);letters.setColor(0xffffffff);letters.setAlpha((int)(255*b));letters.setShadowLayer(h*.030f,0,0,0x90ff7a30);c.drawText(one,x,y+(1-b)*h*.03f,letters);letters.clearShadowLayer();
    letters.setShader(face);letters.setAlpha((int)(255*b));c.drawText(one,x,y+(1-b)*h*.03f,letters);letters.setShader(null);
   }
   float pass=(u-1.1f)/.9f;
   if(pass>0&&pass<1){move.setTranslate(mid-gap*2.6f+gap*5.2f*pass,0);shine.setLocalMatrix(move);letters.setShader(shine);letters.setAlpha(255);for(int i=0;i<4;i++)c.drawText(name.substring(i,i+1),mid+(i-1.5f)*gap,y,letters);letters.setShader(null);}
   float in=ease((u-.7f)/.7f),half=gap*1.95f*in;fill.setColor(0xffff6a2a);fill.setAlpha((int)(230*in));c.drawRect(mid-half,y+h*.052f,mid+half,y+h*.0555f,fill);fill.setAlpha(255);
  }
  // How far loading is: a hair line in the lower bar.
  float on=ease((t-.6f)/.6f),by=h-bar*.5f;fill.setColor(0xffffffff);fill.setAlpha((int)(40*on));c.drawRect(w*.060f,by,w*.940f,by+Math.max(1,h*.003f),fill);
  fill.setColor(0xffff6a2a);fill.setAlpha((int)(255*on));c.drawRect(w*.060f,by,w*(.060f+.880f*Math.max(.004f,shown)),by+Math.max(1,h*.003f),fill);fill.setAlpha(255);
  if(shown>.999f){letters.setTextAlign(Paint.Align.RIGHT);letters.setTypeface(plain);letters.setTextSize(h*.027f);letters.setColor(0xffdfe6ee);letters.setAlpha((int)(190*on));c.drawText("點一下進入",w*.940f,by-h*.016f+0,letters);letters.setTextAlign(Paint.Align.CENTER);}
  if(out>0)c.restoreToCount(layer);
 }
 // Seen from behind, 100 units wide.
 private void car(Canvas c,float wing,float rise){
  for(int side=-1;side<=1;side+=2)if(wing>.01f){
   float r=44+62*wing;path.rewind();path.moveTo(side*40,-20);path.lineTo(side*r,-27-5*wing);path.lineTo(side*(r+4),-36-6*wing);path.lineTo(side*(r+1),-24-4*wing);path.lineTo(side*40,-13);path.close();fill.setColor(0xffd93a2b);c.drawPath(path,fill);
   path.rewind();path.moveTo(side*40,-15);path.lineTo(side*(r+1),-25-4*wing);path.lineTo(side*(r+1),-23-4*wing);path.lineTo(side*40,-11);path.close();fill.setColor(0xff14181f);c.drawPath(path,fill);
   ball(c,lamp,side*(r+2),-32-5*wing,7,7,(int)(230*wing*(.6f+.4f*Math.sin(time*9))));
  }
  float drop=1-Math.min(1,rise*2.2f);
  for(int side=-1;side<=1;side+=2){fill.setColor(0xff07090d);c.drawRoundRect(side*34-9,-16,side*34+9,-16+20*drop+4,4,4,fill);}
  path.rewind();path.moveTo(-30,-36);path.lineTo(-22,-52);path.quadTo(0,-56,22,-52);path.lineTo(30,-36);path.close();fill.setColor(0xffa8281e);c.drawPath(path,fill);
  path.rewind();path.moveTo(-26,-37);path.lineTo(-19.5f,-50);path.quadTo(0,-53.5f,19.5f,-50);path.lineTo(26,-37);path.close();fill.setColor(0xff0b1524);c.drawPath(path,fill);
  path.rewind();path.moveTo(-46,-10);path.quadTo(-49,-30,-38,-35);path.quadTo(0,-40,38,-35);path.quadTo(49,-30,46,-10);path.quadTo(0,-4,-46,-10);path.close();fill.setColor(0xffe04330);c.drawPath(path,fill);
  path.rewind();path.moveTo(-43,-25);path.quadTo(0,-29,43,-25);path.lineTo(42,-13);path.quadTo(0,-8,-42,-13);path.close();fill.setColor(0xff10141b);c.drawPath(path,fill);
  fill.setColor(0xff0c0f14);c.drawRoundRect(-44,-43,44,-39.5f,1.5f,1.5f,fill);c.drawRect(-31,-41,-28.5f,-34,fill);c.drawRect(28.5f,-41,31,-34,fill);
  for(int pass=0;pass<2;pass++){line.setColor(pass==0?0x70ff2440:0xffff5a70);line.setStrokeWidth(pass==0?6:1.8f);path.rewind();path.moveTo(-41,-22);path.quadTo(0,-26,41,-22);c.drawPath(path,line);}
  for(int side=-1;side<=1;side+=2){ball(c,lamp,side*33,-20,17,9,240);
   float fire=Math.min(1,.35f+wing);ball(c,glow,side*16,-9,5+3*fire,5+3*fire,255);
   if(rise>.01f){fill.setColor(0xff7fd4ff);path.rewind();float l=(20+16*rise)*(1+.12f*(float)Math.sin(time*57+side));path.moveTo(side*16-4,-9);path.quadTo(side*16,-9+l*1.5f,side*16+4,-9);path.close();fill.setAlpha(170);c.drawPath(path,fill);fill.setColor(0xffffffff);path.rewind();path.moveTo(side*16-1.8f,-9);path.quadTo(side*16,-9+l*.8f,side*16+1.8f,-9);path.close();c.drawPath(path,fill);fill.setAlpha(255);}}
  fill.setColor(0xffe9e2c8);c.drawRoundRect(-9,-19,9,-14,1,1,fill);
 }
 private void title(Canvas c,float w,float h,Typeface heavy,Typeface plain,float out){
  String name="夜弦飛馳";float mid=w/2,y=h*.265f-10*out,size=h*.135f,gap=size*1.16f;
  letters.setTypeface(plain);
  for(int i=0;i<4;i++){
   // Tubes of neon: each flickers twice before it stays on.
   float t=time-.30f-.16f*i;if(t<=0)continue;float on=t<.07f?1:t<.12f?.15f:t<.17f?.8f:t<.24f?.1f:1;float x=mid+(i-1.5f)*gap;String s=name.substring(i,i+1);
   letters.setTextSize(size);letters.setStyle(Paint.Style.STROKE);letters.setStrokeJoin(Paint.Join.ROUND);
   letters.setColor(i<2?0xff2ff0e0:0xffff4f9a);
   letters.setAlpha((int)(26*on));letters.setStrokeWidth(size*.20f);c.drawText(s,x,y,letters);
   letters.setAlpha((int)(60*on));letters.setStrokeWidth(size*.10f);c.drawText(s,x,y,letters);
   letters.setAlpha((int)(150*on));letters.setStrokeWidth(size*.040f);c.drawText(s,x,y,letters);
   letters.setStyle(Paint.Style.FILL);letters.setColor(0xfff4fbff);letters.setAlpha((int)(255*(.25f+.75f*on)));c.drawText(s,x,y,letters);
  }
  // A light passes over the letters once they are all lit.
  float pass=(time-1.25f)/.8f;
  if(pass>0&&pass<1){move.setTranslate(mid-gap*2.4f+gap*4.8f*pass,0);shine.setLocalMatrix(move);letters.setStyle(Paint.Style.FILL);letters.setShader(shine);letters.setAlpha(255);letters.setTextSize(size);for(int i=0;i<4;i++)c.drawText(name.substring(i,i+1),mid+(i-1.5f)*gap,y,letters);letters.setShader(null);}
  float in=ease((time-1.0f)/.6f);letters.setStyle(Paint.Style.FILL);letters.setTypeface(heavy);letters.setTextSize(h*.038f);letters.setLetterSpacing(.62f-.20f*in);letters.setColor(0xffcfe3f2);letters.setAlpha((int)(235*in));c.drawText("NEON DRIVE",mid+h*.006f,y+h*.075f,letters);letters.setLetterSpacing(0);
  // What is being done, and how far it is.
  float bar=ease((time-.5f)/.5f),half=w*.17f,by=h*.945f;
  fill.setColor(0xffffffff);fill.setAlpha((int)(38*bar));c.drawRoundRect(mid-half,by,mid+half,by+2.4f,1.2f,1.2f,fill);
  fill.setColor(0xff42f5e6);fill.setAlpha((int)(255*bar));c.drawRoundRect(mid-half,by,mid-half+2*half*Math.max(.01f,shown),by+2.4f,1.2f,1.2f,fill);fill.setAlpha(255);
  letters.setTypeface(plain);letters.setTextSize(h*.029f);letters.setColor(0xffb9c9da);letters.setAlpha((int)(230*bar));
  c.drawText((shown<.30f?"準備光線追蹤":shown<.60f?"編譯光影":shown<.97f?"載入城市街區":"準備出發")+"   "+Math.round(shown*100)+"%",mid,by-h*.020f,letters);
 }
}
