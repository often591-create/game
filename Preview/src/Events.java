package tw.neondrive;
import android.graphics.Canvas;
import android.graphics.Paint;
import java.util.Random;

// The event board, the display during an event and the page after it. The
// event itself runs in native code; this class only knows its numbers.
final class Events extends Board {
 static final int VERSUS=0,SPRINT=1,DRIFT=2,DELIVERY=3,PASSING=4;
 // Order of the numbers from native code, counted from Main.EVENT.
 static final int STATE=0,KIND=1,COUNT=2,CLOCK=3,LIMIT=4,SCORE=5,GATE=6,GATES=7,AWAY=8,TURN=9,BEARING=10,PLACE=11,ENTRIES=12,CARGO=13,WON=14,PROGRESS=15,BRONZE=16,SILVER=17,GOLDEN=18,TOOK=19;
 static final String[] TYPE={"對手賽","限時衝刺","甩尾","快遞","貼身超車"};
 static final String[] RULE={
  "四台車一起出發，照箭頭跑完全程。前三名有獎牌。",
  "依序穿過每一道光柱，越快越好。",
  "60 秒內盡量甩尾。拉手煞加方向就能甩，撞牆分數剩一半。",
  "把貨送到終點。每撞一下，貨就壞一點。",
  "90 秒內貼著別的車超過去。越近、連越多次，分數越高。"};
 static final int[] TINT={ROSE,MINT,GOLD,0xff8ec5ff,0xffc79bff};
 static final String[] CITY={"霓虹中心","東岸碼頭","山城","北境城"};
 static final String[] SKY={"天氣不定","晴","陰","雨"};
 static final int[] NEED={0,3,8,14,21};
 static final class Event {
  final String key,name;final int kind,number,city,tier,hour,sky;final boolean daily;final int index;
  Event(String key,String name,int kind,int number,int city,int tier,int hour,int sky,boolean daily,int index){
   this.key=key;this.name=name;this.kind=kind;this.number=number;this.city=city;this.tier=tier;this.hour=hour;this.sky=sky;this.daily=daily;this.index=index;
  }
 }
 private static Event fixed(int i,String name,int kind,int number,int city,int tier,int hour,int sky){return new Event("e"+i,name,kind,number,city,tier,hour,sky,false,i);}
 static final Event[] ALL={
  fixed(0,"夜市暖身賽",VERSUS,3,0,0,20,1),fixed(1,"碼頭衝刺",SPRINT,5,1,0,15,1),fixed(2,"霓虹側滑",DRIFT,7,0,0,22,1),
  fixed(3,"早班快遞",DELIVERY,11,0,0,7,1),fixed(4,"車陣穿針",PASSING,13,0,0,18,1),
  fixed(5,"雨夜對決",VERSUS,17,1,1,23,3),fixed(6,"山城晨跑",SPRINT,19,2,1,6,1),fixed(7,"易碎品",DELIVERY,23,3,1,10,2),
  fixed(8,"港邊甩尾",DRIFT,29,1,2,17,1),fixed(9,"北境寒流賽",VERSUS,31,3,2,8,2),fixed(10,"黃昏車流",PASSING,37,2,2,17,1),
  fixed(11,"暴雨急件",DELIVERY,41,0,3,21,3),fixed(12,"山城之王",VERSUS,43,2,3,16,1),
  fixed(13,"午夜極限",SPRINT,47,0,4,0,1),fixed(14,"夜弦盃",VERSUS,53,0,4,22,1)};
 // Three more every day, the same for everybody.
 static Event[] daily(long day,int medals){
  Random r=new Random(day*7919L+17);Event[] out=new Event[3];
  int tier=0;while(tier<4&&medals>=NEED[tier+1])tier++;
  int first=r.nextInt(5);
  String[] when={"清晨","上午","午後","黃昏","深夜"};int[] hours={6,10,14,17,23};
  for(int i=0;i<3;i++){
   int kind=(first+i*2)%5,city=r.nextInt(4),h=r.nextInt(5),sky=1+r.nextInt(3),number=1000+r.nextInt(100000);
   out[i]=new Event("d"+i,when[h]+TYPE[kind],kind,number,city,Math.min(tier,1+i),hours[h],sky,true,i);
  }
  return out;
 }
 boolean open;
 Event now,last;                       // Running, and the one just finished.
 int gain,before;boolean record;
 private Event[] today={};private int picked,from;private boolean dailyTab;
 private float downY;private boolean moved;
 final Wallet wallet;
 Events(Wallet w){wallet=w;}
 void show(long day){wallet.today(day);today=daily(day,wallet.medals());open=true;from=0;picked=0;
  // Start at the first one that is open and still without gold.
  for(int i=0;i<ALL.length;i++)if(!locked(ALL[i])&&wallet.medal(ALL[i].key)<3){picked=i;break;}
  dailyTab=false;from=Math.max(0,picked-1);
 }
 // Is this one of today's still worth its bonus?
 boolean daily(int i){return (wallet.doneToday>>i&1)==0;}
 boolean locked(Event e){return !e.daily&&wallet.medals()<NEED[e.tier];}
 private Event[] list(){return dailyTab?today:ALL;}
 Event picked(){Event[] l=list();return l[Math.max(0,Math.min(picked,l.length-1))];}
 static int rows(float H){return Math.max(1,(int)((H-104)/50));}
 static String value(int kind,float v){return kind==SPRINT||kind==VERSUS?time(v/10f):kind==DELIVERY?Math.round(v)+"%":String.format(java.util.Locale.US,"%,d",Math.round(v));}

