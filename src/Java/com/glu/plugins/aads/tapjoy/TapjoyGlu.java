package com.glu.plugins.aads.tapjoy;

import android.content.SharedPreferences;
import android.text.TextUtils;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.WebView;
import android.widget.LinearLayout;
import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.tapjoy.TapjoyConnect;
import com.tapjoy.TapjoyDisplayAdNotifier;
import com.tapjoy.TapjoyFullScreenAdNotifier;
import com.tapjoy.TapjoyNotifier;
import com.tapjoy.TapjoySpendPointsNotifier;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

public class TapjoyGlu {
    private static int AD_GRAVITY;
    private static int AD_HEIGHT;
    private static int AD_WIDTH;
    private static final String SHAREDPREF_KEY_TJ_PENDING = "tjpending";
    private static View bannerView;
    private static final XLogger log = XLoggerFactory.getXLogger(TapjoyGlu.class);
    private static boolean okayToFetch = true;
    private static boolean displaying = false;
    private static boolean showWhenReady = false;
    private static LinearLayout linearLayout = null;
    private static int PADDING_LEFT = 0;
    private static int PADDING_TOP = 0;
    private static int PADDING_RIGHT = 0;
    private static int PADDING_BOTTOM = 0;
    private static int scaledWidth = 0;
    private static int scaledHeight = 0;
    private static int lastCheckedWidth = -1;
    private static int lastCheckedHeight = -1;
    private static boolean getPending = false;
    private static int pendingNew = 0;
    private static AAdsPlatformEnvironment platformEnvironment = null;
    private static TapjoyCallbacks callbacks = null;

