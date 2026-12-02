package com.tapjoy;

import android.annotation.TargetApi;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.net.Uri;
import android.os.AsyncTask;
import android.util.Log;
import android.view.View;
import android.webkit.ConsoleMessage;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.LinearLayout;
import com.tapjoy.mraid.listener.MraidViewListener;
import com.tapjoy.mraid.view.MraidView;
import java.util.Locale;
import java.util.Map;
import java.util.Timer;
import java.util.TimerTask;

public class TapjoyDisplayAd {
    private static final String TAG = "Banner Ad";
    private static int bannerHeight;
    private static int bannerWidth;
    private static TapjoyDisplayAdNotifier displayAdNotifier;
    private static String displayAdSize;
    public static Map<String, String> displayAdURLParams;
    private static String htmlData;
    private static String lastCurrencyID;
    private static TapjoyURLConnection tapjoyURLConnection = null;
    private Activity activityContext;
    View adView;
    private boolean autoRefresh;
    long elapsed_time;
    Bitmap lastAd;
    Timer resumeTimer;
    Timer timer;
    MraidView webView;

    public TapjoyDisplayAd(Context ctx) {
        setDisplayAdSize("640x100");
        tapjoyURLConnection = new TapjoyURLConnection();
    }

    public void setDisplayAdSize(String dimensions) {
        displayAdSize = dimensions;
        if (dimensions.equals("320x50")) {
            bannerWidth = 320;
            bannerHeight = 50;
        } else if (dimensions.equals("640x100")) {
            bannerWidth = 640;
            bannerHeight = 100;
        } else if (dimensions.equals("768x90")) {
            bannerWidth = 768;
            bannerHeight = 90;
        }
    }

    public String getDisplayAdSize() {
        return displayAdSize;
    }

    public void setBannerAdSize(String dimensions) {
        setDisplayAdSize(dimensions);
    }

    public String getBannerAdSize() {
        return getDisplayAdSize();
    }

    public void enableAutoRefresh(boolean shouldAutoRefresh) {
        this.autoRefresh = shouldAutoRefresh;
    }

    public void getDisplayAd(Activity activity, TapjoyDisplayAdNotifier notifier) {
        TapjoyLog.i(TAG, "Get Banner Ad");
        getDisplayAd(activity, null, notifier);
    }

