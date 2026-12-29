package tw.neondrive;

// Which finger steers, and how far. The finger pressed last has the wheel and
// keeps it wherever it slides, until it is lifted or another one takes over.
final class Wheel {
 static final float CENTRE=106,WIDTH=225,HEIGHT=131;
 private final int[] order=new int[10];private int count;
 private int seen;private float turn;

 void reset(){count=0;turn=0;}
 private static boolean on(float x,float y,float h,boolean loose){return x<(loose?WIDTH:208)&&y>=h-HEIGHT;}
 boolean holds(int id){return find(id)>=0;}
 private int find(int id){for(int i=0;i<count;i++)if(order[i]==id)return i;return -1;}
 private void drop(int i){for(count--;i<count;i++)order[i]=order[i+1];}

 // Call begin, then finger for each one on the glass, then end.
 void begin(){seen=0;turn=0;}
 // True when this finger is steering, so it must not press a pedal as well.
 boolean finger(int id,float x,float y,float h,boolean loose){
  int i=find(id);
  if(i<0){
   if(!on(x,y,h,loose)||count==order.length)return false;
   order[i=count++]=id;
  }
  seen|=1<<i;
  if(i==count-1)turn=angle(x,loose);
  return true;
 }
 // Forgets the fingers that were lifted. True if the wheel changed hands, in
 // which case the same event has to be read again.
 boolean end(){
  boolean changed=false;
  for(int i=count-1;i>=0;i--)if((seen&1<<i)==0){changed|=i==count-1;drop(i);}
  return changed&&count>0;
 }
 float turn(){return turn;}

 // Both arrows answer over their whole face. Near the middle it stays fine.
 static float angle(float x,boolean loose){
  float d=Math.abs(x-CENTRE),t;
  if(!loose)t=Math.min(1,d/37);
  else t=d<4?0:Math.min(1,.20f+.80f*(d-4)/50);
  return x<CENTRE?-t:t;
 }
}
