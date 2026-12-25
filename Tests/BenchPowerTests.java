package tw.neondrive;

/** Unit inputs only. No device, Android runtime, CSV export or benchmark required. */
public final class BenchPowerTests {
 public static void main(String[] args){
  BenchPower p=new BenchPower(10,-1000000,4000,312,87,"discharging",false);
  assert p.power==4.0&&p.frame(20,25)==100&&p.frame(2000,50)==200;
  assert Double.isNaN(p.frame(2001,25))&&Double.isNaN(p.frame(-1,25));
  assert p.current.equals("-1000.0 mA")&&p.battery.contains("31.2°C");
  for(int ua:new int[]{0,5000,Integer.MIN_VALUE})
   assert Double.isNaN(new BenchPower(0,ua,4000,0,-1,"discharging",false).power);
  for(String status:new String[]{"plugged","charging","unknown","pending"})
   assert Double.isNaN(new BenchPower(0,-1000000,4000,0,50,status,false).power);
  assert Double.isNaN(new BenchPower(0,-1000000,4000,0,50,"discharging",true).power);
  assert Double.isNaN(new BenchPower(0,-1000000,0,0,50,"discharging",false).power);
  assert new BenchPower(0,0,0,Integer.MIN_VALUE,-1,"unknown",false).battery.equals("無讀值");
  BenchPower.Total sum=new BenchPower.Total();
  sum.add(BenchPower.EMPTY,-1,20,.02f);
  for(int i=0;i<2999;i++)sum.add(p,i%1000,20,.04f+.02f*i);
  assert sum.summary(false).contains("4.00 W")&&sum.summary(false).contains("80.0 mJ/幀");
  assert sum.summary(true).contains("不可比較");
  sum.add(p,2100,20,60);
  assert sum.summary(false).contains("不可比較");
  sum.add(new BenchPower(0,-1000000,4000,312,87,"plugged",false),10,20,60);
  assert sum.summary(false).contains("已接電");
  System.out.println("PASS battery units, sign, startup, unavailable, stale, charging and emulator");
 }
}
