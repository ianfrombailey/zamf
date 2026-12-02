package com.tapjoy.mraid.view;

import android.R;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.content.res.TypedArray;
import android.graphics.Bitmap;
import android.media.MediaPlayer;
import android.net.ConnectivityManager;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.util.AttributeSet;
import android.util.DisplayMetrics;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewTreeObserver;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.JsResult;
import android.webkit.URLUtil;
import android.webkit.WebBackForwardList;
import android.webkit.WebChromeClient;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.ProgressBar;
import android.widget.RelativeLayout;
import android.widget.Toast;
import android.widget.VideoView;
import com.google.android.maps.MapActivity;
import com.google.android.maps.MapView;
import com.tapjoy.TapjoyHttpURLResponse;
import com.tapjoy.TapjoyLog;
import com.tapjoy.TapjoyURLConnection;
import com.tapjoy.TapjoyUtil;
import com.tapjoy.mraid.controller.Abstract;
import com.tapjoy.mraid.controller.Utility;
import com.tapjoy.mraid.listener.MraidViewListener;
import com.tapjoy.mraid.listener.Player;
import com.tapjoy.mraid.util.MraidPlayer;
import com.tapjoy.mraid.util.Utils;
import java.util.HashSet;
import java.util.TimerTask;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

public class MraidView extends WebView implements ViewTreeObserver.OnGlobalLayoutListener {
    public static final String ACTION_KEY = "action";
    private static final String AD_PATH = "AD_PATH";
    protected static final int BACKGROUND_ID = 101;
    private static final String CURRENT_FILE = "_current_file";
    public static final String DIMENSIONS = "expand_dimensions";
    private static final String ERROR_ACTION = "action";
    private static final String ERROR_MESSAGE = "message";
    private static final String EXPAND_PROPERTIES = "expand_properties";
    public static final String EXPAND_URL = "expand_url";
    private static final int MESSAGE_CLOSE = 1001;
    private static final int MESSAGE_EXPAND = 1004;
    private static final int MESSAGE_HIDE = 1002;
    private static final int MESSAGE_OPEN = 1006;
    private static final int MESSAGE_PLAY_AUDIO = 1008;
    private static final int MESSAGE_PLAY_VIDEO = 1007;
    private static final int MESSAGE_RAISE_ERROR = 1009;
    private static final int MESSAGE_RESIZE = 1000;
    private static final int MESSAGE_RESIZE_ORIENTATION = 1010;
    private static final int MESSAGE_SEND_EXPAND_CLOSE = 1005;
    private static final int MESSAGE_SHOW = 1003;
    public static final int MRAID_ID = 102;
    private static final String NO_CONNECTION_HTML = "<!DOCTYPE html PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\" \"http://www.w3.org/TR/html4/loose.dtd\"><html><head><meta http-equiv=\"Content-Type\" content=\"text/html; charset=ISO-8859-1\"><title>Connection not Established</title></head><h2>Connection Not Properly Established</h2><body></body></html>";
    protected static final int PLACEHOLDER_ID = 100;
    public static final String PLAYER_PROPERTIES = "player_properties";
    private static final String RESIZE_ALLOWOFFSCREEN = "resize_allowOffScreen";
    private static final String RESIZE_CUSTOMCLOSEPOSITION = "resize_customClosePostition";
    private static final String RESIZE_HEIGHT = "resize_height";
    private static final String RESIZE_WIDTH = "resize_width";
    private static final String RESIZE_X = "resize_x";
    private static final String RESIZE_Y = "resize_y";
    private static final String TAG = "MRAIDView";
    private static String mScriptPath;
    private static MraidPlayer player;
    private boolean bGotLayoutParams;
    private boolean bKeyboardOut;
    private boolean bPageFinished;
    private customCloseState closeButtonState = customCloseState.UNKNOWN;
    private Context ctx;
    private String initialExpandUrl = null;
    private boolean initialLoadUrl = true;
    private boolean isMraid = false;
    private int mContentViewHeight;
    private int mDefaultHeight;
    private int mDefaultWidth;
    private int mDefaultX;
    private int mDefaultY;
    private float mDensity;
    private GestureDetector mGestureDetector;
    private int mIndex;
    private int mInitLayoutHeight;
    private int mInitLayoutWidth;
    private MraidViewListener mListener;
    private String mLocalFilePath;
    private TimeOut mTimeOut;
    private Utility mUtilityController;
    private VIEW_STATE mViewState = VIEW_STATE.DEFAULT;
    private String mapAPIKey;
    private int originalRequestedOrientation;
    private PLACEMENT_TYPE placement;
    private ProgressBar progressBar;
    private final HashSet<String> registeredProtocols = new HashSet<>();
    private int lastScreenWidth = 0;
    private int lastScreenHeight = 0;
    private Thread orientationThread = null;
    private RelativeLayout videoRelativeLayout;
    private VideoView videoView;
    private WebChromeClient.CustomViewCallback videoViewCallback;
    private boolean viewDetached = false;
    private static int[] attrs = {R.attr.maxWidth, R.attr.maxHeight};
    private static final String[] videoFormats = {".mp4", ".3gp", ".mpg"};

    public enum Action {
        PLAY_AUDIO,
        PLAY_VIDEO
    }

    public static abstract class NewLocationReciever {
        public abstract void OnNewLocation(VIEW_STATE view_state);
    }

    public enum PLACEMENT_TYPE {
        INLINE,
        INTERSTITIAL
    }

    public enum VIEW_STATE {
        DEFAULT,
        RESIZED,
        EXPANDED,
        HIDDEN,
        LEFT_BEHIND,
        OPENED
    }

    public enum customCloseState {
        HIDDEN,
        OPEN,
        UNKNOWN
    }

    public MraidView(Context context, MraidViewListener listener) {
        super(context);
        setListener(listener);
        this.ctx = context;
        initialize();
    }

    public void setMapAPIKey(String key) {
        this.mapAPIKey = key;
    }

    public void setListener(MraidViewListener listener) {
        this.mListener = listener;
    }

    public void removeListener() {
        this.mListener = null;
    }

    public MraidView(Context context) {
        super(context);
        this.ctx = context;
        initialize();
    }

