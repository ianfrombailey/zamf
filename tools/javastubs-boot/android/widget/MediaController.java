package android.widget;

// compile-only stub of android.widget.MediaController (stubgen.py, api 21) without MediaPlayerControl.getAudioSessionId
// (added in api 18; the game's CustomVideoView predates it).
public class MediaController extends android.widget.FrameLayout {
    public MediaController(android.content.Context p0, android.util.AttributeSet p1) { super(p0); }
    public MediaController(android.content.Context p0, boolean p1) { super(p0); }
    public MediaController(android.content.Context p0) { super(p0); }
    public void onFinishInflate() { throw new RuntimeException("stub"); }
    public void setMediaPlayer(android.widget.MediaController.MediaPlayerControl p0) { throw new RuntimeException("stub"); }
    public void setAnchorView(android.view.View p0) { throw new RuntimeException("stub"); }
    public void show() { throw new RuntimeException("stub"); }
    public void show(int p0) { throw new RuntimeException("stub"); }
    public boolean isShowing() { throw new RuntimeException("stub"); }
    public void hide() { throw new RuntimeException("stub"); }
    public boolean onTouchEvent(android.view.MotionEvent p0) { throw new RuntimeException("stub"); }
    public boolean onTrackballEvent(android.view.MotionEvent p0) { throw new RuntimeException("stub"); }
    public boolean dispatchKeyEvent(android.view.KeyEvent p0) { throw new RuntimeException("stub"); }
    public void setEnabled(boolean p0) { throw new RuntimeException("stub"); }
    public void onInitializeAccessibilityEvent(android.view.accessibility.AccessibilityEvent p0) { throw new RuntimeException("stub"); }
    public void onInitializeAccessibilityNodeInfo(android.view.accessibility.AccessibilityNodeInfo p0) { throw new RuntimeException("stub"); }
    public void setPrevNextListeners(android.view.View.OnClickListener p0, android.view.View.OnClickListener p1) { throw new RuntimeException("stub"); }
    public interface MediaPlayerControl {
        public abstract void start();
        public abstract void pause();
        public abstract int getDuration();
        public abstract int getCurrentPosition();
        public abstract void seekTo(int p0);
        public abstract boolean isPlaying();
        public abstract int getBufferPercentage();
        public abstract boolean canPause();
        public abstract boolean canSeekBackward();
        public abstract boolean canSeekForward();
    }
}