    public void getDisplayAd(Activity activity, String currencyID, TapjoyDisplayAdNotifier notifier) {
        TapjoyLog.i(TAG, "Get Banner Ad, currencyID: " + currencyID);
        displayAdNotifier = notifier;
        if (activity == null) {
            Log.e(TAG, "getDisplayAd must take an Activity context");
            if (displayAdNotifier != null) {
                displayAdNotifier.getDisplayAdResponseFailed("getDisplayAd must take an Activity context");
                return;
            }
            return;
        }
        this.activityContext = activity;
        this.activityContext.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                TapjoyDisplayAd.this.webView = new MraidView(TapjoyDisplayAd.this.activityContext);
            }
        });
        lastCurrencyID = currencyID;
        displayAdURLParams = TapjoyConnectCore.getURLParams();
        TapjoyUtil.safePut(displayAdURLParams, TapjoyConstants.TJC_DISPLAY_AD_SIZE, displayAdSize, true);
        TapjoyUtil.safePut(displayAdURLParams, TapjoyConstants.TJC_CURRENCY_ID, currencyID, true);
        new GetBannerAdTask().execute(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_DISPLAY_AD_URL_PATH, displayAdURLParams);
    }

    private class RefreshTimer extends TimerTask {
        private RefreshTimer() {
        }

        @Override
        public void run() {
            if (TapjoyDisplayAd.this.webView.getState().equals(MraidView.VIEW_STATE.DEFAULT.toString().toLowerCase(Locale.ENGLISH))) {
                TapjoyLog.i(TapjoyDisplayAd.TAG, "refreshing banner ad...");
                TapjoyDisplayAd.this.getDisplayAd(TapjoyDisplayAd.this.activityContext, TapjoyDisplayAd.lastCurrencyID, TapjoyDisplayAd.displayAdNotifier);
                TapjoyDisplayAd.this.timer.cancel();
                TapjoyDisplayAd.this.timer = null;
                return;
            }
            TapjoyLog.i(TapjoyDisplayAd.TAG, "ad is not in default state.  will try refreshing again in 60000s...");
            TapjoyDisplayAd.this.timer.cancel();
            TapjoyDisplayAd.this.timer = null;
            TapjoyDisplayAd.this.timer = new Timer();
            TapjoyDisplayAd.this.timer.schedule(new RefreshTimer(), 60000L);
        }
    }

    private class CheckForResumeTimer extends TimerTask {
        private CheckForResumeTimer() {
        }

        @Override
        public void run() {
            TapjoyDisplayAd.this.elapsed_time += 10000;
            TapjoyLog.i(TapjoyDisplayAd.TAG, "banner elapsed_time: " + TapjoyDisplayAd.this.elapsed_time + " (" + ((TapjoyDisplayAd.this.elapsed_time / 1000) / 60) + "m " + ((TapjoyDisplayAd.this.elapsed_time / 1000) % 60) + "s)");
            if (TapjoyDisplayAd.this.adView == null) {
                cancel();
                return;
            }
            TapjoyLog.i(TapjoyDisplayAd.TAG, "adView.isShown: " + TapjoyDisplayAd.this.adView.isShown());
            if (TapjoyDisplayAd.this.adView.isShown() && TapjoyConnectCore.getInstance() != null) {
                TapjoyLog.i(TapjoyDisplayAd.TAG, "call connect");
                TapjoyConnectCore.getInstance().callConnect();
                cancel();
            }
            if (TapjoyDisplayAd.this.elapsed_time >= TapjoyConstants.RESUME_TOTAL_TIME) {
                cancel();
            }
        }
    }

    public static String getHtmlString() {
        return htmlData;
    }

    private class GetBannerAdTask extends AsyncTask<Object, Void, TapjoyHttpURLResponse> {
        private GetBannerAdTask() {
        }

        @Override
        protected void onProgressUpdate(Void... progress) {
        }

        @Override
        protected void onPostExecute(TapjoyHttpURLResponse httpResponse) {
            if (httpResponse != null) {
                switch (httpResponse.statusCode) {
                    case 200:
                        TapjoyDisplayAd.htmlData = httpResponse.response;
                        WebSettings webSettings = TapjoyDisplayAd.this.webView.getSettings();
                        webSettings.setJavaScriptEnabled(true);
                        TapjoyDisplayAd.this.webView.setPlacementType(MraidView.PLACEMENT_TYPE.INLINE);
                        TapjoyLog.i(TapjoyDisplayAd.TAG, "response: " + httpResponse.response);
                        LinearLayout.LayoutParams layout = new LinearLayout.LayoutParams(TapjoyDisplayAd.bannerWidth, TapjoyDisplayAd.bannerHeight);
                        TapjoyDisplayAd.this.webView.setLayoutParams(layout);
                        TapjoyDisplayAd.this.webView.setInitialScale(100);
                        TapjoyDisplayAd.this.webView.setBackgroundColor(0);
                        TapjoyDisplayAd.this.webView.loadDataWithBaseURL(null, httpResponse.response, "text/html", "utf-8", null);
                        TapjoyLog.i(TapjoyDisplayAd.TAG, "isMraid: " + TapjoyDisplayAd.this.webView.isMraid());
                        if (!TapjoyDisplayAd.this.webView.isMraid()) {
                            TapjoyDisplayAd.this.webView.setListener(new MraidViewListener() {
                                @Override
                                public boolean onReady() {
                                    return false;
                                }

                                @Override
                                public boolean onClose() {
                                    return false;
                                }

                                @Override
                                public boolean onResize() {
                                    return false;
                                }

                                @Override
                                public boolean onExpand() {
                                    return false;
                                }

                                @Override
                                public boolean onExpandClose() {
                                    return false;
                                }

                                @Override
                                public boolean onResizeClose() {
                                    return false;
                                }

                                @Override
                                public boolean onEventFired() {
                                    return false;
                                }

                                @Override
                                public void onReceivedError(WebView view, int errorCode, String description, String failingUrl) {
                                }

                                @Override
                                @TargetApi(8)
                                public boolean onConsoleMessage(ConsoleMessage consoleMessage) {
                                    return false;
                                }

                                @Override
                                public void onPageStarted(WebView view, String url, Bitmap favicon) {
                                }

                                @Override
                                public void onPageFinished(WebView view, String url) {
                                }

                                @Override
                                public boolean shouldOverrideUrlLoading(WebView view, String url) {
                                    TapjoyLog.i(TapjoyDisplayAd.TAG, "shouldOverrideUrlLoading: " + url);
                                    if (url.contains(TapjoyConstants.TJC_BASE_REDIRECT_DOMAIN) || url.contains(TapjoyConstants.TJC_YOUTUBE_AD_PARAM)) {
                                        TapjoyLog.i(TapjoyDisplayAd.TAG, "Open redirecting URL = [" + url + "]");
                                        ((MraidView) view).loadUrlStandard(url);
                                    } else {
                                        Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url));
                                        TapjoyDisplayAd.this.activityContext.startActivity(intent);
                                    }
                                    if (TapjoyDisplayAd.this.resumeTimer != null) {
                                        TapjoyDisplayAd.this.resumeTimer.cancel();
                                    }
                                    TapjoyDisplayAd.this.elapsed_time = 0L;
                                    TapjoyDisplayAd.this.resumeTimer = new Timer();
                                    TapjoyDisplayAd.this.resumeTimer.schedule(new CheckForResumeTimer(), 10000L, 10000L);
                                    return true;
                                }
                            });
                        }
                        if (TapjoyDisplayAd.this.adView != null) {
                            TapjoyDisplayAd.this.lastAd = TapjoyUtil.createBitmapFromView(TapjoyDisplayAd.this.adView);
                        }
                        TapjoyDisplayAd.this.adView = TapjoyDisplayAd.this.webView;
                        TapjoyDisplayAd.displayAdNotifier.getDisplayAdResponse(TapjoyDisplayAd.this.adView);
                        if (TapjoyDisplayAd.this.timer != null) {
                            TapjoyDisplayAd.this.timer.cancel();
                            TapjoyDisplayAd.this.timer = null;
                        }
                        if (TapjoyDisplayAd.this.autoRefresh && TapjoyDisplayAd.this.timer == null) {
                            TapjoyLog.i(TapjoyDisplayAd.TAG, "will refresh banner ad in 60000ms...");
                            TapjoyDisplayAd.this.timer = new Timer();
                            TapjoyDisplayAd.this.timer.schedule(new RefreshTimer(), 60000L);
                            break;
                        }
                        break;
                    default:
                        TapjoyDisplayAd.displayAdNotifier.getDisplayAdResponseFailed("No ad to display.");
                        break;
                }
            }
        }

        @Override
        protected TapjoyHttpURLResponse doInBackground(Object... params) {
            String url = (String) params[0];
            Map<String, String> urlParams = (Map) params[1];
            TapjoyHttpURLResponse httpResponse = TapjoyDisplayAd.tapjoyURLConnection.getResponseFromURL(url, urlParams);
            return httpResponse;
        }
    }
}