    public MraidView(Context context, String mapAPIKey) {
        super(context);
        if (!(context instanceof MapActivity)) {
            throw new IllegalArgumentException("MapActivity context required");
        }
        this.mapAPIKey = mapAPIKey;
        setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View arg0, MotionEvent evt) {
                return evt.getAction() == 2;
            }
        });
        this.ctx = context;
        initialize();
    }

    public MraidView(Context context, String mapAPIKey, MraidViewListener listener) {
        super(context);
        if (!(context instanceof MapActivity)) {
            throw new IllegalArgumentException("MapActivity context required");
        }
        this.mapAPIKey = mapAPIKey;
        setListener(listener);
        this.ctx = context;
        initialize();
    }

    public void setPlacementType(PLACEMENT_TYPE type) {
        if (type.equals(PLACEMENT_TYPE.INLINE) || type.equals(PLACEMENT_TYPE.INTERSTITIAL)) {
            this.placement = type;
        } else {
            TapjoyLog.d(TAG, "Incorrect placement type.");
        }
        if (type.equals(PLACEMENT_TYPE.INLINE)) {
            if (this.orientationThread == null || !this.orientationThread.isAlive()) {
                this.orientationThread = new Thread(new OrientationThread());
                this.orientationThread.start();
            }
        }
    }

    public PLACEMENT_TYPE getPlacementType() {
        return this.placement;
    }

    public void createCloseImageButton() {
        injectMraidJavaScript("window.mraidview.createCss();");
        TapjoyLog.d(TAG, "Creating close button.");
    }

    public void removeCloseImageButton() {
        injectMraidJavaScript("document.getElementById(\"closeButton\").style.visibility=\"hidden\";");
        TapjoyLog.d(TAG, "Removing close button.");
        this.closeButtonState = customCloseState.HIDDEN;
    }

    public void showCloseImageButton() {
        injectMraidJavaScript("document.getElementById(\"closeButton\").style.visibility=\"visible\";");
        TapjoyLog.d(TAG, "Showing close button.");
        this.closeButtonState = customCloseState.OPEN;
    }

    public customCloseState getCloseButtonState() {
        return this.closeButtonState;
    }

    public boolean isMraid() {
        return this.isMraid;
    }

    public void setMaxSize(int w, int h) {
        this.mUtilityController.setMaxSize(w, h);
    }

    public void registerProtocol(String protocol) {
        if (protocol != null) {
            this.registeredProtocols.add(protocol.toLowerCase());
        }
    }

    public void deregisterProtocol(String protocol) {
        if (protocol != null) {
            this.registeredProtocols.remove(protocol.toLowerCase());
        }
    }

    private boolean isRegisteredProtocol(Uri uri) {
        String scheme = uri.getScheme();
        if (scheme == null) {
            return false;
        }
        for (String protocol : this.registeredProtocols) {
            if (protocol.equalsIgnoreCase(scheme)) {
                return true;
            }
        }
        return false;
    }

    public void injectMraidJavaScript(String str) {
        if (str != null && this.isMraid) {
            super.loadUrl("javascript:" + str);
        }
    }

    @Override
    public void loadUrl(final String url) {
        ((Activity) this.ctx).runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (URLUtil.isValidUrl(url)) {
                    if (url.startsWith("javascript")) {
                        MraidView.super.loadUrl(url);
                        return;
                    } else {
                        new MraidHTTPTask().execute(url);
                        return;
                    }
                }
                MraidView.this.loadDataWithBaseURL(null, MraidView.NO_CONNECTION_HTML, "text/html", "utf-8", null);
            }
        });
    }

    public void loadUrlStandard(String url) {
        super.loadUrl(url);
    }

    public boolean hasMraidTag(String html) {
        Pattern ormma = Pattern.compile("<\\s*script[^>]+ormma\\.js");
        Pattern mraid = Pattern.compile("<\\s*script[^>]+mraid\\.js");
        Matcher mraidMatcher = mraid.matcher(html);
        Matcher ormmaMatcher = ormma.matcher(html);
        return mraidMatcher.find() || ormmaMatcher.find();
    }

    @Override
    public void loadDataWithBaseURL(String baseUrl, String data, String mimeType, String encoding, String historyUrl) {
        StringBuffer buffer = new StringBuffer();
        int htmlPresent = data.indexOf("<html>");
        this.isMraid = false;
        int start = data.indexOf("mraid.js");
        if (start < 0) {
            start = data.indexOf("ormma.js");
        }
        int send = start;
        int sstart = start;
        if (start > 0 && hasMraidTag(data)) {
            this.isMraid = true;
            for (int i = start; i >= 0; i--) {
                if (data.substring(i, i + 7).equals("<script")) {
                    sstart = i;
                    break;
                }
            }
            for (int i2 = 0; i2 < data.length(); i2++) {
                if (data.substring(start + i2, start + i2 + 2).equalsIgnoreCase("/>")) {
                    send = i2 + start + 2;
                    break;
                } else {
                    if (data.substring(start + i2, start + i2 + 9).equalsIgnoreCase("</script>")) {
                        send = i2 + start + 9;
                        break;
                    }
                }
            }
            if (htmlPresent < 0) {
                TapjoyLog.d(TAG, "wrapping fragment");
                buffer.append("<html>");
                buffer.append("<head>");
                buffer.append("<meta name='viewport' content='user-scalable=no initial-scale=1.0' />");
                buffer.append("<title>Advertisement</title>");
                buffer.append("</head>");
                buffer.append("<body style=\"margin:0; padding:0; overflow:hidden; background-color:transparent;\">");
                buffer.append("<div align=\"center\"> ");
                buffer.append(data.substring(0, sstart));
                buffer.append("<script type=text/javascript>");
                String bigString = this.mUtilityController.copyTextFromJarIntoString("js/mraid.js");
                if (bigString == null) {
                    bigString = TapjoyUtil.getMraidJsString();
                }
                buffer.append(bigString);
                buffer.append("</script>");
                buffer.append(data.substring(send));
            } else {
                int headStart = data.indexOf("<head>");
                if (headStart != -1) {
                    String bigString2 = this.mUtilityController.copyTextFromJarIntoString("js/mraid.js");
                    if (bigString2 == null) {
                        bigString2 = TapjoyUtil.getMraidJsString();
                    }
                    buffer.append(data.substring(0, headStart + 6));
                    buffer.append("<script type='text/javascript'>");
                    buffer.append(bigString2);
                    buffer.append("</script>");
                    buffer.append(data.substring(headStart + 6));
                }
            }
            TapjoyLog.d(TAG, "injected js/mraid.js");
        } else {
            buffer.append(data);
        }
        super.loadDataWithBaseURL(baseUrl, buffer.toString(), mimeType, encoding, historyUrl);
    }

    class TimeOut extends TimerTask {
        int mProgress = 0;
        int mCount = 0;

        TimeOut() {
        }

        @Override
        public void run() {
            int progress = MraidView.this.getProgress();
            if (progress == 100) {
                cancel();
            } else if (this.mProgress == progress) {
                this.mCount++;
                if (this.mCount == 3) {
                    try {
                        MraidView.this.stopLoading();
                    } catch (Exception e) {
                        TapjoyLog.w(MraidView.TAG, "error in stopLoading");
                        e.printStackTrace();
                    }
                    cancel();
                }
            }
            this.mProgress = progress;
        }
    }

    @Override
    public void clearView() {
        reset();
        super.clearView();
    }

    public void reset() {
        if (this.mViewState == VIEW_STATE.EXPANDED) {
            closeExpanded();
        } else if (this.mViewState == VIEW_STATE.RESIZED) {
            closeResized();
        }
        invalidate();
        this.mUtilityController.deleteOldAds();
        this.mUtilityController.stopAllListeners();
        resetLayout();
    }

    public MraidView(Context context, AttributeSet set) {
        super(context, set);
        initialize();
        TypedArray a = getContext().obtainStyledAttributes(set, attrs);
        int w = a.getDimensionPixelSize(0, -1);
        int h = a.getDimensionPixelSize(1, -1);
        if (w > 0 && h > 0) {
            this.mUtilityController.setMaxSize(w, h);
        }
        a.recycle();
    }

    private void repositionCloseButton(String position) {
        if (position != null) {
            String injection = null;
            if (position.equals("top-right")) {
                injection = "document.getElementById(\"closeButton\").style.right = 1;document.getElementById(\"closeButton\").style.top = 1;document.getElementById(\"closeButton\").style.bottom = mraid.getSize().height -36;document.getElementById(\"closeButton\").style.left = mraid.getSize().width -36";
            } else if (position.equals("top-center")) {
                injection = "document.getElementById(\"closeButton\").style.right = mraid.getSize().width/2 - 18;document.getElementById(\"closeButton\").style.top = 1;document.getElementById(\"closeButton\").style.bottom = mraid.getSize().height -36;document.getElementById(\"closeButton\").style.left = mraid.getSize().width/2 -18";
            } else if (position.equals("top-left")) {
                injection = "document.getElementById(\"closeButton\").style.right = mraid.getSize().width -36;document.getElementById(\"closeButton\").style.top = 1;document.getElementById(\"closeButton\").style.bottom = mraid.getSize().height -36;document.getElementById(\"closeButton\").style.left = 1";
            } else if (position.equals("center")) {
                injection = "document.getElementById(\"closeButton\").style.right = mraid.getSize().width/2 - 18;document.getElementById(\"closeButton\").style.top = mraid.getSize().height/2 -18;document.getElementById(\"closeButton\").style.bottom = mraid.getSize().height/2 -18;document.getElementById(\"closeButton\").style.left = mraid.getSize().width/2 -18";
            } else if (position.equals("bottom-right")) {
                injection = "document.getElementById(\"closeButton\").style.right = 1;document.getElementById(\"closeButton\").style.top = mraid.getSize().height -36;document.getElementById(\"closeButton\").style.bottom = 1;document.getElementById(\"closeButton\").style.left = mraid.getSize().width -36";
            } else if (position.equals("bottom-left")) {
                injection = "document.getElementById(\"closeButton\").style.left = 1;document.getElementById(\"closeButton\").style.bottom = 1;document.getElementById(\"closeButton\").style.right = mraid.getSize().width -36;document.getElementById(\"closeButton\").style.top = mraid.getSize().height-36;";
            } else if (position.equals("bottom-center")) {
                injection = "document.getElementById(\"closeButton\").style.bottom = 1;document.getElementById(\"closeButton\").style.right = mraid.getSize().width -36document.getElementById(\"closeButton\").style.right = mraid.getSize().width/2 -18;document.getElementById(\"closeButton\").style.top = mraid.getSize().height-36;";
            }
            if (injection != null) {
                injectMraidJavaScript(injection);
            } else {
                TapjoyLog.d(TAG, "Reposition of close button failed.");
            }
        }
    }

    private void closeWindow() {
        if (this.mListener != null) {
            this.mListener.onClose();
        }
        ViewGroup vg = (ViewGroup) getParent();
        vg.removeView(this);
    }

    private Handler mHandler = new Handler() {
        @Override
        public void handleMessage(Message msg) {
            Bundle data = msg.getData();
            switch (msg.what) {
                case 1000:
                    ViewGroup.MarginLayoutParams lp = (ViewGroup.MarginLayoutParams) MraidView.this.getLayoutParams();
                    if (lp != null) {
                        MraidView.this.removeCloseImageButton();
                        MraidView.this.mViewState = VIEW_STATE.RESIZED;
                        lp.height = data.getInt(MraidView.RESIZE_HEIGHT, lp.height);
                        lp.width = data.getInt(MraidView.RESIZE_WIDTH, lp.width);
                        lp.leftMargin = data.getInt(MraidView.RESIZE_X, lp.leftMargin);
                        lp.topMargin = data.getInt(MraidView.RESIZE_Y, lp.topMargin);
                        MraidView.this.injectMraidJavaScript("window.mraidview.fireChangeEvent({ state: 'resized', size: { width: " + lp.width + ", height: " + lp.height + ", x: " + lp.leftMargin + ", y: " + lp.topMargin + "}});");
                        MraidView.this.requestLayout();
                        MraidView.this.repositionCloseButton(data.getString(MraidView.RESIZE_CUSTOMCLOSEPOSITION));
                        MraidView.this.showCloseImageButton();
                    }
                    if (MraidView.this.mListener != null) {
                        MraidView.this.mListener.onResize();
                    }
                    break;
                case 1001:
                    switch (MraidView.this.mViewState) {
                        case RESIZED:
                            MraidView.this.closeResized();
                            break;
                        case EXPANDED:
                            MraidView.this.closeExpanded();
                            break;
                        case DEFAULT:
                            if (MraidView.this.placement != PLACEMENT_TYPE.INLINE) {
                                MraidView.this.closeWindow();
                            }
                            break;
                    }
                    break;
                case 1002:
                    MraidView.this.setVisibility(4);
                    MraidView.this.injectMraidJavaScript("window.mraidview.fireChangeEvent({ state: 'hidden' });");
                    break;
                case MraidView.MESSAGE_SHOW /* 1003 */:
                    MraidView.this.injectMraidJavaScript("window.mraidview.fireChangeEvent({ state: 'default' });");
                    MraidView.this.setVisibility(0);
                    break;
                case MraidView.MESSAGE_EXPAND /* 1004 */:
                    MraidView.this.doExpand(data);
                    break;
                case MraidView.MESSAGE_SEND_EXPAND_CLOSE /* 1005 */:
                    if (MraidView.this.mListener != null) {
                        MraidView.this.mListener.onExpandClose();
                    }
                    break;
                case MraidView.MESSAGE_OPEN /* 1006 */:
                    MraidView.this.mViewState = VIEW_STATE.LEFT_BEHIND;
                    break;
                case MraidView.MESSAGE_PLAY_VIDEO /* 1007 */:
                    MraidView.this.playVideoImpl(data);
                    break;
                case MraidView.MESSAGE_PLAY_AUDIO /* 1008 */:
                    MraidView.this.playAudioImpl(data);
                    break;
                case MraidView.MESSAGE_RAISE_ERROR /* 1009 */:
                    String strMsg = data.getString("message");
                    String action = data.getString("action");
                    MraidView.this.injectMraidJavaScript("window.mraidview.fireErrorEvent(\"" + strMsg + "\", \"" + action + "\")");
                    break;
                case MraidView.MESSAGE_RESIZE_ORIENTATION /* 1010 */:
                    ViewGroup.MarginLayoutParams lp2 = (ViewGroup.MarginLayoutParams) MraidView.this.getLayoutParams();
                    if (lp2 != null) {
                        MraidView.this.removeCloseImageButton();
                        lp2.height = data.getInt(MraidView.RESIZE_HEIGHT, lp2.height);
                        lp2.width = data.getInt(MraidView.RESIZE_WIDTH, lp2.width);
                        String injection = "window.mraidview.fireChangeEvent({ state: '" + MraidView.this.getState() + "', size: { width: " + ((int) (lp2.width / MraidView.this.mDensity)) + ", height: " + ((int) (lp2.height / MraidView.this.mDensity)) + "}});";
                        TapjoyLog.i(MraidView.TAG, "resize: injection: " + injection);
                        MraidView.this.injectMraidJavaScript(injection);
                        MraidView.this.requestLayout();
                        MraidView.this.repositionCloseButton(data.getString(MraidView.RESIZE_CUSTOMCLOSEPOSITION));
                        if (MraidView.this.placement != PLACEMENT_TYPE.INLINE && MraidView.this.closeButtonState == customCloseState.OPEN) {
                            MraidView.this.showCloseImageButton();
                        }
                    }
                    if (MraidView.this.mListener != null) {
                        MraidView.this.mListener.onResize();
                    }
                    break;
            }
            super.handleMessage(msg);
        }
    };

    private FrameLayout changeContentArea(Abstract.Dimensions d) {
        FrameLayout contentView = (FrameLayout) getRootView().findViewById(R.id.content);
        ViewGroup parent = (ViewGroup) getParent();
        FrameLayout.LayoutParams fl = new FrameLayout.LayoutParams(d.width, d.height);
        fl.topMargin = d.x;
        fl.leftMargin = d.y;
        int count = parent.getChildCount();
        int index = 0;
        while (index < count && parent.getChildAt(index) != this) {
            index++;
        }
        this.mIndex = index;
        FrameLayout placeHolder = new FrameLayout(getContext());
        placeHolder.setId(100);
        ViewGroup.LayoutParams lp = new ViewGroup.LayoutParams(getWidth(), getHeight());
        parent.addView(placeHolder, index, lp);
        parent.removeView(this);
        FrameLayout backGround = new FrameLayout(getContext());
        backGround.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View arg0, MotionEvent arg1) {
                TapjoyLog.i(MraidView.TAG, "background touch called");
                return true;
            }
        });
        FrameLayout.LayoutParams bgfl = new FrameLayout.LayoutParams(-1, -1);
        backGround.setId(BACKGROUND_ID);
        backGround.setPadding(d.x, d.y, 0, 0);
        backGround.addView(this, fl);
        contentView.addView(backGround, bgfl);
        return backGround;
    }

    WebViewClient mWebViewClient = new WebViewClient() {
        @Override
        public void onPageStarted(WebView view, String url, Bitmap favicon) {
            if (MraidView.this.mListener != null) {
                MraidView.this.mListener.onPageStarted(view, url, favicon);
            }
        }

        @Override
        public void onReceivedError(WebView view, int errorCode, String description, String failingUrl) {
            if (MraidView.this.mListener != null) {
                MraidView.this.mListener.onReceivedError(view, errorCode, description, failingUrl);
            }
            TapjoyLog.d(MraidView.TAG, "error:" + description);
            super.onReceivedError(view, errorCode, description, failingUrl);
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            if (MraidView.this.mListener != null) {
                MraidView.this.mListener.onPageFinished(view, url);
            }
            MraidView.this.mDefaultHeight = (int) (MraidView.this.getHeight() / MraidView.this.mDensity);
            MraidView.this.mDefaultWidth = (int) (MraidView.this.getWidth() / MraidView.this.mDensity);
            MraidView.this.mUtilityController.init(MraidView.this.mDensity);
            MraidView.this.createCloseImageButton();
            if (MraidView.this.placement == PLACEMENT_TYPE.INLINE) {
                MraidView.this.removeCloseImageButton();
            }
        }

        @Override
        public boolean shouldOverrideUrlLoading(WebView view, String url) {
            boolean zShouldOverrideUrlLoading = true;
            TapjoyLog.i(MraidView.TAG, "shouldOverrideUrlLoading: " + url);
            if (MraidView.this.mListener != null && MraidView.this.mListener.shouldOverrideUrlLoading(view, url)) {
                return true;
            }
            Uri uri = Uri.parse(url);
            try {
                if (url.startsWith("mraid")) {
                    zShouldOverrideUrlLoading = super.shouldOverrideUrlLoading(view, url);
                } else if (url.startsWith("tel:")) {
                    Intent intent = new Intent("android.intent.action.DIAL", Uri.parse(url));
                    intent.addFlags(268435456);
                    MraidView.this.getContext().startActivity(intent);
                } else if (url.startsWith("mailto:")) {
                    Intent intent2 = new Intent("android.intent.action.VIEW", Uri.parse(url));
                    intent2.addFlags(268435456);
                    MraidView.this.getContext().startActivity(intent2);
                } else {
                    Intent intent3 = new Intent();
                    intent3.setAction("android.intent.action.VIEW");
                    intent3.setData(uri);
                    intent3.addFlags(268435456);
                    MraidView.this.getContext().startActivity(intent3);
                }
                return zShouldOverrideUrlLoading;
            } catch (Exception e) {
                try {
                    Intent intent4 = new Intent();
                    intent4.setAction("android.intent.action.VIEW");
                    intent4.setData(uri);
                    intent4.addFlags(268435456);
                    MraidView.this.getContext().startActivity(intent4);
                    return zShouldOverrideUrlLoading;
                } catch (Exception e2) {
                    return false;
                }
            }
        }

        @Override
        public void onLoadResource(WebView view, String url) {
        }
    };

    WebChromeClient mWebChromeClient = new WebChromeClient() {
        @Override
        public boolean onJsAlert(WebView view, String url, String message, JsResult result) {
            TapjoyLog.d(MraidView.TAG, message);
            return false;
        }

        @Override
        public void onCloseWindow(WebView w) {
            super.onCloseWindow(w);
            MraidView.this.closeWindow();
        }

        @Override
        public void onShowCustomView(View view, WebChromeClient.CustomViewCallback callback) {
            TapjoyLog.i(MraidView.TAG, "-- onShowCustomView --");
            super.onShowCustomView(view, callback);
            MraidView.this.videoViewCallback = callback;
            if (view instanceof FrameLayout) {
                FrameLayout frame = (FrameLayout) view;
                if ((frame.getFocusedChild() instanceof VideoView) && (MraidView.this.ctx instanceof Activity)) {
                    Activity activity = (Activity) MraidView.this.ctx;
                    MraidView.this.videoView = (VideoView) frame.getFocusedChild();
                    frame.removeView(MraidView.this.videoView);
                    if (MraidView.this.videoRelativeLayout == null) {
                        MraidView.this.videoRelativeLayout = new RelativeLayout(MraidView.this.ctx);
                        MraidView.this.videoRelativeLayout.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));
                        MraidView.this.videoRelativeLayout.setBackgroundColor(-16777216);
                    }
                    RelativeLayout.LayoutParams layoutParams = new RelativeLayout.LayoutParams(-1, -1);
                    layoutParams.addRule(13);
                    MraidView.this.videoView.setLayoutParams(layoutParams);
                    MraidView.this.progressBar = new ProgressBar(MraidView.this.ctx, null, R.attr.progressBarStyleLarge);
                    MraidView.this.progressBar.setVisibility(0);
                    RelativeLayout.LayoutParams progressParams = new RelativeLayout.LayoutParams(-2, -2);
                    progressParams.addRule(13);
                    MraidView.this.progressBar.setLayoutParams(progressParams);
                    MraidView.this.videoRelativeLayout.addView(MraidView.this.videoView);
                    MraidView.this.videoRelativeLayout.addView(MraidView.this.progressBar);
                    activity.getWindow().addContentView(MraidView.this.videoRelativeLayout, new ViewGroup.LayoutParams(-1, -1));
                    new Thread(new VideoLoadingThread()).start();
                    MraidView.this.setVisibility(8);
                    MraidView.this.videoView.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
                        @Override
                        public void onPrepared(MediaPlayer mp) {
                            TapjoyLog.i(MraidView.TAG, "** ON PREPARED **");
                            TapjoyLog.i(MraidView.TAG, "isPlaying: " + mp.isPlaying());
                            if (!mp.isPlaying()) {
                                mp.start();
                            }
                        }
                    });
                    MraidView.this.videoView.setOnCompletionListener(new MediaPlayer.OnCompletionListener() {
                        @Override
                        public void onCompletion(MediaPlayer mp) {
                            TapjoyLog.i(MraidView.TAG, "** ON COMPLETION **");
                            MraidView.this.videoViewCleanup();
                        }
                    });
                    MraidView.this.videoView.setOnErrorListener(new MediaPlayer.OnErrorListener() {
                        @Override
                        public boolean onError(MediaPlayer mp, int what, int extra) {
                            TapjoyLog.i(MraidView.TAG, "** ON ERROR **");
                            MraidView.this.videoViewCleanup();
                            return false;
                        }
                    });
                    MraidView.this.videoView.start();
                }
            }
        }

        @Override
        public void onHideCustomView() {
            super.onHideCustomView();
        }

        @Override
        public boolean onConsoleMessage(ConsoleMessage consoleMessage) {
            return MraidView.this.mListener != null ? MraidView.this.mListener.onConsoleMessage(consoleMessage) : super.onConsoleMessage(consoleMessage);
        }
    };

    private void doExpand(Bundle data) {
        if (this.mViewState != VIEW_STATE.EXPANDED) {
            Abstract.Dimensions d = (Abstract.Dimensions) data.getParcelable(DIMENSIONS);
            String url = data.getString(EXPAND_URL);
            Abstract.Properties p = (Abstract.Properties) data.getParcelable(EXPAND_PROPERTIES);
            if (URLUtil.isValidUrl(url)) {
                loadUrl(url);
            }
            FrameLayout backGround = changeContentArea(d);
            if (p.useBackground) {
                int color = p.backgroundColor | (((int) (p.backgroundOpacity * 255.0f)) * 268435456);
                backGround.setBackgroundColor(color);
            }
            if (!p.useCustomClose) {
                showCloseImageButton();
            }
            String injection = "window.mraidview.fireChangeEvent({ state: 'expanded', size: { width: " + ((int) (d.width / this.mDensity)) + ", height: " + ((int) (d.height / this.mDensity)) + ",x:0,y:0} });";
            TapjoyLog.d(TAG, "doExpand: injection: " + injection);
            injectMraidJavaScript(injection);
            this.mViewState = VIEW_STATE.EXPANDED;
            checkForOrientationChange();
            if (this.mListener != null) {
                this.mListener.onExpand();
            }
        }
    }

    private void closeResized() {
        this.mViewState = VIEW_STATE.DEFAULT;
        if (this.mListener != null) {
            this.mListener.onResizeClose();
        }
        String injection = "window.mraidview.fireChangeEvent({ state: 'default', size: { width: " + this.mDefaultWidth + ", height: " + this.mDefaultHeight + ", x:0,y:0}});";
        TapjoyLog.d(TAG, "closeResized: injection: " + injection);
        injectMraidJavaScript(injection);
        repositionCloseButton("top-right");
        resetLayout();
    }

    public boolean videoPlaying() {
        return this.videoView != null;
    }

    public void videoViewCleanup() {
        if (this.videoRelativeLayout != null) {
            ((ViewGroup) this.videoRelativeLayout.getParent()).removeView(this.videoRelativeLayout);
            this.videoRelativeLayout.setVisibility(8);
            this.videoRelativeLayout = null;
        }
        try {
            if (this.videoView != null) {
                this.videoView.stopPlayback();
            }
            if (this.videoViewCallback != null) {
                this.videoViewCallback.onCustomViewHidden();
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        this.videoView = null;
        this.videoViewCallback = null;
        if (this != null) {
            setVisibility(0);
        }
        loadUrl("javascript:try{Tapjoy.AdUnit.dispatchEvent('videoend')}catch(e){}");
    }

    @SuppressLint({"SetJavaScriptEnabled"})
    public void initialize() {
        setPlacementType(PLACEMENT_TYPE.INTERSTITIAL);
        setScrollContainer(false);
        setVerticalScrollBarEnabled(false);
        setHorizontalScrollBarEnabled(false);
        this.mGestureDetector = new GestureDetector(new ScrollEater());
        setBackgroundColor(0);
        DisplayMetrics metrics = new DisplayMetrics();
        WindowManager wm = (WindowManager) getContext().getSystemService(Context.WINDOW_SERVICE);
        wm.getDefaultDisplay().getMetrics(metrics);
        this.mDensity = metrics.density;
        this.bPageFinished = false;
        if (getSettings() != null) {
            getSettings().setJavaScriptEnabled(true);
            getSettings().setPluginsEnabled(true);
        }
        this.mUtilityController = new Utility(this, getContext());
        addJavascriptInterface(this.mUtilityController, "MRAIDUtilityControllerBridge");
        setWebViewClient(this.mWebViewClient);
        setWebChromeClient(this.mWebChromeClient);
        setScriptPath();
        this.mContentViewHeight = getContentViewHeight();
        if (getViewTreeObserver() != null) {
            getViewTreeObserver().addOnGlobalLayoutListener(this);
        }
        WindowManager windowManager = (WindowManager) getContext().getSystemService(Context.WINDOW_SERVICE);
        this.lastScreenWidth = windowManager.getDefaultDisplay().getWidth();
        this.lastScreenHeight = windowManager.getDefaultDisplay().getHeight();
        this.originalRequestedOrientation = ((Activity) getContext()).getRequestedOrientation();
    }

    private class OrientationThread implements Runnable {
        public OrientationThread() {
        }

        @Override
        public void run() {
            while (!MraidView.this.viewDetached) {
                try {
                    Thread.sleep(250L);
                    MraidView.this.checkForOrientationChange();
                } catch (Exception e) {
                }
            }
        }
    }

    private class VideoLoadingThread implements Runnable {
        public VideoLoadingThread() {
        }

        @Override
        public void run() {
            int elapsed = 0;
            while (MraidView.this.videoView != null && !MraidView.this.videoView.isPlaying()) {
                try {
                    Thread.sleep(50L);
                    elapsed += 50;
                    if (elapsed >= 10000) {
                        break;
                    }
                } catch (Exception e) {
                }
            }
            ((Activity) MraidView.this.ctx).runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (MraidView.this.progressBar != null) {
                        MraidView.this.progressBar.setVisibility(8);
                    }
                    new Thread(new VideoRunningThread()).start();
                }
            });
        }

        private class VideoRunningThread implements Runnable {
            private boolean playing = false;

            public VideoRunningThread() {
            }

            @Override
            public void run() {
                while (MraidView.this.videoView != null) {
                    try {
                        Thread.sleep(100L);
                        if (this.playing != MraidView.this.videoView.isPlaying()) {
                            this.playing = MraidView.this.videoView.isPlaying();
                            String eventName = this.playing ? "videoplay" : "videopause";
                            MraidView.this.loadUrl("javascript:try{Tapjoy.AdUnit.dispatchEvent('" + eventName + "')}catch(e){}");
                        }
                    } catch (Exception e) {
                    }
                }
            }
        }
    }

    private void checkForOrientationChange() {
        WindowManager windowManager = (WindowManager) getContext().getSystemService(Context.WINDOW_SERVICE);
        int screenWidth = windowManager.getDefaultDisplay().getWidth();
        int screenHeight = windowManager.getDefaultDisplay().getHeight();
        if (screenWidth != this.lastScreenWidth || screenHeight != this.lastScreenHeight) {
            if ((getPlacementType() == PLACEMENT_TYPE.INLINE && getViewState() == VIEW_STATE.EXPANDED) || getPlacementType() == PLACEMENT_TYPE.INTERSTITIAL) {
                resizeOrientation(screenWidth, screenHeight, "top-right", true);
            }
        }
    }

    public void addJavascriptObject(Object obj, String name) {
        addJavascriptInterface(obj, name);
    }

    private int getContentViewHeight() {
        View contentView = getRootView().findViewById(R.id.content);
        if (contentView != null) {
            return contentView.getHeight();
        }
        return -1;
    }

    private synchronized void setScriptPath() {
        TapjoyLog.d(TAG, " paths" + mScriptPath);
        if (mScriptPath == null) {
            mScriptPath = this.mUtilityController.copyTextFromJarIntoAssetDir("/js/mraid.js", "js/mraid.js");
        }
    }

    protected synchronized void closeExpanded() {
        resetContents();
        String injection = "window.mraidview.fireChangeEvent({ state: 'default', size: { width: " + this.mDefaultWidth + ", height: " + this.mDefaultHeight + "}});";
        TapjoyLog.d(TAG, "closeExpanded: injection: " + injection);
        injectMraidJavaScript(injection);
        this.mViewState = VIEW_STATE.DEFAULT;
        this.mHandler.sendEmptyMessage(MESSAGE_SEND_EXPAND_CLOSE);
        setVisibility(0);
        removeCloseImageButton();
        ((Activity) getContext()).setRequestedOrientation(this.originalRequestedOrientation);
    }

    protected void closeOpened(View openedFrame) {
        ((ViewGroup) ((Activity) getContext()).getWindow().getDecorView()).removeView(openedFrame);
        requestLayout();
    }

    public VIEW_STATE getViewState() {
        return this.mViewState;
    }

    public String getState() {
        return this.mViewState.toString().toLowerCase();
    }

    public void resize(int width, int height, int offsetX, int offsetY, String customClosePosition, boolean allowOffScreen) {
        Message msg = this.mHandler.obtainMessage(1000);
        Bundle data = new Bundle();
        data.putInt(RESIZE_WIDTH, width);
        data.putInt(RESIZE_HEIGHT, height);
        data.putInt(RESIZE_X, offsetX);
        data.putInt(RESIZE_Y, offsetY);
        data.putBoolean(RESIZE_ALLOWOFFSCREEN, allowOffScreen);
        data.putString(RESIZE_CUSTOMCLOSEPOSITION, customClosePosition);
        msg.setData(data);
        this.mHandler.sendMessage(msg);
    }

    public void resizeOrientation(int width, int height, String customClosePosition, boolean allowOffScreen) {
        this.lastScreenWidth = width;
        this.lastScreenHeight = height;
        TapjoyLog.i(TAG, "resizeOrientation to dimensions: " + width + "x" + height);
        Message msg = this.mHandler.obtainMessage(MESSAGE_RESIZE_ORIENTATION);
        Bundle data = new Bundle();
        data.putInt(RESIZE_WIDTH, width);
        data.putInt(RESIZE_HEIGHT, height);
        data.putBoolean(RESIZE_ALLOWOFFSCREEN, allowOffScreen);
        data.putString(RESIZE_CUSTOMCLOSEPOSITION, customClosePosition);
        msg.setData(data);
        this.mHandler.sendMessage(msg);
    }

    public void close() {
        this.mHandler.sendEmptyMessage(1001);
    }

    public void hide() {
        this.mHandler.sendEmptyMessage(1002);
    }

    public void show() {
        this.mHandler.sendEmptyMessage(MESSAGE_SHOW);
    }

    public ConnectivityManager getConnectivityManager() {
        return (ConnectivityManager) getContext().getSystemService(Context.CONNECTIVITY_SERVICE);
    }

    public void expand(Abstract.Dimensions dimensions, String URL, Abstract.Properties properties) {
        Message msg = this.mHandler.obtainMessage(MESSAGE_EXPAND);
        Bundle data = new Bundle();
        data.putParcelable(DIMENSIONS, dimensions);
        data.putString(EXPAND_URL, URL);
        data.putParcelable(EXPAND_PROPERTIES, properties);
        msg.setData(data);
        this.mHandler.sendMessage(msg);
    }

    public void open(String url, boolean back, boolean forward, boolean refresh) {
        boolean isVideo = false;
        String videoURL = null;
        if (checkForVideo(url)) {
            isVideo = true;
            videoURL = url;
        } else {
            TapjoyHttpURLResponse response = new TapjoyURLConnection().getRedirectFromURL(url);
            TapjoyLog.i(TAG, "redirect: " + response.redirectURL + ", " + response.statusCode);
            if (response != null && response.redirectURL != null && response.redirectURL.length() > 0 && checkForVideo(response.redirectURL)) {
                isVideo = true;
                videoURL = response.redirectURL;
            }
        }
        if (isVideo) {
            initAndPlayVideo(videoURL);
            return;
        }
        TapjoyLog.d(TAG, "Mraid Browser open:" + url);
        Intent i = new Intent(getContext(), Browser.class);
        i.putExtra(Browser.URL_EXTRA, url);
        i.putExtra(Browser.SHOW_BACK_EXTRA, back);
        i.putExtra(Browser.SHOW_FORWARD_EXTRA, forward);
        i.putExtra(Browser.SHOW_REFRESH_EXTRA, refresh);
        i.addFlags(268435456);
        getContext().startActivity(i);
    }

    private void initAndPlayVideo(String url) {
        Abstract.Dimensions d = new Abstract.Dimensions();
        d.x = 0;
        d.y = 0;
        d.width = getWidth();
        d.height = getHeight();
        playVideo(url, false, true, true, false, d, Abstract.FULL_SCREEN, Abstract.EXIT);
    }

    private static boolean checkForVideo(String url) {
        String[] arr$ = videoFormats;
        for (String i : arr$) {
            if (url.endsWith(i)) {
                return true;
            }
        }
        return false;
    }

    public void setOrientationProperties(boolean allowOrientationChange, String forceOrientation) {
        int requestedOrientation = -1;
        if (!allowOrientationChange) {
            requestedOrientation = forceOrientation.equals("landscape") ? 0 : 1;
        }
        ((Activity) getContext()).setRequestedOrientation(requestedOrientation);
    }

    public void openMap(String POI, boolean fullscreen) {
        TapjoyLog.d(TAG, "Opening Map Url " + POI);
        String POI2 = Utils.convert(POI.trim());
        if (fullscreen) {
            try {
                Intent mapIntent = new Intent("android.intent.action.VIEW", Uri.parse(POI2));
                mapIntent.setFlags(268435456);
                getContext().startActivity(mapIntent);
                return;
            } catch (ActivityNotFoundException e) {
                e.printStackTrace();
                return;
            }
        }
        if (this.mapAPIKey != null) {
            try {
                MapView mapView = new MapView(getContext(), this.mapAPIKey);
                mapView.setBuiltInZoomControls(true);
                return;
            } catch (Exception e2) {
                e2.printStackTrace();
                return;
            }
        }
        Toast.makeText(getContext(), "Error: no Google Maps API Key provided for embedded map", 1).show();
    }

    public void playAudioImpl(Bundle data) {
        Abstract.PlayerProperties properties = (Abstract.PlayerProperties) data.getParcelable(PLAYER_PROPERTIES);
        String url = data.getString(EXPAND_URL);
        MraidPlayer audioPlayer = getPlayer();
        audioPlayer.setPlayData(properties, url);
        audioPlayer.setLayoutParams(new ViewGroup.LayoutParams(1, 1));
        ((ViewGroup) getParent()).addView(audioPlayer);
        audioPlayer.playAudio();
    }

    public void playAudio(String url, boolean autoPlay, boolean controls, boolean loop, boolean position, String startStyle, String stopStyle) {
        Abstract.PlayerProperties properties = new Abstract.PlayerProperties();
        properties.setProperties(false, autoPlay, controls, position, loop, startStyle, stopStyle);
        Bundle data = new Bundle();
        data.putString("action", Action.PLAY_AUDIO.toString());
        data.putString(EXPAND_URL, url);
        data.putParcelable(PLAYER_PROPERTIES, properties);
        if (properties.isFullScreen()) {
            try {
                Intent intent = new Intent(getContext(), ActionHandler.class);
                intent.putExtras(data);
                getContext().startActivity(intent);
                return;
            } catch (ActivityNotFoundException e) {
                e.printStackTrace();
                return;
            }
        }
        Message msg = this.mHandler.obtainMessage(MESSAGE_PLAY_AUDIO);
        msg.setData(data);
        this.mHandler.sendMessage(msg);
    }

    public void playVideoImpl(Bundle data) {
        Abstract.PlayerProperties properties = (Abstract.PlayerProperties) data.getParcelable(PLAYER_PROPERTIES);
        Abstract.Dimensions d = (Abstract.Dimensions) data.getParcelable(DIMENSIONS);
        String url = data.getString(EXPAND_URL);
        MraidPlayer videoPlayer = getPlayer();
        videoPlayer.setPlayData(properties, url);
        FrameLayout.LayoutParams fl = new FrameLayout.LayoutParams(d.width, d.height);
        fl.topMargin = d.x;
        fl.leftMargin = d.y;
        videoPlayer.setLayoutParams(fl);
        FrameLayout backGround = new FrameLayout(getContext());
        backGround.setId(BACKGROUND_ID);
        backGround.setPadding(d.x, d.y, 0, 0);
        FrameLayout contentView = (FrameLayout) getRootView().findViewById(R.id.content);
        contentView.addView(backGround, new FrameLayout.LayoutParams(-1, -1));
        backGround.addView(videoPlayer);
        setVisibility(4);
        videoPlayer.setListener(new Player() {
            @Override
            public void onPrepared() {
            }

            @Override
            public void onError() {
                onComplete();
            }

            @Override
            public void onComplete() {
                FrameLayout background = (FrameLayout) MraidView.this.getRootView().findViewById(MraidView.BACKGROUND_ID);
                ((ViewGroup) background.getParent()).removeView(background);
                MraidView.this.setVisibility(0);
            }
        });
        videoPlayer.playVideo();
    }

    public void playVideo(String url, boolean audioMuted, boolean autoPlay, boolean controls, boolean loop, Abstract.Dimensions d, String startStyle, String stopStyle) {
        Message msg = this.mHandler.obtainMessage(MESSAGE_PLAY_VIDEO);
        Abstract.PlayerProperties properties = new Abstract.PlayerProperties();
        properties.setProperties(audioMuted, autoPlay, controls, false, loop, startStyle, stopStyle);
        Bundle data = new Bundle();
        data.putString(EXPAND_URL, url);
        data.putString("action", Action.PLAY_VIDEO.toString());
        data.putParcelable(PLAYER_PROPERTIES, properties);
        if (d != null) {
            data.putParcelable(DIMENSIONS, d);
        }
        if (properties.isFullScreen()) {
            try {
                Intent intent = new Intent(getContext(), ActionHandler.class);
                intent.putExtras(data);
                intent.setFlags(268435456);
                getContext().startActivity(intent);
                return;
            } catch (ActivityNotFoundException e) {
                e.printStackTrace();
                return;
            }
        }
        if (d != null) {
            msg.setData(data);
            this.mHandler.sendMessage(msg);
        }
    }

    public void resetContents() {
        ViewGroup parent;
        FrameLayout contentView = (FrameLayout) getRootView().findViewById(R.id.content);
        FrameLayout placeHolder = (FrameLayout) getRootView().findViewById(100);
        FrameLayout background = (FrameLayout) getRootView().findViewById(BACKGROUND_ID);
        background.removeView(this);
        contentView.removeView(background);
        resetLayout();
        if (placeHolder != null && (parent = (ViewGroup) placeHolder.getParent()) != null) {
            parent.addView(this, this.mIndex);
            parent.removeView(placeHolder);
            parent.invalidate();
        }
    }

    private void resetLayout() {
        ViewGroup.LayoutParams lp = getLayoutParams();
        if (this.bGotLayoutParams) {
            lp.height = this.mInitLayoutHeight;
            lp.width = this.mInitLayoutWidth;
        }
        setVisibility(0);
        requestLayout();
    }

    public boolean isPageFinished() {
        return this.bPageFinished;
    }

    @Override
    public void onGlobalLayout() {
        boolean state = this.bKeyboardOut;
        if (!this.bKeyboardOut && this.mContentViewHeight >= 0 && getContentViewHeight() >= 0 && this.mContentViewHeight != getContentViewHeight()) {
            state = true;
            injectMraidJavaScript("window.mraidview.fireChangeEvent({ keyboardState: true});");
        }
        if (this.bKeyboardOut && this.mContentViewHeight >= 0 && getContentViewHeight() >= 0 && this.mContentViewHeight == getContentViewHeight()) {
            state = false;
            injectMraidJavaScript("window.mraidview.fireChangeEvent({ keyboardState: false});");
        }
        if (this.mContentViewHeight < 0) {
            this.mContentViewHeight = getContentViewHeight();
        }
        this.bKeyboardOut = state;
    }

    public String getSize() {
        return "{ width: " + ((int) Math.ceil(getWidth() / this.mDensity)) + ", height: " + ((int) Math.ceil(getHeight() / this.mDensity)) + "}";
    }

    @Override
    protected void onAttachedToWindow() {
        if (!this.bGotLayoutParams) {
            ViewGroup.LayoutParams lp = getLayoutParams();
            this.mInitLayoutHeight = lp.height;
            this.mInitLayoutWidth = lp.width;
            this.bGotLayoutParams = true;
        }
        this.viewDetached = false;
        if (this.orientationThread == null || !this.orientationThread.isAlive()) {
            this.orientationThread = new Thread(new OrientationThread());
            this.orientationThread.start();
        }
        super.onAttachedToWindow();
    }

    @Override
    public WebBackForwardList saveState(Bundle outState) {
        return super.saveState(outState);
    }

    @Override
    public WebBackForwardList restoreState(Bundle savedInstanceState) {
        return super.restoreState(savedInstanceState);
    }

    class ScrollEater extends GestureDetector.SimpleOnGestureListener {
        ScrollEater() {
        }

        @Override
        public boolean onScroll(MotionEvent e1, MotionEvent e2, float distanceX, float distanceY) {
            return true;
        }
    }

    public void raiseError(String strMsg, String action) {
        Message msg = this.mHandler.obtainMessage(MESSAGE_RAISE_ERROR);
        Bundle data = new Bundle();
        data.putString("message", strMsg);
        data.putString("action", action);
        msg.setData(data);
        this.mHandler.sendMessage(msg);
    }

    public boolean isExpanded() {
        return this.mViewState == VIEW_STATE.EXPANDED;
    }

    @Override
    protected void onDetachedFromWindow() {
        this.viewDetached = true;
        this.mUtilityController.stopAllListeners();
        try {
            if (this.videoView != null) {
                this.videoView.stopPlayback();
            }
            if (this.videoViewCallback != null) {
                this.videoViewCallback.onCustomViewHidden();
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        super.onDetachedFromWindow();
    }

    MraidPlayer getPlayer() {
        if (player != null) {
            player.releasePlayer();
        }
        player = new MraidPlayer(getContext());
        return player;
    }

    private class MraidHTTPTask extends AsyncTask<String, Void, Void> {
        TapjoyHttpURLResponse httpResult;
        TapjoyURLConnection tapjoyConnection;
        String url;

        private MraidHTTPTask() {
        }

        @Override
        protected Void doInBackground(String... params) {
            this.url = params[0];
            try {
                this.tapjoyConnection = new TapjoyURLConnection();
                this.httpResult = this.tapjoyConnection.getResponseFromURL(this.url);
                return null;
            } catch (Exception e) {
                e.printStackTrace();
                return null;
            }
        }

        @Override
        protected void onPostExecute(Void result) {
            try {
                if (this.httpResult.statusCode == 0 || this.httpResult.response == null) {
                    MraidView.this.loadDataWithBaseURL(null, MraidView.NO_CONNECTION_HTML, "text/html", "utf-8", null);
                } else if (this.httpResult.statusCode == 302 && this.httpResult.redirectURL != null && this.httpResult.redirectURL.length() > 0) {
                    TapjoyLog.i(MraidView.TAG, "302 redirectURL detected: " + this.httpResult.redirectURL);
                    MraidView.this.loadUrlStandard(this.httpResult.redirectURL);
                } else {
                    MraidView.this.loadDataWithBaseURL(this.url, this.httpResult.response, "text/html", "utf-8", this.url);
                }
            } catch (Exception e) {
                TapjoyLog.w(MraidView.TAG, "error in loadURL " + e);
                e.printStackTrace();
            }
        }
    }
}
