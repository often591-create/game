package tw.neondrive;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/** What the game measured, one line of text for every ten seconds, kept on the
 *  phone. Nothing leaves it until the player shares the file. Plain Java. */
final class DriveReportLog {
    static final int KEEP=720; // Two hours of driving.
    final File file;
    private final String header;
    DriveReportLog(File f,String[] fields){
        file=f;
        header="time,version,model,kind,mode,width,height,rt,cap,traffic,frames,fps,low1,worstMs,below45,over100,"+String.join(",",fields)+",zone,x,z,above,without";
    }
    String header(){return header;}
    /** Values in the order of the header. Missing ones stay empty. */
    String line(Map<String,?> values){
        StringBuilder b=new StringBuilder();
        for(String key:header.split(",")){
            if(b.length()>0)b.append(',');
            Object v=values.get(key);
            if(v instanceof Double||v instanceof Float){
                double d=((Number)v).doubleValue();
                if(!Double.isNaN(d)&&!Double.isInfinite(d))b.append(d==Math.rint(d)?Long.toString((long)d):String.format(Locale.US,Math.abs(d)<10?"%.2f":"%.1f",d));
            }else if(v!=null)b.append(v.toString().replace(',',' ').replace('\n',' '));
        }
        return b.toString();
    }
    private List<String> lines(){
        List<String> all=new ArrayList<>();
        try{for(String s:new String(Files.readAllBytes(file.toPath()),StandardCharsets.UTF_8).split("\n"))if(!s.isEmpty()&&!s.startsWith("time,"))all.add(s);}
        catch(IOException ignored){}
        return all;
    }
    int count(){return lines().size();}
    // A new layout of the columns starts a new file: old lines would not fit it.
    synchronized void add(String line)throws IOException {
        List<String> all=new ArrayList<>();
        if(file.isFile()){
            String first;try(BufferedReader r=Files.newBufferedReader(file.toPath(),StandardCharsets.UTF_8)){first=r.readLine();}
            if(header.equals(first))all=lines();
        }
        all.add(line);
        if(all.size()>KEEP)all=all.subList(all.size()-KEEP,all.size());
        File tmp=new File(file.getPath()+".tmp");
        Files.write(tmp.toPath(),(header+"\n"+String.join("\n",all)+"\n").getBytes(StandardCharsets.UTF_8));
        Files.move(tmp.toPath(),file.toPath(),StandardCopyOption.REPLACE_EXISTING);
    }
    /** The newest lines that fit, for the clipboard. */
    synchronized String text(int most){
        List<String> all=lines();
        return header+"\n"+String.join("\n",all.subList(Math.max(0,all.size()-most),all.size()))+"\n";
    }
    synchronized void clear()throws IOException {Files.deleteIfExists(file.toPath());}
}
