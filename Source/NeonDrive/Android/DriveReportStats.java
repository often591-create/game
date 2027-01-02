package tw.neondrive;

import java.util.Arrays;

/** Active frame intervals only. One writer per renderer, no allocation per frame. */
final class DriveReportStats {
    final float[] frames = new float[4096];
    int below45,below60;
    int count, stalls, mode, width, height, rt, traffic, cap;
    double ms;
    static final int METRICS=43; // 30 for the computer, 13 only for the log.
    final double[] sums=new double[METRICS];
    final int[] valid=new int[METRICS];
    void sensor(int index,double value) {
        if (Double.isFinite(value)) { sums[index]+=value; valid[index]++; }
    }
    boolean add(float interval) {
        if (!(interval>0) || !Float.isFinite(interval)) return false;
        frames[count++]=interval;
        ms+=interval;
        if (interval>=100) stalls++;
        if (interval>1000f/45) below45++;
        if (interval>1000f/60) below60++;
        return ms>=10000 || count==frames.length;
    }
    double fps() { return 1000.0*count/ms; }
    // Arithmetic mean of the slowest ceil(1%) frame intervals, then invert.
    double low() {
        Arrays.sort(frames,0,count);
        int n=(count+99)/100;
        double sum=0;
        for (int i=count-n;i<count;i++) sum+=frames[i];
        return 1000.0*n/sum;
    }
}
