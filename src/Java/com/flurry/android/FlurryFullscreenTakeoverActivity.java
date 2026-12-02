package com.flurry.android;

import android.app.Activity;
import android.app.ProgressDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.res.Configuration;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Bundle;
import android.text.TextUtils;
import android.view.KeyEvent;
import android.webkit.MimeTypeMap;
import android.widget.FrameLayout;
import android.widget.MediaController;
import android.widget.VideoView;
import java.util.Collections;

public final class FlurryFullscreenTakeoverActivity extends Activity implements MediaPlayer.OnCompletionListener, MediaPlayer.OnErrorListener, MediaPlayer.OnPreparedListener {
    public static final String EXTRA_KEY_ADSPACENAME = "adSpaceName";
    public static final String EXTRA_KEY_FRAMEINDEX = "frameIndex";
    public static final String EXTRA_KEY_TARGETINTENT = "targetIntent";
    public static final String EXTRA_KEY_URL = "url";
    private static final String d = FlurryFullscreenTakeoverActivity.class.getSimpleName();
    private cl A;
    private ProgressDialog B;
    private VideoView C;
    private boolean D;
    private MediaController E;
    private boolean F;
    private Intent G;
    private String H;
    private bn y;
    private FrameLayout z;

    static VideoView a(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity) {
        return flurryFullscreenTakeoverActivity.C;
    }

    static VideoView a(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity, VideoView videoView) {
        flurryFullscreenTakeoverActivity.C = videoView;
        return videoView;
    }

    static void a(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity, String str) {
        flurryFullscreenTakeoverActivity.b(str);
    }

    static boolean a(FlurryFullscreenTakeoverActivity flurryFullscreenTakeoverActivity, boolean z) {
        flurryFullscreenTakeoverActivity.D = z;
        return z;
    }

    static boolean c(String str) {
        return a(str);
    }

    @Override
    public final void onCreate(Bundle bundle) {
        setTheme(16973831);
        super.onCreate(bundle);
        x.a(getWindow());
        Intent intent = getIntent();
        this.G = (Intent) intent.getParcelableExtra("targetIntent");
        this.H = intent.getStringExtra("adSpaceName");
        if (this.G != null) {
            try {
                startActivity(this.G);
            } catch (ActivityNotFoundException e) {
                db.b(d, "Cannot launch Activity", e);
                this.G = null;
                finish();
            }
        } else {
            String stringExtra = intent.getStringExtra("url");
            if (stringExtra == null) {
                int intExtra = bundle != null ? bundle.getInt("frameIndex", -1) : -1;
                if (intExtra < 0) {
                    intExtra = intent.getIntExtra("frameIndex", 0);
                }
                FlurryAds flurryAds = FlurryAds.getInstance();
                if (flurryAds.X() != null) {
                    this.y = new bn(this, flurryAds, flurryAds.W(), flurryAds.X(), intExtra);
                    this.y.initLayout(this);
                    if (intExtra == 0) {
                        this.y.a("rendered", Collections.emptyMap());
                    }
                    setContentView(this.y);
                }
            } else {
                this.z = new FrameLayout(this);
                setContentView(this.z);
                if (a(stringExtra)) {
                    this.C = new ce(this);
                    b(stringExtra);
                } else {
                    this.A = new cl(this, stringExtra);
                    this.A.a(new f(this));
                    this.A.a(new y(this));
                    this.A.a(new bh(this));
                    this.z.addView(this.A);
                }
            }
        }
        if (this.H != null) {
            FlurryAds.getInstance().b(this.H, this.G != null);
        }
    }

    @Override
    public final void onStart() {
        super.onStart();
        if (FlurryAgent.w() != null) {
            FlurryAgent.onStartSession(this, FlurryAgent.w());
        } else {
            finish();
        }
    }

    @Override
    public final void onStop() {
        FlurryAgent.onEndSession(this);
        super.onStop();
    }

    @Override
    public final void onSaveInstanceState(Bundle bundle) {
        super.onSaveInstanceState(bundle);
        if (this.y != null) {
            bundle.putInt("frameIndex", this.y.N);
        }
    }

