package tw.neondrive;
import android.graphics.Canvas;
import android.graphics.Paint;

// The workshop: parts on the left, colours on the right, the car between.
final class Tuning extends Board {
 static final String[] PART={"引擎","輪胎","煞車","懸吊"};
 private static final String[] SAYS={"加速更猛，極速更高","抓地更強，過彎更快","煞得更短","方向反應更快"};
 private static final String[] UNIT={"動力 +17%  極速 +6%","抓地 +10%","煞車 +20%","反應 +20%"};
 boolean open;String note="";long noteEnd;
 final Wallet wallet;
 Tuning(Wallet w){wallet=w;}
 void draw(Canvas c,float W,float H,int car,long clock){
  float lw=226,rw=206,top=62,h=H-top-14;
  box(c,0,0,W,52,INK,0);
  word(c,"改裝",20,34,20,WHITE,true,L);word(c,Garage.NAME[car],70,33,13,MUTED,true,L);
  word(c,cash(wallet.money),W-104,34,17,GOLD,true,R);button(c,"完成",W-88,10,72,32,MINT,DARK);
  box(c,12,top,lw,h,GLASS,14);
  float step=(h-10)/4;
  for(int i=0;i<4;i++){
   float y=top+8+i*step;int level=wallet.parts[car][i],cost=wallet.price(car,i);boolean can=cost>0&&wallet.money>=cost;
   word(c,PART[i],26,y+19,15,WHITE,true,L);word(c,SAYS[i],26,y+35,10.5f,MUTED,false,L);
   for(int k=0;k<3;k++)box(c,26+k*26,y+43,22,5,k<level?MINT:0xff35495f,2.5f);
   word(c,UNIT[i]+" / 級",26,y+61,9.5f,MUTED,false,L);
   box(c,150,y+10,76,38,cost==0?LINE:can?0xff3a3423:CARD,9);if(can)frame(c,150,y+10,76,38,GOLD,9,1.2f);
   word(c,cost==0?"已滿級":cash(cost),188,y+34,cost==0?12:14,cost==0?MUTED:can?GOLD:0xff7f95ab,true,M);
   if(i<3)line(c,24,y+step-5,lw,y+step-5,1,0x55ffffff&0x33ffffff);
  }
  float x=W-rw-12;box(c,x,top,rw,h,GLASS,14);
  word(c,"車漆",x+16,top+24,14,WHITE,true,L);word(c,Wallet.PAINT_NAME[wallet.paint[car]],x+rw-16,top+24,11.5f,MUTED,false,R);
  for(int i=0;i<Wallet.PAINT.length;i++)swatch(c,x+27+i%7*25.4f,top+46+i/7*29,i==0?0:0xff000000|Wallet.PAINT[i],wallet.paint[car]==i,wallet.hasPaint(i));
  word(c,"未擁有的顏色每個 "+cash(Wallet.PAINT_PRICE),x+16,top+103,10,MUTED,false,L);
  line(c,x+16,top+116,x+rw-16,top+116,1,0x33ffffff);
  word(c,"車底燈",x+16,top+139,14,WHITE,true,L);word(c,Wallet.GLOW_NAME[wallet.glow[car]],x+rw-16,top+139,11.5f,MUTED,false,R);
  for(int i=0;i<Wallet.GLOW.length;i++)swatch(c,x+30+i%4*46,top+161+i/4*30,i==0?0:0xff000000|Wallet.GLOW[i],wallet.glow[car]==i,wallet.hasGlow(i));
  word(c,"每個 "+cash(Wallet.GLOW_PRICE)+"，晚上最好看",x+16,top+220,10,MUTED,false,L);
  if(clock<noteEnd){box(c,W/2-92,H-48,184,30,INK,10);word(c,note,W/2,H-28,12.5f,GOLD,true,M);}
 }
 private void swatch(Canvas c,float x,float y,int color,boolean on,boolean own){
  p.setStyle(Paint.Style.FILL);
  if(color==0){p.setColor(0xff35495f);c.drawCircle(x,y,9.5f,p);line(c,x-5,y+5,x+5,y-5,2,WHITE);}
  else{p.setColor(color);c.drawCircle(x,y,9.5f,p);}
  if(!own){p.setStyle(Paint.Style.FILL);p.setColor(0xff081423);c.drawCircle(x+7,y+7,4.6f,p);p.setColor(GOLD);c.drawCircle(x+7,y+7,2.8f,p);}
  if(on){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2);p.setColor(WHITE);c.drawCircle(x,y,12.2f,p);}
 }
 private void say(String s,long clock){note=s;noteEnd=clock+1900;}
 // Returns 1 when closed, 2 when the car changed, 0 otherwise.
 int tap(float x,float y,float W,float H,int car,long clock){
  if(x>=W-94&&y<=48){open=false;return 1;}
  float top=62,h=H-top-14,step=(h-10)/4,rx=W-218;
  if(in(x,y,140,top,98,h)){
   int i=Math.min(3,(int)((y-top-8)/step));if(i<0)return 0;
   int cost=wallet.price(car,i);
   if(cost==0){say(PART[i]+"已經滿級",clock);return 0;}
   if(!wallet.upgrade(car,i)){say("還差 "+cash(cost-wallet.money),clock);return 0;}
   int l=wallet.parts[car][i];
   say(PART[i]+" "+l+" 級  "+(i==0?"動力 +"+17*l:i==1?"抓地 +"+10*l:i==2?"煞車 +"+20*l:"反應 +"+20*l)+"%",clock);return 2;
  }
  for(int k=0;k<2;k++){
   int n=k==0?Wallet.PAINT.length:Wallet.GLOW.length;
   for(int i=0;i<n;i++){
    float cx=k==0?rx+27+i%7*25.4f:rx+30+i%4*46,cy=k==0?top+46+i/7*29:top+161+i/4*30;
    if(Math.abs(x-cx)<=(k==0?12.7f:23)&&Math.abs(y-cy)<=14.5f){
     boolean own=k==0?wallet.hasPaint(i):wallet.hasGlow(i);
     if(!wallet.wear(car,k==1,i)){say("還差 "+cash((k==0?Wallet.PAINT_PRICE:Wallet.GLOW_PRICE)-wallet.money),clock);return 0;}
     if(!own)say((k==0?Wallet.PAINT_NAME[i]:Wallet.GLOW_NAME[i])+"  已擁有",clock);
     return 2;
    }
   }
  }
  return 0;
 }
}
