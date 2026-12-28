package tw.neondrive;
// Money, parts, colours and medals, and whether they survive a save.
final class WalletTest {
 static void check(boolean ok,String what){if(!ok)throw new AssertionError(what);}
 public static void main(String[] none){
  Wallet w=new Wallet();long start=w.money;
  check(!w.upgrade(12,0),"too poor");check(w.money==start,"nothing taken");
  w.add(30000);w.add(-5);check(w.money==start+30000,"adds");
  check(w.upgrade(12,0)&&w.upgrade(12,0)&&w.upgrade(12,0)&&!w.upgrade(12,0),"three levels");
  check(w.money==start+30000-2400-6000-14000,"prices "+w.money);
  check(w.packed(12)==3&&w.packed(11)==0,"one car");
  w.add(9000);long m=w.money;check(w.wear(3,false,5)&&w.money==m-Wallet.PAINT_PRICE,"buys paint");
  check(w.wear(4,false,5)&&w.money==m-Wallet.PAINT_PRICE,"owned by all cars");check(w.wear(3,true,2)&&w.glow[3]==2,"lights");
  check(w.finish("e0",0,0,900,true,false,0)==0,"no medal no money");
  int bronze=w.finish("e0",0,1,900,true,false,0),gold=w.finish("e0",0,3,700,true,false,0),again=w.finish("e0",0,3,650,true,false,0);
  check(bronze==900&&gold==2600&&again<1200&&again>0,"rewards "+bronze+" "+gold+" "+again);
  check(w.medal("e0")==3&&w.result("e0")==650&&w.medals()==3,"best");
  w.finish("e0",0,1,990,true,false,0);check(w.medal("e0")==3&&w.result("e0")==650,"best stays");
  w.today(5);int d=w.finish("d1",1,2,100,false,true,1),e=w.finish("d1",1,2,100,false,true,1);check(d>e*3,"daily once "+d+" "+e);
  Wallet v=new Wallet();v.load(w.save());
  check(v.money==w.money&&v.packed(12)==3&&v.paint[3]==5&&v.glow[3]==2&&v.hasPaint(5)&&!v.hasPaint(6),"saved");
  check(v.medal("e0")==3&&v.result("e0")==650&&v.doneToday==2&&v.day==5,"medals saved");
  v.today(6);check(v.doneToday==0,"new day");
  Wallet x=new Wallet();x.load("1|junk");x.load(null);check(x.money==1500,"damaged");
  System.out.println("Wallet checks passed.");
 }
}