    @Override
    public final void onConfigurationChanged(Configuration configuration) {
        super.onConfigurationChanged(configuration);
    }

    @Override
    protected final void onRestart() {
        super.onRestart();
    }

    @Override
    protected final void onResume() {
        super.onResume();
        this.F = true;
        if (this.E != null) {
            this.E.show(0);
        }
    }

    @Override
    protected final void onPause() {
        super.onPause();
        this.F = false;
        if (this.C != null && this.C.isPlaying()) {
            this.C.pause();
        }
    }

    @Override
    protected final void onDestroy() {
        e();
        if (this.A != null) {
            this.A.destroy();
        }
        if (this.y != null) {
            this.y.stop();
        }
        if (isFinishing() && this.H != null) {
            FlurryAds.getInstance().j(this.H);
        }
        super.onDestroy();
    }

    @Override
    public final void onWindowFocusChanged(boolean z) {
        String str = "onWindowFocusChanged hasFocus = " + z;
        if (this.F && z && this.G != null) {
            finish();
        }
        super.onWindowFocusChanged(z);
    }

    @Override
    public final boolean onKeyUp(int i, KeyEvent keyEvent) {
        if (i == 4) {
            if (this.y != null) {
                this.y.a("adWillClose", Collections.emptyMap(), this.y.M, this.y.L, this.y.N, 0);
                return true;
            }
            if (this.C != null) {
                if (this.A != null) {
                    if (this.D) {
                        if (this.A.canGoBack()) {
                            this.A.goBack();
                            e();
                            return true;
                        }
                    } else {
                        e();
                        return true;
                    }
                }
            } else if (this.A != null && this.A.canGoBack()) {
                this.A.goBack();
                return true;
            }
        }
        return super.onKeyUp(i, keyEvent);
    }

    @Override
    public final boolean onError(MediaPlayer mediaPlayer, int i, int i2) {
        db.d(d, "error occurs during video playback");
        if (this.A != null) {
            if (this.D) {
                if (this.A.canGoBack()) {
                    this.A.goBack();
                    e();
                    return true;
                }
                finish();
                return true;
            }
            e();
            return true;
        }
        finish();
        return true;
    }

    @Override
    public final void onCompletion(MediaPlayer mediaPlayer) {
    }

    @Override
    public final void onPrepared(MediaPlayer mediaPlayer) {
        if (this.B != null && this.B.isShowing()) {
            this.B.dismiss();
        }
        if (this.C != null && this.F) {
            this.C.start();
        }
    }

    private static boolean a(String str) {
        String mimeTypeFromExtension;
        return (TextUtils.isEmpty(str) || (mimeTypeFromExtension = MimeTypeMap.getSingleton().getMimeTypeFromExtension(MimeTypeMap.getFileExtensionFromUrl(str))) == null || !mimeTypeFromExtension.startsWith("video/")) ? false : true;
    }

    private void b(String str) {
        if (!TextUtils.isEmpty(str) && this.C != null && this.z != null) {
            this.E = new MediaController(this);
            this.C.setOnPreparedListener(this);
            this.C.setOnCompletionListener(this);
            this.C.setOnErrorListener(this);
            this.C.setMediaController(this.E);
            this.C.setVideoURI(Uri.parse(str));
            this.z.addView(this.C, new FrameLayout.LayoutParams(-1, -1, 17));
            this.B = new ProgressDialog(this);
            this.B.setProgressStyle(0);
            this.B.setMessage("Loading...");
            this.B.setCancelable(true);
            this.B.show();
            if (this.A != null) {
                this.A.setVisibility(8);
            }
        }
    }

    private void e() {
        if (this.B != null) {
            if (this.B.isShowing()) {
                this.B.dismiss();
            }
            this.B = null;
        }
        if (this.A != null) {
            this.A.setVisibility(0);
        }
        if (this.C != null) {
            if (this.C.isPlaying()) {
                this.C.stopPlayback();
            }
            if (this.z != null) {
                this.z.removeView(this.C);
            }
            this.C = null;
        }
        this.D = false;
        this.E = null;
    }
}