    public static void init(AAdsPlatformEnvironment aape, TapjoyCallbacks cb, String appID, String secretKey, String adSize) {
        log.entry(appID, secretKey, adSize);
        if (TextUtils.isEmpty(appID) || TextUtils.isEmpty(secretKey)) {
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("**********                WARNING                **********");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("Tapjoy is disabled, because no keys were passed in.");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            return;
        }
        platformEnvironment = aape;
        callbacks = cb;
        log.info("Tapjoy Version: {}", "9.1.0");
        TapjoyConnect.enableLogging(AAds.DEBUG);
        boolean ADVERTISER = false;
        if (adSize.equals("ADVERTISER")) {
            ADVERTISER = true;
        }
        TapjoyConnect.requestTapjoyConnect(platformEnvironment.getCurrentActivity(), appID, secretKey);
        if (!ADVERTISER) {
            okayToFetch = false;
            log.debug("Fetching Tapjoy display ad");
            TapjoyConnect.getTapjoyConnectInstance().setDisplayAdSize(adSize);
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    TapjoyConnect.getTapjoyConnectInstance().getDisplayAd(TapjoyGlu.platformEnvironment.getCurrentActivity(), new TapjoyDisplayAdNotifier() {
                        private final XLogger log = XLoggerFactory.getXLogger(getClass());

                        @Override
                        public void getDisplayAdResponse(View view) {
                            this.log.entry(view);
                            TapjoyGlu.bannerView = view;
                            if (TapjoyGlu.showWhenReady) {
                                this.log.debug("Showing delayed ad");
                                TapjoyGlu.showWhenReady = false;
                                TapjoyGlu.show();
                            }
                        }

                        @Override
                        public void getDisplayAdResponseFailed(String paramString) {
                            this.log.entry(paramString);
                        }
                    });
                }
            });
            TapjoyConnect.getTapjoyConnectInstance().cacheVideos();
            getPoints();
        }
    }

    public static void setPadding(int left, int top, int right, int bottom) {
        log.entry(Integer.valueOf(left), Integer.valueOf(top), Integer.valueOf(right), Integer.valueOf(bottom));
        PADDING_LEFT = left;
        PADDING_TOP = top;
        PADDING_RIGHT = right;
        PADDING_BOTTOM = bottom;
    }

    public static void show() {
        show(AD_WIDTH, AD_HEIGHT, AD_GRAVITY);
    }

    public static void show(int width, int height, int gravity) {
        log.entry(Integer.valueOf(width), Integer.valueOf(height), Integer.valueOf(gravity));
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            if (width >= 0) {
                AD_WIDTH = width;
            }
            if (height >= 0) {
                AD_HEIGHT = height;
            }
            if (gravity >= 0) {
                AD_GRAVITY = gravity;
            }
            if (!displaying) {
                platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        if (TapjoyGlu.bannerView == null) {
                            TapjoyGlu.log.debug("Ad not ready, will display on delivery");
                            TapjoyGlu.showWhenReady = true;
                            return;
                        }
                        TapjoyGlu.log.debug("Displaying TJ banner ad");
                        TapjoyGlu.displaying = true;
                        TapjoyGlu.okayToFetch = true;
                        try {
                            int screenWidth = AAds.GetScreenWidth();
                            int screenHeight = AAds.GetScreenHeight();
                            int origWidth = TapjoyGlu.bannerView.getLayoutParams().width;
                            int scaledWidth2 = TapjoyGlu.getScaledWidth();
                            double val = ((double) scaledWidth2) / ((double) origWidth);
                            int scale = (int) (val * 100.0d);
                            ((WebView) TapjoyGlu.bannerView).getSettings().setSupportZoom(true);
                            ((WebView) TapjoyGlu.bannerView).setPadding(0, 0, 0, 0);
                            ((WebView) TapjoyGlu.bannerView).setVerticalScrollBarEnabled(false);
                            ((WebView) TapjoyGlu.bannerView).setHorizontalScrollBarEnabled(false);
                            ((WebView) TapjoyGlu.bannerView).setInitialScale(scale);
                            ViewGroup.LayoutParams layout = new ViewGroup.LayoutParams(TapjoyGlu.getScaledWidth(), TapjoyGlu.getScaledHeight());
                            TapjoyGlu.bannerView.setLayoutParams(layout);
                            if (TapjoyGlu.linearLayout != null) {
                                TapjoyGlu.linearLayout.removeAllViews();
                            }
                            TapjoyGlu.linearLayout = new LinearLayout(TapjoyGlu.platformEnvironment.getCurrentActivity());
                            TapjoyGlu.linearLayout.setLayoutParams(new ViewGroup.LayoutParams(screenWidth, screenHeight));
                            TapjoyGlu.linearLayout.setPadding(TapjoyGlu.PADDING_LEFT, TapjoyGlu.PADDING_TOP, TapjoyGlu.PADDING_RIGHT, TapjoyGlu.PADDING_BOTTOM);
                            TapjoyGlu.linearLayout.setGravity(TapjoyGlu.AD_GRAVITY);
                            TapjoyGlu.linearLayout.addView(TapjoyGlu.bannerView);
                            TapjoyGlu.platformEnvironment.getCurrentActivity().getWindow().addContentView(TapjoyGlu.linearLayout, new ViewGroup.LayoutParams(screenWidth, screenHeight));
                        } catch (Exception e) {
                            TapjoyGlu.log.error("Failed to add banner", (Throwable) e);
                        }
                    }
                });
            }
        }
    }

    public static void hide() {
        log.entry(new Object[0]);
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            showWhenReady = false;
            displaying = false;
            platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (TapjoyGlu.linearLayout != null) {
                        TapjoyGlu.linearLayout.removeAllViews();
                    }
                    TapjoyGlu.linearLayout = null;
                    if (TapjoyGlu.okayToFetch) {
                        TapjoyGlu.log.debug("Fetching new Tapjoy banner ad");
                        TapjoyGlu.okayToFetch = false;
                        TapjoyGlu.bannerView = null;
                        TapjoyConnect.getTapjoyConnectInstance().getDisplayAd(TapjoyGlu.platformEnvironment.getCurrentActivity(), new TapjoyDisplayAdNotifier() {
                            private final XLogger log = XLoggerFactory.getXLogger(getClass());

                            @Override
                            public void getDisplayAdResponse(View view) {
                                this.log.entry(view);
                                TapjoyGlu.bannerView = view;
                                if (TapjoyGlu.showWhenReady) {
                                    this.log.debug("Showing delayed ad");
                                    TapjoyGlu.showWhenReady = false;
                                    TapjoyGlu.show();
                                }
                            }

                            @Override
                            public void getDisplayAdResponseFailed(String paramString) {
                                this.log.entry(paramString);
                            }
                        });
                    }
                }
            });
        }
    }

    public static boolean isAvailable() {
        log.entry(new Object[0]);
        return bannerView != null;
    }

    private static int getScaledWidth() {
        log.entry(new Object[0]);
        if (scaledWidth != 0 && lastCheckedWidth == AD_WIDTH) {
            return scaledWidth;
        }
        measureScaledDimensions();
        lastCheckedWidth = AD_WIDTH;
        lastCheckedHeight = AD_HEIGHT;
        return scaledWidth;
    }

    private static int getScaledHeight() {
        log.entry(new Object[0]);
        if (scaledHeight != 0 && lastCheckedHeight == AD_HEIGHT) {
            return scaledHeight;
        }
        measureScaledDimensions();
        lastCheckedWidth = AD_WIDTH;
        lastCheckedHeight = AD_HEIGHT;
        return scaledHeight;
    }

    private static void measureScaledDimensions() {
        log.entry(new Object[0]);
        int screenWidth = AAds.GetScreenWidth();
        int screenHeight = AAds.GetScreenHeight();
        int origWidth = bannerView.getLayoutParams().width;
        int origHeight = bannerView.getLayoutParams().height;
        scaledWidth = origWidth;
        scaledHeight = origHeight;
        log.debug("Original Dimensions: {}x{}", Integer.valueOf(scaledWidth), Integer.valueOf(scaledHeight));
        if (AD_WIDTH != 0 || AD_HEIGHT != 0) {
            log.debug("Scaling ad based on custom input");
            if (AD_WIDTH != 0) {
                scaledWidth = AD_WIDTH;
            } else {
                scaledWidth = (AD_HEIGHT * origWidth) / origHeight;
            }
            if (AD_HEIGHT != 0) {
                scaledHeight = AD_HEIGHT;
            } else {
                scaledHeight = (AD_WIDTH * origHeight) / origWidth;
            }
            log.debug("New Dimensions: {}x{}", Integer.valueOf(scaledWidth), Integer.valueOf(scaledHeight));
        }
        if (scaledWidth > screenWidth) {
            log.debug("Scaling ad to fit screen width");
            scaledWidth = screenWidth;
            scaledHeight = (scaledWidth * origHeight) / origWidth;
            log.debug("New Dimensions: {}x{}", Integer.valueOf(scaledWidth), Integer.valueOf(scaledHeight));
        }
        if (scaledHeight > screenHeight) {
            log.debug("Scaling ad to fit screen height");
            scaledHeight = screenHeight;
            scaledWidth = (scaledHeight * origWidth) / origHeight;
            log.debug("New Dimensions: {}x{}", Integer.valueOf(scaledWidth), Integer.valueOf(scaledHeight));
        }
    }

    public static void launch() {
        log.entry(new Object[0]);
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            TapjoyConnect.getTapjoyConnectInstance().showOffers();
        }
    }

    public static void launch(String currencyId) {
        log.entry(new Object[0]);
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            TapjoyConnect.getTapjoyConnectInstance().showOffersWithCurrencyID(currencyId, true);
        }
    }

    public static void showFullScreenAd() {
        log.entry(new Object[0]);
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            log.debug("Fetching Featured App");
            TapjoyConnect.getTapjoyConnectInstance().getFullScreenAd(new TapjoyFullScreenAdNotifier() {
                private final XLogger log = XLoggerFactory.getXLogger(getClass());

                @Override
                public void getFullScreenAdResponse() {
                    this.log.entry(new Object[0]);
                    TapjoyConnect.getTapjoyConnectInstance().showFullScreenAd();
                }

                @Override
                public void getFullScreenAdResponseFailed(int paramInt) {
                    this.log.entry(Integer.valueOf(paramInt));
                }
            });
        }
    }

    public static void actionComplete(String actionID) {
        log.entry(actionID);
        if (TapjoyConnect.getTapjoyConnectInstance() != null) {
            TapjoyConnect.getTapjoyConnectInstance().actionComplete(actionID);
        }
    }

    public static void getPoints() {
        log.entry(new Object[0]);
        if (!getPending && TapjoyConnect.getTapjoyConnectInstance() != null) {
            TapjoyConnect.getTapjoyConnectInstance().getTapPoints(new TapjoyNotifier() {
                private final XLogger log = XLoggerFactory.getXLogger(getClass());

                @Override
                public void getUpdatePoints(String currencyName, int pointTotal) {
                    this.log.entry(currencyName, Integer.valueOf(pointTotal));
                    if (pointTotal <= 0) {
                        TapjoyGlu.reportPending();
                    } else {
                        TapjoyGlu.pendingNew = pointTotal;
                        TapjoyConnect.getTapjoyConnectInstance().spendTapPoints(pointTotal, new TapjoySpendPointsNotifier() {
                            private final XLogger log = XLoggerFactory.getXLogger(getClass());

                            @Override
                            public void getSpendPointsResponse(String currencyName2, int pointTotal2) {
                                this.log.entry(currencyName2, Integer.valueOf(pointTotal2));
                                if (TapjoyGlu.platformEnvironment.getCurrentActivity() != null) {
                                    SharedPreferences sp = TapjoyGlu.platformEnvironment.getCurrentActivity().getSharedPreferences(AAds.SHAREDPREF_NAME, 0);
                                    SharedPreferences.Editor edit = sp.edit();
                                    int pending = sp.getInt(TapjoyGlu.SHAREDPREF_KEY_TJ_PENDING, 0);
                                    edit.putInt(TapjoyGlu.SHAREDPREF_KEY_TJ_PENDING, TapjoyGlu.pendingNew + pending);
                                    edit.commit();
                                }
                                TapjoyGlu.reportPending();
                            }

                            @Override
                            public void getSpendPointsResponseFailed(String paramString) {
                                this.log.entry(paramString);
                                TapjoyGlu.reportPending();
                            }
                        });
                    }
                }

                @Override
                public void getUpdatePointsFailed(String paramString) {
                    this.log.entry(paramString);
                    TapjoyGlu.reportPending();
                }
            });
            getPending = true;
            pendingNew = 0;
        }
    }

    private static void reportPending() {
        log.entry(new Object[0]);
        getPending = false;
        if (platformEnvironment.getCurrentActivity() != null) {
            SharedPreferences sp = platformEnvironment.getCurrentActivity().getSharedPreferences(AAds.SHAREDPREF_NAME, 0);
            int pending = sp.getInt(SHAREDPREF_KEY_TJ_PENDING, 0);
            if (pending > 0) {
                callbacks.onTapjoyPointsReceived(pending);
            }
        }
    }

    public static void clearPoints() {
        log.entry(new Object[0]);
        if (platformEnvironment.getCurrentActivity() != null) {
            SharedPreferences sp = platformEnvironment.getCurrentActivity().getSharedPreferences(AAds.SHAREDPREF_NAME, 0);
            SharedPreferences.Editor edit = sp.edit();
            edit.remove(SHAREDPREF_KEY_TJ_PENDING);
            edit.commit();
        }
    }

    public static String getUserID() {
        log.entry(new Object[0]);
        TapjoyConnect inst = TapjoyConnect.getTapjoyConnectInstance();
        return inst != null ? inst.getUserID() : "";
    }

    public static void setUserID(String userID) {
        log.entry(userID);
        TapjoyConnect inst = TapjoyConnect.getTapjoyConnectInstance();
        if (inst != null) {
            inst.setUserID(userID);
        }
    }

    public static void onPause() {
        log.entry(new Object[0]);
        TapjoyConnect inst = TapjoyConnect.getTapjoyConnectInstance();
        if (inst != null) {
            inst.appPause();
        }
    }

    public static void onResume() {
        log.entry(new Object[0]);
        TapjoyConnect inst = TapjoyConnect.getTapjoyConnectInstance();
        if (inst != null) {
            inst.appResume();
        }
    }
}