 void draw(Canvas c,float W,float H){
  c.drawColor(INK);
  word(c,"賽事",20,35,20,WHITE,true,L);
  medal(c,82,28,7,3);word(c,wallet.medals()+" / "+ALL.length*3,94,33,13,MUTED,true,L);
  word(c,cash(wallet.money),W-104,34,17,GOLD,true,R);
  button(c,"返回",W-88,12,72,32,CARD,WHITE);
  box(c,16,52,240,30,LINE,9);
  for(int k=0;k<2;k++){boolean on=dailyTab==(k==1);if(on)box(c,18+k*118,54,118,26,PICK,8);
   int left=0;for(int i=0;i<3;i++)if((wallet.doneToday>>i&1)==0)left++;
   word(c,k==0?"生涯":"今日  "+left,77+k*118,72,13,on?WHITE:MUTED,true,M);}
  Event[] l=list();int rows=rows(H);from=Math.max(0,Math.min(from,l.length-rows));
  for(int i=0;i<rows&&from+i<l.length;i++){
   Event e=l[from+i];float y=90+i*50;boolean on=from+i==picked,shut=locked(e);
   box(c,16,y,240,45,on?PICK:CARD,9);if(on)box(c,16,y+9,3,27,MINT,1.5f);
   icon(c,e.kind,41,y+22.5f,shut?0xff48607a:TINT[e.kind]);
   word(c,e.name,64,y+20,13.5f,shut?0xff7f95ab:WHITE,true,L);
   word(c,TYPE[e.kind]+"  ·  "+CITY[e.city],64,y+36,10.5f,MUTED,false,L);
   if(shut){lock(c,234,y+22);}
   else if(e.daily){boolean done=(wallet.doneToday>>e.index&1)!=0;word(c,done?"已領":"×1.5",246,y+27,11.5f,done?MUTED:GOLD,true,R);}
   else medal(c,234,y+22.5f,8.5f,wallet.medal(e.key));
  }
  if(l.length>rows){float span=rows*50-5,h=Math.max(24,span*rows/l.length);box(c,261,90+(span-h)*from/Math.max(1,l.length-rows),3,h,0xff35516b,1.5f);}
  page(c,picked(),274,52,W-290,H-66);
 }
 private void page(Canvas c,Event e,float x,float y,float w,float h){
  boolean shut=locked(e);
  box(c,x,y,w,h,CARD,14);
  box(c,x,y,w,64,LINE,14);box(c,x,y+40,w,24,LINE,0);
  icon(c,e.kind,x+34,y+32,TINT[e.kind]);
  word(c,e.name,x+62,y+30,20,WHITE,true,L);
  word(c,TYPE[e.kind]+"  ·  "+CITY[e.city]+"  ·  "+(e.hour<10?"0":"")+e.hour+":00  ·  "+SKY[e.sky],x+62,y+50,11.5f,MUTED,false,L);
  // Difficulty as dots, at the right end of the title.
  for(int i=0;i<5;i++){p.setStyle(Paint.Style.FILL);p.setColor(i<=e.tier?ROSE:0xff3a5068);c.drawCircle(x+w-20-(4-i)*13,y+26,4,p);}
  word(c,"難度",x+w-16,y+48,10,MUTED,false,R);
  float ty=y+88;for(String s:wrap(RULE[e.kind],w-36,13)){word(c,s,x+18,ty,13,WHITE,false,L);ty+=19;}
  int had=e.daily?0:wallet.medal(e.key);float my=ty+20,step=(w-36)/3;
  for(int m=3;m>=1;m--){
   float mx=x+18+(3-m)*step;medal(c,mx+9,my,8.5f,had>=m?m:0);
   if(had<m){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.3f);p.setColor(MEDAL[m]);c.drawCircle(mx+9,my,8.5f,p);}
   int pays=e.daily?Math.round(Wallet.REWARD[m]*(1+.45f*e.tier)*((wallet.doneToday>>e.index&1)!=0?1/3f:1.5f)/50)*50:wallet.reward(e.tier,m,had);
   word(c,m==3?"金":m==2?"銀":"銅",mx+25,my-1,11,MUTED,false,L);word(c,cash(pays),mx+25,my+13,12.5f,GOLD,true,L);
  }
  if(!e.daily&&wallet.result(e.key)>0)word(c,"最佳  "+value(e.kind,wallet.result(e.key)),x+18,my+42,12,MINT,true,L);
  if(shut)word(c,"再拿 "+(NEED[e.tier]-wallet.medals())+" 面獎牌解鎖（金 3、銀 2、銅 1）",x+w/2,y+h-26,13,MUTED,true,M);
  else button(c,"開始",x+w-150,y+h-52,134,40,MINT,DARK);
 }
 String[] wrap(String s,float w,float size){
  int per=Math.max(6,(int)(w/size)),n=(s.length()+per-1)/per;String[] out=new String[n];
  for(int i=0;i<n;i++)out[i]=s.substring(i*per,Math.min(s.length(),(i+1)*per));return out;
 }
 private void lock(Canvas c,float x,float y){frame(c,x-4,y-9,8,10,0xff7f95ab,4,1.8f);box(c,x-6.5f,y-2,13,10,0xff7f95ab,2);}
 void icon(Canvas c,int kind,float x,float y,int color){
  p.setStrokeCap(Paint.Cap.ROUND);
  if(kind==VERSUS){line(c,x-8,y-9,x-8,y+10,2.2f,color);for(int i=0;i<4;i++)for(int j=0;j<3;j++)if((i+j)%2==0)box(c,x-7+i*4.5f,y-9+j*4.2f,4.5f,4.2f,color,0);}
  else if(kind==SPRINT){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2.2f);p.setColor(color);c.drawCircle(x,y+1.5f,8.5f,p);line(c,x,y+1.5f,x+4,y-3,2.2f,color);line(c,x-3,y-10,x+3,y-10,2.2f,color);}
  else if(kind==DRIFT){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2.4f);p.setColor(color);for(int k=0;k<2;k++){path.rewind();for(int i=0;i<=10;i++){float t=i/10f,a=x-9+18*t+k*4-2,b=y+9-14*t*t-k*5+1;if(i==0)path.moveTo(a,b);else path.lineTo(a,b);}c.drawPath(path,p);}}
  else if(kind==DELIVERY){frame(c,x-9,y-7,18,15,color,2,2.2f);line(c,x-9,y-2,x+9,y-2,2f,color);line(c,x,y-7,x,y-2,2f,color);}
  else{for(int k=0;k<3;k++)line(c,x-10+k*3,y-6+k*6,x+4+k*3,y-6+k*6,2.2f,color);line(c,x+5,y-6,x+10,y,2.2f,color);line(c,x+10,y,x+5,y+6,2.2f,color);}
  p.setStrokeCap(Paint.Cap.BUTT);
 }
 // 0 nothing, 1 closed, 2 start the picked one.
 int up(float x,float y,float W,float H){
  if(moved)return 0;
  if(x>=W-94&&y<=48){open=false;return 1;}
  if(in(x,y,16,50,240,34)){dailyTab=x>136;picked=from=0;return 0;}
  if(x<=258&&y>=90){int i=(int)((y-90)/50);if(i<rows(H)&&from+i<list().length)picked=from+i;return 0;}
  float px=274,ph=H-66,pw=W-290;
  if(!locked(picked())&&in(x,y,px+pw-156,52+ph-58,146,52)){open=false;return 2;}
  return 0;
 }
 void down(float y){downY=y;moved=false;}
 void drag(float x,float y){if(x>262)return;float d=downY-y;if(Math.abs(d)>=50){int k=(int)(d/50);from=Math.max(0,Math.min(from+k,Math.max(0,list().length-1)));downY-=k*50;moved=true;}}

 // ---- While it runs ------------------------------------------------------
 void hud(Canvas c,float W,float H,float[] s,int at,long clock){
  int kind=(int)s[at+KIND],state=(int)s[at+STATE];float t=s[at+CLOCK],left=Math.max(0,s[at+LIMIT]-t);
  float x=W/2-118;box(c,x,12,236,46,GLASS,11);
  String big,small;int tone=WHITE;
  if(kind==VERSUS){big=(int)s[at+PLACE]+" / "+(int)s[at+ENTRIES];small="名次";tone=s[at+PLACE]<=1?MINT:WHITE;}
  else if(kind==SPRINT){big=time(t);small="時間";int m=t<=s[at+GOLDEN]?3:t<=s[at+SILVER]?2:1;tone=MEDAL[m];}
  else if(kind==DELIVERY){big=Math.round(s[at+CARGO])+"%";small="貨物";tone=s[at+CARGO]>=90?MINT:s[at+CARGO]>=65?GOLD:ROSE;}
  else{big=String.format(java.util.Locale.US,"%,d",Math.round(s[at+SCORE]));small="分數";int m=s[at+SCORE]>=s[at+GOLDEN]?3:s[at+SCORE]>=s[at+SILVER]?2:s[at+SCORE]>=s[at+BRONZE]?1:0;tone=m==0?WHITE:MEDAL[m];}
  word(c,small,x+14,27,10,MUTED,false,L);word(c,big,x+14,49,20,tone,true,L);
  boolean way=kind==VERSUS||kind==SPRINT||kind==DELIVERY;
  if(way){
   word(c,"檢查點 "+Math.min((int)s[at+GATE]+1,(int)s[at+GATES])+" / "+(int)s[at+GATES],x+222,27,10,MUTED,false,R);
   int turn=(int)s[at+TURN];float away=Math.max(0,Math.abs(turn)-1);
   if(turn!=0&&away<400){
    float ax=x+150;int col=away<70&&clock/160%2==0?WHITE:ROSE;
    for(int k=0;k<2;k++){float o=(k*7-3)*(turn<0?-1:1);line(c,ax+o-3*(turn<0?-1:1),36,ax+o+3*(turn<0?-1:1),42,2.6f,col);line(c,ax+o+3*(turn<0?-1:1),42,ax+o-3*(turn<0?-1:1),48,2.6f,col);}
    word(c,Math.round(away/10)*10+" m",x+222,48,15,WHITE,true,R);
   }else word(c,kind==VERSUS?time(t):kind==SPRINT?"金 "+time(s[at+GOLDEN]):"剩 "+time(left),x+222,48,14,kind==DELIVERY&&left<10?ROSE:WHITE,true,R);
  }else{word(c,"剩餘",x+222,27,10,MUTED,false,R);word(c,time(left),x+222,49,18,left<10?ROSE:WHITE,true,R);}
  // How far, or how close to the next medal.
  float f=way?s[at+PROGRESS]:Math.min(1,s[at+SCORE]/Math.max(1,s[at+GOLDEN]));
  box(c,x+12,60,212,4,0xaa13263b,2);box(c,x+12,60,212*Math.max(0,Math.min(1,f)),4,way?MINT:GOLD,2);
  if(!way)for(int m=1;m<=3;m++){float mark=(m==1?s[at+BRONZE]:m==2?s[at+SILVER]:s[at+GOLDEN])/Math.max(1,s[at+GOLDEN]);p.setStyle(Paint.Style.FILL);p.setColor(MEDAL[m]);c.drawCircle(x+12+212*mark,62,3.6f,p);}
  if(way&&state==2&&Math.abs(s[at+BEARING])>1.9f){box(c,W/2-70,72,140,26,0xd05a1830,9);word(c,"方向反了，請掉頭",W/2,89.5f,12,WHITE,true,M);}
  if(kind==DELIVERY&&left<15&&state==2){word(c,"快超時了",W/2,86,13,ROSE,true,M);}
  if(state==1){
   int n=(int)Math.ceil(s[at+COUNT]);float part=s[at+COUNT]-(n-1);
   if(n<=3){float size=74+26*part;word(c,String.valueOf(n),W/2,H/2+18,size,n==1?ROSE:n==2?GOLD:WHITE,true,M);}
   else word(c,"準備",W/2,H/2+10,38,WHITE,true,M);
  }else if(t<.9f)word(c,"出發",W/2,H/2+12,56,MINT,true,M);
 }
 // ---- Afterwards ---------------------------------------------------------
 void page(Canvas c,float W,float H,float[] s,int at){
  int kind=(int)s[at+KIND],m=(int)s[at+WON];boolean won=s[at+STATE]==3&&m>0;
  c.drawColor(0x8a04101d);
  float w=372,h=236,x=W/2-w/2,y=H/2-h/2;
  box(c,x,y,w,h,INK,18);frame(c,x,y,w,h,won?MEDAL[m]:LINE,18,1.6f);
  word(c,last==null?TYPE[kind]:last.name,x+24,y+34,14,MUTED,true,L);
  String head=!won?(kind==DELIVERY&&s[at+CARGO]<=0?"貨全壞了":kind==VERSUS&&s[at+PLACE]>=4?"第四名":kind==DRIFT||kind==PASSING?"分數不夠":"時間到"):m==3?"金牌":m==2?"銀牌":"銅牌";
  word(c,head,x+24,y+76,34,won?MEDAL[m]:WHITE,true,L);
  if(won){medal(c,x+w-58,y+58,30,m);}
  String detail=kind==VERSUS?"第 "+(int)s[at+PLACE]+" 名  ·  "+time(s[at+TOOK]):kind==SPRINT?time(s[at+TOOK])+"  ·  金牌 "+time(s[at+GOLDEN]):
   kind==DELIVERY?"貨物完好 "+Math.round(s[at+CARGO])+"%  ·  "+time(s[at+TOOK]):String.format(java.util.Locale.US,"%,d 分  ·  %s %,d",Math.round(s[at+SCORE]),won?"金牌":"銅牌",Math.round(won?s[at+GOLDEN]:s[at+BRONZE]));
  word(c,detail,x+24,y+104,13,WHITE,false,L);
  line(c,x+24,y+120,x+w-24,y+120,1,LINE);
  if(gain>0){word(c,"獎金",x+24,y+146,12,MUTED,false,L);word(c,"+"+cash(gain),x+64,y+148,20,GOLD,true,L);}
  else word(c,"沒有獎金，但路線已經記住了。",x+24,y+146,12.5f,MUTED,false,L);
  if(record)word(c,"新紀錄",x+w-24,y+146,14,MINT,true,R);
  button(c,"再來一次",x+24,y+176,102,40,CARD,WHITE);button(c,"看賽事",x+135,y+176,102,40,CARD,WHITE);button(c,"繼續開",x+246,y+176,102,40,MINT,DARK);
 }
 // 1 again, 2 board, 3 drive on.
 int pageTap(float x,float y,float W,float H){
  float px=W/2-186,py=H/2-118;if(y<py+170||y>py+224)return 0;
  return in(x,y,px+20,py+170,110,54)?1:in(x,y,px+131,py+170,110,54)?2:in(x,y,px+242,py+170,112,54)?3:0;
 }
 // Called once when the result is known.
 void finished(float[] s,int at){
  int kind=(int)s[at+KIND],m=s[at+STATE]==3?(int)s[at+WON]:0;
  last=now;gain=0;record=false;if(now==null)return;
  boolean lower=kind==VERSUS||kind==SPRINT;
  int v=Math.round(lower?s[at+TOOK]*10:kind==DELIVERY?s[at+CARGO]:s[at+SCORE]);
  int old=now.daily?0:wallet.result(now.key);before=now.daily?0:wallet.medal(now.key);
  gain=wallet.finish(now.key,now.tier,m,v,lower,now.daily,now.index);
  record=m>0&&!now.daily&&(old==0||(lower?v<old:v>old));
 }
}
