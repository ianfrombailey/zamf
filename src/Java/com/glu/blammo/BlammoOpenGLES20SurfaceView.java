package com.glu.blammo;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.media.AudioManager;
import android.util.Log;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.inputmethod.InputMethodManager;
import com.glu.plugins.aads.playhaven.PlayHavenGlu;
import com.glu.plugins.aads.tapjoy.TapjoyGlu;
import com.glu.plugins.ajavatools.AJTUtil;
import com.glu.plugins.astats.FlurryGlu;
import com.glu.plugins.astats.MobileAppTrackerGlu;

// the es 2.0 view the game draws into. it gathers the app's paths for the native start, queues touches for the
// renderer (at most 64 a frame) and starts a flurry session on each resume.
class BlammoOpenGLES20SurfaceView extends GLSurfaceView {
    private static final String FLURRY_STAGE_KEY = "FHM7J9JRW3GR7J3283H3";
    private static final int kMaxMsForTouch = 300;
    private static final int kMaxMsForDoubleTouch = 250;
    private static String curKey = null;
    public static Context mContext;
    public static String mDeviceId;
    public String mAppName;
    public String mAppVersion;
    public String mDataDir;
    public String mCacheDir;
    public String mExternalCacheDir;
    public String mExternalFilesDir;
    public InputMethodManager mInputMethodMgr;
    private BlammoRenderer mBlammoRenderer;
    private long lastDownTime;
    private boolean wasTap;

    public BlammoOpenGLES20SurfaceView(Context context, int icon) {
        super(context);
        Log.i("Blammo", "In blammoOpenGl surface view now");
        setFocusableInTouchMode(true);
        mContext = context;
        setEGLContextClientVersion(2);
        PackageManager packageMgr = context.getPackageManager();
        try {
            PackageInfo packageInfo = packageMgr.getPackageInfo(context.getPackageName(), 0);
            this.mAppName =
                packageMgr.getApplicationLabel(packageMgr.getApplicationInfo(context.getPackageName(), 0)).toString();
            this.mAppVersion = packageInfo.versionName;
            context.getFilesDir().mkdirs();
            context.getCacheDir().mkdirs();
            this.mDataDir = context.getFilesDir().getAbsolutePath();
            this.mCacheDir = context.getCacheDir().getAbsolutePath();
            // external files are the expansion folder
            if (context.getExternalCacheDir() != null) {
                context.getExternalCacheDir().mkdirs();
                context.getExternalFilesDir(null).mkdirs();
                this.mExternalCacheDir = context.getExternalCacheDir().getAbsolutePath();
                this.mExternalFilesDir = Blammo.BLPK_SAVE_FOLDER;
            } else {
                this.mExternalCacheDir = this.mCacheDir;
                this.mExternalFilesDir = this.mDataDir;
            }
        } catch (Exception e) {
        }
        mDeviceId = TapjoyGlu.getUserID();
        this.mInputMethodMgr = (InputMethodManager) context.getSystemService(Context.INPUT_METHOD_SERVICE);
        this.mBlammoRenderer = new BlammoRenderer(context, this, this.mAppName, this.mAppVersion, mDeviceId,
            this.mDataDir, this.mCacheDir, this.mExternalCacheDir, this.mExternalFilesDir, icon);
        setDebugFlags(DEBUG_CHECK_GL_ERROR | DEBUG_LOG_GL_CALLS);
        setRenderer(this.mBlammoRenderer);
        this.lastDownTime = 0;
        FlurryGlu.LogEvent("EVENT_NATIVE_START");
    }

    @Override
    public boolean onKeyPreIme(int keyCode, KeyEvent event) {
        Log.d("KEYBOARD", "onKeyPreIme from blammo");
        return this.mBlammoRenderer.onKeyPreIme(keyCode, event);
    }

    @Override
    public void onResume() {
        setRenderMode(RENDERMODE_CONTINUOUSLY);
        this.mBlammoRenderer.onResume();
        Blammo.instance.setVolumeControlStream(AudioManager.STREAM_MUSIC);
        curKey = FLURRY_STAGE_KEY;
        if (Blammo.m_marketType > -1) {
            curKey = AJTUtil.GetProperty("FLURRY_LIVE_KEY");
        }
        FlurryGlu.StartSession(curKey);
        super.onResume();
    }

    @Override
    public void onPause() {
        this.mBlammoRenderer.onPause();
        FlurryGlu.EndSession();
        MobileAppTrackerGlu.onPause();
        super.onPause();
    }

    public void pauseApp() {
        this.mBlammoRenderer.pauseApp();
    }

