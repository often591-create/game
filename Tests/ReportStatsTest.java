package tw.neondrive;
public final class ReportStatsTest {
 public static void main(String[] args){
  DriveReportStats s=new DriveReportStats();
  assert !s.add(Float.NaN)&&!s.add(0)&&!s.add(-1)&&!s.add(Float.POSITIVE_INFINITY)&&s.count==0;
  for(int i=0;i<199;i++){boolean ready=s.add(50);assert !ready;}
  boolean ready=s.add(150);
  assert ready&&s.count==200&&s.ms==10100&&s.stalls==1;
  assert s.low()==10 && s.frames[199]==150 && Math.abs(s.fps()-19.8019802)<.0001;
  s.sensor(9,Double.NaN);assert s.valid[9]==0;
  s.sensor(9,4.);s.sensor(9,5.);assert s.sums[9]/s.valid[9]==4.5;
  DriveReportStats rates=new DriveReportStats();
  for(float dt:new float[]{1000f/60,18,1000f/45,23,101})rates.add(dt);
  assert rates.below45==2&&rates.below60==4&&rates.stalls==1;
  System.out.println("PASS frame window, slow frames, unavailable sensors");
 }
}
