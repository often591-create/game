package tw.neondrive;
import java.util.HashMap;
import java.util.Map;

// Money, the parts in every car, and the medals. Plain Java and one string.
final class Wallet {
 static final int ENGINE=0,TYRES=1,BRAKES=2,CHASSIS=3,MOST=3;
 static final int[] PRICE={2400,6000,14000};
 static final int PAINT_PRICE=1200,GLOW_PRICE=3200;
 static final int[] PAINT={0,0xE8202E,0xFF6A13,0xFFC61A,0x9BE22D,0x12A36A,0x15C7D6,0x1F6FFF,0x5B3DF5,0xFF4FA3,0xF4F6FA,0x9AA7B4,0x15181F,0x7A3B1E};
 static final String[] PAINT_NAME={"原廠色","赤焰","熔岩橘","日光黃","青檸","森綠","潟湖藍","電光藍","紫電","霓虹粉","珍珠白","鈦銀","消光黑","可可棕"};
 static final int[] GLOW={0,0x19D9FF,0xFF2F9E,0x9B4DFF,0x35FF8A,0xFFB02E,0xFF3B30,0xF2F6FF};
 static final String[] GLOW_NAME={"關","冰藍","霓虹粉","紫電","螢光綠","琥珀","警示紅","月白"};
 long money=1500,earned=1500;
 final int[][] parts=new int[16][4];
 final int[] paint=new int[16],glow=new int[16];
 // Owned colours are shared by all cars.
 int paints=1,glows=1;
 private final Map<String,int[]> best=new HashMap<>();   // event: medal, result
 long day;int doneToday;                                  // daily events
 boolean dirty;

 void add(long sum){if(sum<=0)return;money=Math.min(999999999,money+sum);earned+=sum;dirty=true;}
 boolean pay(long sum){if(sum>money)return false;money-=sum;dirty=true;return true;}
 int price(int car,int part){int l=parts[car][part];return l>=MOST?0:PRICE[l];}
 boolean upgrade(int car,int part){
  int cost=price(car,part);
  if(cost==0||!pay(cost))return false;
  parts[car][part]++;return true;
 }
 int packed(int car){int p=0;for(int i=0;i<4;i++)p|=parts[car][i]<<2*i;return p;}
 boolean hasPaint(int i){return (paints>>i&1)!=0;}
 boolean hasGlow(int i){return (glows>>i&1)!=0;}
 // Puts it on the car, and buys it first when it is new. False: too poor.
 boolean wear(int car,boolean lights,int i){
  if(lights?!hasGlow(i):!hasPaint(i)){
   if(!pay(lights?GLOW_PRICE:PAINT_PRICE))return false;
   if(lights)glows|=1<<i;else paints|=1<<i;
  }
  if(lights)glow[car]=i;else paint[car]=i;
  dirty=true;return true;
 }
 int medal(String event){int[] b=best.get(event);return b==null?0:b[0];}
 int result(String event){int[] b=best.get(event);return b==null?0:b[1];}
 int medals(){int n=0;for(int[] b:best.values())n+=b[0];return n;}
 // The reward for a finished event. A better medal pays the difference in
 // full, a repeat pays a third.
 static final int[] REWARD={0,900,1900,3200};
 int reward(int tier,int medal,int before){
  float base=1+.45f*tier;
  int fresh=Math.max(0,REWARD[medal]-REWARD[Math.min(before,3)]),again=REWARD[Math.min(medal,before)]/3;
  return Math.round((fresh+again)*base/50)*50;
 }
 int finish(String event,int tier,int medal,int value,boolean lower,boolean daily,int index){
  if(medal<=0)return 0;
  int gain;
  if(daily){
   if((doneToday>>index&1)!=0)gain=Math.round(REWARD[medal]*(1+.45f*tier)/3/50)*50;
   else{gain=Math.round(REWARD[medal]*(1+.45f*tier)*1.5f/50)*50;doneToday|=1<<index;}
  }else{
   int[] b=best.get(event);
   gain=reward(tier,medal,b==null?0:b[0]);
   if(b==null)best.put(event,new int[]{medal,value});
   else{b[0]=Math.max(b[0],medal);if(lower?value<b[1]:value>b[1])b[1]=value;}
  }
  add(gain);dirty=true;return gain;
 }
 void today(long d){if(d!=day){day=d;doneToday=0;dirty=true;}}
 String save(){
  StringBuilder b=new StringBuilder("1|"+money+"|"+earned+"|"+paints+"|"+glows+"|"+day+"|"+doneToday+"|");
  for(int i=0;i<16;i++)b.append(packed(i)).append(',').append(paint[i]).append(',').append(glow[i]).append(' ');
  b.append('|');
  for(Map.Entry<String,int[]> e:best.entrySet())b.append(e.getKey()).append(',').append(e.getValue()[0]).append(',').append(e.getValue()[1]).append(' ');
  dirty=false;return b.toString();
 }
 void load(String s){
  if(s==null||!s.startsWith("1|"))return;
  try{
   String[] f=s.split("\\|",-1);
   money=Math.max(0,Long.parseLong(f[1]));earned=Long.parseLong(f[2]);paints=Integer.parseInt(f[3])|1;glows=Integer.parseInt(f[4])|1;
   day=Long.parseLong(f[5]);doneToday=Integer.parseInt(f[6]);
   String[] cars=f[7].trim().split(" ");
   for(int i=0;i<16&&i<cars.length;i++){
    String[] c=cars[i].split(",");int p=Integer.parseInt(c[0]);
    for(int k=0;k<4;k++)parts[i][k]=p>>2*k&3;
    paint[i]=Math.floorMod(Integer.parseInt(c[1]),PAINT.length);glow[i]=Math.floorMod(Integer.parseInt(c[2]),GLOW.length);
   }
   for(String r:f[8].trim().split(" "))if(!r.isEmpty()){String[] c=r.split(",");best.put(c[0],new int[]{Math.max(0,Math.min(3,Integer.parseInt(c[1]))),Integer.parseInt(c[2])});}
  }catch(RuntimeException damaged){/* What was read so far stays. */}
 }
}
