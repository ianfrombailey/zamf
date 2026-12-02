package com.tapjoy;

import android.R;
import android.annotation.SuppressLint;
import android.annotation.TargetApi;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.drawable.ColorDrawable;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.webkit.ConsoleMessage;
import android.webkit.WebBackForwardList;
import android.webkit.WebView;
import android.widget.ProgressBar;
import android.widget.RelativeLayout;
import com.tapjoy.mraid.listener.MraidViewListener;
import com.tapjoy.mraid.view.MraidView;
import java.util.HashMap;
import java.util.Map;
import java.util.Timer;
import java.util.TimerTask;

@SuppressLint({"SetJavaScriptEnabled"})
public class TJAdUnitView extends Activity {
    private static final String TAG = "TJAdUnitView";
    protected TJAdUnitJSBridge bridge;
    private String callbackID;
    private TJEvent event;
    private TJEventData eventData;
    private ProgressBar progressBar;
    protected boolean redirectedActivity;
    protected RelativeLayout layout = null;
    protected MraidView webView = null;
    protected String offersURL = null;
    protected String url = null;
    protected boolean pauseCalled = false;
    protected boolean skipOfferWall = false;
    private int viewType = 0;
    private boolean isLegacyView = false;
    protected int historyIndex = 0;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (Build.VERSION.SDK_INT < 11) {
            setTheme(android.R.style.Theme_Translucent);
        } else {
            requestWindowFeature(1);
            getWindow().setFlags(1024, 1024);
        }
        TapjoyLog.i(TAG, "TJAdUnitView onCreate: " + savedInstanceState);
        super.onCreate(savedInstanceState);
        initUI();
    }

    protected void initUI() {
        TapjoyLog.i(TAG, "initUI");
        boolean loadURL = false;
        Bundle extras = getIntent().getExtras();
        if (extras != null) {
            if (extras.getString(TapjoyConstants.EXTRA_DISPLAY_AD_URL) != null) {
                this.skipOfferWall = true;
                this.offersURL = extras.getString(TapjoyConstants.EXTRA_DISPLAY_AD_URL);
            } else if (extras.getSerializable(TapjoyConstants.EXTRA_URL_PARAMS) != null) {
                this.skipOfferWall = false;
                Map<String, String> urlParams = (HashMap) extras.getSerializable(TapjoyConstants.EXTRA_URL_PARAMS);
                TapjoyLog.i(TAG, "urlParams: " + urlParams);
                this.offersURL = TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_SHOW_OFFERS_URL_PATH + TapjoyUtil.convertURLParams(urlParams, false);
            }
            this.eventData = (TJEventData) extras.getSerializable(TJAdUnitConstants.EXTRA_TJEVENT);
            if (this.eventData != null) {
                this.event = TJEventManager.get(this.eventData.guid);
            }
            this.viewType = extras.getInt(TJAdUnitConstants.EXTRA_VIEW_TYPE);
            String html = extras.getString("html");
            String baseURL = extras.getString(TJAdUnitConstants.EXTRA_BASE_URL);
            this.url = extras.getString("url");
            this.callbackID = extras.getString(TJAdUnitConstants.EXTRA_CALLBACK_ID);
            this.isLegacyView = extras.getBoolean(TJAdUnitConstants.EXTRA_LEGACY_VIEW);
            if (this.webView == null) {
                this.webView = new MraidView(this);
                this.webView.getSettings().setJavaScriptEnabled(true);
                this.webView.clearCache(true);
                this.webView.setListener(new TJAdUnitViewListener());
                if (this.viewType == 1) {
                    if (this.event != null) {
                        this.webView.loadDataWithBaseURL(this.eventData.baseURL, this.eventData.httpResponse, "text/html", "utf-8", null);
                    }
                    this.webView.setVisibility(4);
                    this.event.getCallback().contentDidShow(this.event);
                } else {
                    if (html != null && html.length() > 0) {
                        TapjoyLog.i(TAG, "HTML data");
                        if (this.isLegacyView) {
                            this.webView.loadDataWithBaseURL(baseURL, html, "text/html", "utf-8", null);
                        } else {
                            this.webView.loadDataWithBaseURL(null, html, "text/html", "utf-8", null);
                        }
                    } else if (this.url != null) {
                        TapjoyLog.i(TAG, "Load URL: " + this.url);
                        this.webView.loadUrl(this.url);
                    } else if (this.offersURL != null) {
                        TapjoyLog.i(TAG, "Load Offer Wall URL");
                        this.webView.loadUrl(this.offersURL);
                    }
                    loadURL = true;
                }
                this.bridge = new TJAdUnitJSBridge(this, this.webView, this.eventData);
                if (Build.VERSION.SDK_INT >= 11) {
                    getWindow().setFlags(16777216, 16777216);
                }
                getWindow().setBackgroundDrawable(new ColorDrawable(1610612736));
                ViewGroup.LayoutParams params = new ViewGroup.LayoutParams(-1, -1);
                this.layout = new RelativeLayout(this);
                this.layout.setLayoutParams(params);
                if (this.viewType == 1) {
                    this.layout.setBackgroundColor(0);
                    this.layout.getBackground().setAlpha(0);
                } else {
                    this.layout.setBackgroundColor(-1);
                    this.layout.getBackground().setAlpha(255);
                }
                this.webView.setLayoutParams(params);
                if (this.webView.getParent() != null) {
                    ((ViewGroup) this.webView.getParent()).removeView(this.webView);
                }
                this.layout.addView(this.webView, -1, -1);
                setContentView(this.layout);
                if (this.isLegacyView && loadURL) {
                    this.progressBar = new ProgressBar(this, null, R.attr.progressBarStyleLarge);
                    this.progressBar.setVisibility(0);
                    RelativeLayout.LayoutParams layoutParams = new RelativeLayout.LayoutParams(-2, -2);
                    layoutParams.addRule(13);
                    this.progressBar.setLayoutParams(layoutParams);
                    this.layout.addView(this.progressBar);
                }
            }
        }
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        TapjoyLog.i(TAG, "onConfigurationChanged");
        super.onConfigurationChanged(newConfig);
        initUI();
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        this.webView.saveState(outState);
    }

    @Override
    protected void onRestoreInstanceState(Bundle savedInstanceState) {
        super.onRestoreInstanceState(savedInstanceState);
        this.webView.restoreState(savedInstanceState);
    }

    private class TJAdUnitViewListener implements MraidViewListener {
        private TJAdUnitViewListener() {
        }

        @Override
        public boolean onResizeClose() {
            return false;
        }

        @Override
        public boolean onResize() {
            return false;
        }

        @Override
        public boolean onReady() {
            return false;
        }

        @Override
        public boolean onExpandClose() {
            return false;
        }

        @Override
        public boolean onExpand() {
            return false;
        }

        @Override
        public boolean onEventFired() {
            return false;
        }

        @Override
        public boolean onClose() {
            TJAdUnitView.this.finish();
            return false;
        }

        @Override
        public void onReceivedError(WebView view, int errorCode, String description, String failingUrl) {
        }

        @Override
        @TargetApi(8)
        public boolean onConsoleMessage(ConsoleMessage consoleMessage) {
            if (TJAdUnitView.this.bridge.shouldClose) {
                String[] errors = {"Uncaught", "uncaught", "Error", "error", "not defined"};
                TapjoyLog.i(TJAdUnitView.TAG, "shouldClose...");
                for (String error : errors) {
                    if (consoleMessage.message().contains(error)) {
                        TJAdUnitView.this.handleBackKey();
                    }
                }
            }
            return true;
        }

        @Override
        public void onPageStarted(WebView view, String url, Bitmap favicon) {
            TapjoyLog.i(TJAdUnitView.TAG, "onPageStarted: " + url);
            if (TJAdUnitView.this.isLegacyView) {
                TJAdUnitView.this.progressBar.setVisibility(0);
                TJAdUnitView.this.progressBar.bringToFront();
            }
            if (TJAdUnitView.this.bridge != null) {
                TJAdUnitView.this.bridge.allowRedirect = true;
                TJAdUnitView.this.bridge.customClose = false;
                TJAdUnitView.this.bridge.shouldClose = false;
            }
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            if (TJAdUnitView.this.isLegacyView) {
                TJAdUnitView.this.progressBar.setVisibility(8);
            }
            TJAdUnitView.this.bridge.display();
            if (TJAdUnitView.this.webView != null && TJAdUnitView.this.webView.isMraid()) {
                TJAdUnitView.this.bridge.allowRedirect = false;
            }
        }

        @Override
        @TargetApi(9)
        public boolean shouldOverrideUrlLoading(WebView view, String url) {
            TJAdUnitView.this.redirectedActivity = false;
            TapjoyLog.i(TJAdUnitView.TAG, "interceptURL: " + url);
            if (TJAdUnitView.this.webView != null && TJAdUnitView.this.webView.isMraid() && url.contains("mraid")) {
                return false;
            }
            if (TJAdUnitView.this.viewType != 4 || !url.contains(TapjoyConstants.TJC_VIDEO_OFFER_WALL_URL)) {
                if (TJAdUnitView.this.viewType == 4 && url.contains(TapjoyConstants.TJC_VIDEO_TJVIDEO_URL)) {
                    TJAdUnitView.this.finishWithResult(TapjoyConstants.TJC_VIDEO_TJVIDEO_URL);
                    return true;
                }
                if (url.startsWith(TapjoyConstants.TJC_VIDEO_AD_URL)) {
                    TJAdUnitView.this.handleTJVideoURL(url);
                    return true;
                }
                if (url.contains(TapjoyConstants.TJC_FULLSCREEN_AD_SHOW_OFFERS_URL)) {
                    TapjoyLog.i(TJAdUnitView.TAG, TapjoyConstants.TJC_FULLSCREEN_AD_SHOW_OFFERS_URL);
                    new TJCOffers(TJAdUnitView.this).showOffers();
                    return true;
                }
                if (url.contains(TapjoyConstants.TJC_FULLSCREEN_AD_DISMISS_URL)) {
                    TapjoyLog.i(TJAdUnitView.TAG, TapjoyConstants.TJC_FULLSCREEN_AD_DISMISS_URL);
                    TJAdUnitView.this.finish();
                    return true;
                }
                if (url.startsWith(TapjoyConstants.TJC_REENGAGEMENT_DISMISS_URL)) {
                    TapjoyLog.i(TJAdUnitView.TAG, TapjoyConstants.TJC_REENGAGEMENT_DISMISS_URL);
                    TJAdUnitView.this.finish();
                    return true;
                }
                if (url.contains(TapjoyConstants.TJC_BASE_REDIRECT_DOMAIN) || url.contains(TapjoyConstants.TJC_YOUTUBE_AD_PARAM) || url.contains(TapjoyConnectCore.getRedirectDomain())) {
                    TapjoyLog.i(TJAdUnitView.TAG, "Open redirecting URL:" + url);
                    ((MraidView) view).loadUrlStandard(url);
                    return true;
                }
                if (TJAdUnitView.this.bridge.allowRedirect) {
                    TJAdUnitView.this.redirectedActivity = true;
                    return false;
                }
                view.loadUrl(url);
                return true;
            }
            TJAdUnitView.this.finishWithResult(TapjoyConstants.TJC_VIDEO_OFFER_WALL_URL);
            return true;
        }
    }

    private void handleTJVideoURL(String url) {
        int index = url.indexOf("://") + "://".length();
        String source = url.substring(index);
        Map<String, String> params = TapjoyUtil.convertURLParams(source, true);
        String videoID = params.get(TapjoyConstants.TJC_VIDEO_ID);
        String amount = params.get(TapjoyConstants.TJC_AMOUNT);
        String currencyName = params.get(TapjoyConstants.TJC_CURRENCY_NAME);
        String clickURL = params.get(TapjoyConstants.TJC_CLICK_URL);
        String videoCompleteURL = params.get(TapjoyConstants.TJC_VIDEO_COMPLETE_URL);
        String videoURL = params.get(TapjoyConstants.TJC_VIDEO_URL);
        TapjoyLog.i(TAG, "video_id: " + videoID);
        TapjoyLog.i(TAG, "amount: " + amount);
        TapjoyLog.i(TAG, "currency_name: " + currencyName);
        TapjoyLog.i(TAG, "click_url: " + clickURL);
        TapjoyLog.i(TAG, "video_complete_url: " + videoCompleteURL);
        TapjoyLog.i(TAG, "video_url: " + videoURL);
        if (TapjoyVideo.getInstance().startVideo(videoID, currencyName, amount, clickURL, videoCompleteURL, videoURL)) {
            TapjoyLog.i(TAG, "Video started successfully");
            return;
        }
        TapjoyLog.e(TAG, "Unable to play video: " + videoID);
        AlertDialog dialog = new AlertDialog.Builder(this).setTitle("").setMessage("Unable to play video.").setPositiveButton("OK", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog2, int whichButton) {
                dialog2.dismiss();
            }
        }).create();
        try {
            dialog.show();
        } catch (Exception e) {
            TapjoyLog.e(TAG, "e: " + e.toString());
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        TapjoyLog.i(TAG, "onDestroy isFinishing: " + isFinishing());
        if (isFinishing()) {
            if (this.viewType == 1) {
                this.bridge.destroy();
                if (this.event != null) {
                    this.event.getCallback().contentDidDisappear(this.event);
                }
                TJEventManager.remove(this.eventData.guid);
            }
            if (this.webView != null) {
                try {
                    WebView.class.getMethod("onPause", new Class[0]).invoke(this.webView, new Object[0]);
                } catch (Exception e) {
                }
                try {
                    this.webView.clearCache(true);
                    this.webView.destroyDrawingCache();
                    this.webView = null;
                } catch (Exception e2) {
                }
            }
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        this.pauseCalled = true;
        try {
            WebView.class.getMethod("onPause", new Class[0]).invoke(this.webView, new Object[0]);
        } catch (Exception e) {
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        try {
            WebView.class.getMethod("onResume", new Class[0]).invoke(this.webView, new Object[0]);
        } catch (Exception e) {
        }
        if (this.viewType == 1 && this.bridge.didLaunchOtherActivity) {
            TapjoyLog.i(TAG, "onResume bridge.didLaunchOtherActivity callbackID: " + this.bridge.otherActivityCallbackID);
            this.bridge.invokeJSCallback(this.bridge.otherActivityCallbackID, Boolean.TRUE);
            this.bridge.didLaunchOtherActivity = false;
        }
    }

    @Override
    public void finish() {
        if (this.viewType != 1 && this.viewType != 4) {
            Intent intent = new Intent();
            intent.putExtra(TJAdUnitConstants.EXTRA_RESULT, Boolean.TRUE);
            intent.putExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID, this.callbackID);
            setResult(-1, intent);
        }
        super.finish();
    }

    private void finishWithResult(String result) {
        Intent returnIntent = new Intent();
        returnIntent.putExtra(TJAdUnitConstants.EXTRA_RESULT, result);
        setResult(-1, returnIntent);
        finish();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        Log.i(TAG, "onActivityResult requestCode:" + requestCode + ", resultCode: " + resultCode);
        Bundle extras = null;
        if (data != null) {
            extras = data.getExtras();
        }
        if (extras != null && extras.getString(TJAdUnitConstants.EXTRA_CALLBACK_ID) != null) {
            TapjoyLog.i(TAG, "onActivityResult extras: " + extras.keySet());
            this.bridge.invokeJSCallback(extras.getString(TJAdUnitConstants.EXTRA_CALLBACK_ID), Boolean.valueOf(extras.getBoolean(TJAdUnitConstants.EXTRA_RESULT)));
        }
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == 4) {
            if (this.webView.videoPlaying()) {
                this.webView.videoViewCleanup();
                return true;
            }
            if (this.bridge.customClose) {
                TapjoyLog.i(TAG, TJAdUnitConstants.String.CUSTOM_CLOSE);
                if (this.bridge.shouldClose) {
                    TapjoyLog.i(TAG, "customClose called twice before first request completed");
                    handleBackKey();
                    return true;
                }
                TapjoyLog.i(TAG, "closeRequested...");
                this.bridge.closeRequested();
                TimerTask timerTask = new TimerTask() {
                    @Override
                    public void run() {
                        if (TJAdUnitView.this.bridge.shouldClose) {
                            TapjoyLog.i(TJAdUnitView.TAG, "customClose timeout");
                            TJAdUnitView.this.handleBackKey();
                        }
                    }
                };
                Timer timer = new Timer();
                timer.schedule(timerTask, 1000L);
                return true;
            }
            handleBackKey();
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }

    private void handleBackKey() {
        this.bridge.shouldClose = false;
        if (this.isLegacyView && this.webView.canGoBack()) {
            WebBackForwardList list = this.webView.copyBackForwardList();
            if (list.getCurrentIndex() == this.historyIndex) {
                if (this != null) {
                    finish();
                    return;
                }
                return;
            }
            this.webView.goBack();
            return;
        }
        if (this.viewType == 4) {
            finishWithResult(TapjoyConstants.TJC_VIDEO_OFFER_WALL_URL);
        } else if (this != null) {
            finish();
        }
    }
}