    // a first finger up within 300 ms that moved under 15 pixels is a tap; other fingers count a tap as 2, or 1
    // when held longer.
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (this.mBlammoRenderer == null) {
            Log.i("ONTOUCH", "renderer is null");
            return false;
        }
        if (this.mBlammoRenderer.numPendingTouchEvents >= BlammoRenderer.kMaxPendingTouchEvents) {
            return false;
        }
        try {
            float x = e.getX();
            float y = e.getY();
            long now = System.currentTimeMillis();
            int index = e.getActionIndex();
            int numPointers = e.getPointerCount();
            switch (e.getAction()) {
                case MotionEvent.ACTION_DOWN: {
                    x = e.getX(index);
                    y = e.getY(index);
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].type = BlammoRenderer.BlammoTouchEventType.kBlammoTouchEvent_Down;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].index = index;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].numPoints = 1;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = 0;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x = new float[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x[0] = x;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y = new float[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y[0] = y;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id = new int[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id[0] = e.getPointerId(index);
                    this.mBlammoRenderer.numPendingTouchEvents++;
                    this.mBlammoRenderer.initialX = x;
                    this.mBlammoRenderer.initialY = y;
                    return true;
                }
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL: {
                    boolean wasSwipe = false;
                    float distx = this.mBlammoRenderer.initialX - x;
                    float disty = this.mBlammoRenderer.initialY - y;
                    if (distx < 0) {
                        distx = -distx;
                    }
                    if (disty < 0) {
                        disty = -disty;
                    }
                    if (disty > 15.0 || distx > 15.0) {
                        wasSwipe = true;
                    }
                    boolean wasTap = e.getEventTime() - e.getDownTime() <= kMaxMsForTouch && !wasSwipe;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].type = BlammoRenderer.BlammoTouchEventType.kBlammoTouchEvent_Up;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].index = index;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].numPoints = 1;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = wasTap ? 1 : 0;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x = new float[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x[0] = x;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y = new float[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y[0] = y;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id = new int[1];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id[0] = e.getPointerId(index);
                    this.mBlammoRenderer.numPendingTouchEvents++;
                    return true;
                }
                case MotionEvent.ACTION_MOVE: {
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].type = BlammoRenderer.BlammoTouchEventType.kBlammoTouchEvent_Move;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].index = index;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].numPoints = numPointers;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = 0;
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x = new float[numPointers];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y = new float[numPointers];
                    this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id = new int[numPointers];
                    for (int b = 0; b < numPointers; b++) {
                        this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x[b] = e.getX(b);
                        this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y[b] = e.getY(b);
                        this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id[b] = e.getPointerId(b);
                    }
                    this.mBlammoRenderer.numPendingTouchEvents++;
                    return true;
                }
                default:
                    switch (e.getActionMasked()) {
                        case MotionEvent.ACTION_POINTER_DOWN: {
                            x = e.getX(index);
                            y = e.getY(index);
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].type = BlammoRenderer.BlammoTouchEventType.kBlammoTouchEvent_Down;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].index = index;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].numPoints = 1;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = 0;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x = new float[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x[0] = x;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y = new float[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y[0] = y;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id = new int[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id[0] = e.getPointerId(index);
                            this.mBlammoRenderer.numPendingTouchEvents++;
                            return true;
                        }
                        case MotionEvent.ACTION_POINTER_UP: {
                            x = e.getX(index);
                            y = e.getY(index);
                            boolean isTap = e.getEventTime() - e.getDownTime() <= kMaxMsForTouch;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].type = BlammoRenderer.BlammoTouchEventType.kBlammoTouchEvent_Up;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].index = index;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].numPoints = 1;
                            if (this.wasTap && isTap && e.getDownTime() - this.lastDownTime < kMaxMsForDoubleTouch) {
                                this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = 2;
                            } else {
                                this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].tapCount = isTap ? 2 : 1;
                            }
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x = new float[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].x[0] = x;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y = new float[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].y[0] = y;
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id = new int[1];
                            this.mBlammoRenderer.pendingTouchEvents[this.mBlammoRenderer.numPendingTouchEvents].id[0] = e.getPointerId(index);
                            this.mBlammoRenderer.numPendingTouchEvents++;
                            this.wasTap = isTap;
                            this.lastDownTime = e.getDownTime();
                            return true;
                        }
                    }
                    break;
            }
        } catch (Exception ex) {
        }
        return false;
    }

    // playhaven gets keys first.
    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (PlayHavenGlu.onKeyDown(Blammo.instance, keyCode, event)) {
            return true;
        }
        Log.d("KEYBOARD", "keyDown from blammo");
        return this.mBlammoRenderer.onKeyDown(keyCode, event);
    }

    @Override
    public boolean onKeyUp(int keyCode, KeyEvent event) {
        if (PlayHavenGlu.onKeyUp(Blammo.instance, keyCode, event)) {
            return true;
        }
        return super.onKeyUp(keyCode, event);
    }
}
