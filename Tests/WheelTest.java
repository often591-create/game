package tw.neondrive;

public final class WheelTest {
 static void check(boolean ok,String what){if(!ok)throw new AssertionError(what);}
 // Fingers as id,x,y triples in the order Android lists them.
 static float read(Wheel w,float... f){
  do{w.begin();for(int i=0;i<f.length;i+=3)w.finger((int)f[i],f[i+1],f[i+2],360,true);}while(w.end());
  return w.turn();
 }
 public static void main(String[] a){
  Wheel w=new Wheel();
  check(read(w,0,64,300)<-.6f,"left arrow");check(read(w,0,148,300)>.6f,"slide to the right arrow");
  check(read(w)==0,"lifted");
  // Left is still down when right is pressed, whichever is listed first.
  read(w,1,64,300);check(read(w,0,148,300,1,64,300)>.6f,"new finger listed first");
  check(read(w,1,64,300)<-.6f,"back to the finger that is left");read(w);
  read(w,0,64,300);check(read(w,0,64,300,1,148,300)>.6f,"new finger listed last");
  check(read(w,0,64,300)<-.6f,"back again");read(w);
  // Sliding off the pad keeps steering the same way.
  read(w,0,64,300);check(read(w,0,20,180)<-.9f,"slid up");check(read(w,0,-5,300)==-1,"slid to the edge");
  check(read(w,0,300,300)==1,"slid far right");read(w);
  check(read(w,0,300,300)==0,"a finger elsewhere does not steer");
  // The inner side of an arrow is a real turn, the exact middle is straight.
  check(Wheel.angle(92,true)<-.3f&&Wheel.angle(120,true)>.3f&&Wheel.angle(106,true)==0,"near the middle");
  for(int x=0;x<212;x++)check(Math.signum(Wheel.angle(x,true))==(Math.abs(x-106)<4?0:Math.signum(x-106)),"sign "+x);
  System.out.println("Wheel checks passed.");
 }
}
