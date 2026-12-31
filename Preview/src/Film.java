package tw.neondrive;
import android.content.res.AssetFileDescriptor;
import android.graphics.Matrix;
import android.graphics.SurfaceTexture;
import android.media.MediaPlayer;
import android.view.Surface;
import android.view.TextureView;
import android.widget.FrameLayout;

// The opening film: scenes of this very game, recorded by its own renderer.
// It lies between the drive and the display and is gone after the start. When a
// phone cannot play it, Opening draws its own picture instead.
final class Film implements TextureView.SurfaceTextureListener {
 private final FrameLayout root;private TextureView view;private MediaPlayer player;private int wide=1280,high=576;
 volatile boolean showing,failed;
 Film(Main main,FrameLayout root){
  this.root=root;view=new TextureView(main);view.setOpaque(true);view.setSurfaceTextureListener(this);
  root.addView(view,new FrameLayout.LayoutParams(-1,-1));
  try{
   player=new MediaPlayer();
   try(AssetFileDescriptor f=main.getAssets().openFd("opening.mp4")){player.setDataSource(f.getFileDescriptor(),f.getStartOffset(),f.getLength());}
   player.setVolume(0,0);player.setLooping(true);
   player.setOnVideoSizeChangedListener((p,w,h)->{if(w>0&&h>0){wide=w;high=h;fit();}});
   player.setOnErrorListener((p,a,b)->{failed=true;showing=false;return true;});
   player.setOnPreparedListener(MediaPlayer::start);
  }catch(java.io.IOException|RuntimeException e){failed=true;}
 }
 // Fills the glass whatever its shape; what is too much is cut at the edges.
 private void fit(){
  if(view==null||view.getWidth()<=0)return;float w=view.getWidth(),h=view.getHeight(),k=Math.max(w/wide,h/high);
  Matrix m=new Matrix();m.setScale(wide*k/w,high*k/h,w/2,h/2);view.setTransform(m);
 }
 void fade(float left){if(view!=null)view.setAlpha(left);}
 void pause(boolean on){try{if(player!=null&&showing){if(on)player.pause();else player.start();}}catch(IllegalStateException e){failed=true;}}
 void close(){
  showing=false;if(player!=null){try{player.release();}catch(RuntimeException ignored){}player=null;}
  if(view!=null){final TextureView old=view;view=null;root.post(()->root.removeView(old));}
 }
 @Override public void onSurfaceTextureAvailable(SurfaceTexture t,int w,int h){
  fit();if(player==null||failed)return;
  try{Surface s=new Surface(t);player.setSurface(s);s.release();player.prepareAsync();}catch(RuntimeException e){failed=true;}
 }
 @Override public void onSurfaceTextureSizeChanged(SurfaceTexture t,int w,int h){fit();}
 @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture t){return true;}
 @Override public void onSurfaceTextureUpdated(SurfaceTexture t){if(!failed&&player!=null)showing=true;}
}
