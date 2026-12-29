package tw.neondrive;
import java.io.File;
import java.nio.file.*;
import java.util.*;
// The log kept on the phone: columns, limits, a changed layout, sharing.
public final class ReportLogTest {
 public static void main(String[] a)throws Exception {
  File f=new File(Files.createTempDirectory("log").toFile(),"log.txt");
  DriveReportLog l=new DriveReportLog(f,new String[]{"gpuMs","rain"});
  assert l.count()==0;
  Map<String,Object> m=new HashMap<>();m.put("time","12-29 21:42:00");m.put("fps",59.876);m.put("mode",21);m.put("gpuMs",12.3456);m.put("kind","exit, reason\n5");
  String line=l.line(m);
  assert line.split(",",-1).length==l.header().split(",").length:line;
  assert line.contains("59.9")&&line.contains("12.3")&&line.contains("exit  reason 5")&&line.endsWith(","):line;
  for(int i=0;i<DriveReportLog.KEEP+30;i++){m.put("mode",i);l.add(l.line(m));}
  assert l.count()==DriveReportLog.KEEP;
  String text=l.text(5);assert text.startsWith("time,")&&text.split("\n").length==6&&text.contains(","+(DriveReportLog.KEEP+29)+","):text;
  DriveReportLog other=new DriveReportLog(f,new String[]{"gpuMs"});other.add(other.line(m));assert other.count()==1;
  other.clear();assert other.count()==0;
  System.out.println("Report log checks passed.");
 }
}
