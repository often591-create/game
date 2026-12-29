package tw.neondrive;

import android.content.*;
import android.database.*;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import java.io.*;

/** Hands the one shared log to the app the player picked, read only. Not
 *  exported: only a share started in the game grants access, to that app. */
public final class DriveReportFile extends ContentProvider {
    static final String NAME="NeonDrive-log.txt";
    static File file(Context c){return new File(new File(c.getNoBackupFilesDir(),"shared"),NAME);}
    static Uri uri(Context c){return Uri.parse("content://"+c.getPackageName()+".log/"+NAME);}
    private boolean ours(Uri u){return ("/"+NAME).equals(u.getPath());}
    @Override public boolean onCreate(){return true;}
    @Override public String getType(Uri u){return "text/plain";}
    @Override public ParcelFileDescriptor openFile(Uri u,String mode)throws FileNotFoundException {
        if(!ours(u)||!"r".equals(mode))throw new FileNotFoundException();
        return ParcelFileDescriptor.open(file(getContext()),ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri u,String[] want,String where,String[] args,String order){
        if(!ours(u))return null;
        String[] cols=want==null?new String[]{OpenableColumns.DISPLAY_NAME,OpenableColumns.SIZE}:want;
        MatrixCursor c=new MatrixCursor(cols);Object[] row=new Object[cols.length];
        for(int i=0;i<cols.length;i++)row[i]=OpenableColumns.DISPLAY_NAME.equals(cols[i])?NAME:OpenableColumns.SIZE.equals(cols[i])?(Object)file(getContext()).length():null;
        c.addRow(row);return c;
    }
    @Override public Uri insert(Uri u,ContentValues v){throw new UnsupportedOperationException();}
    @Override public int delete(Uri u,String s,String[] a){throw new UnsupportedOperationException();}
    @Override public int update(Uri u,ContentValues v,String s,String[] a){throw new UnsupportedOperationException();}
}
