package com.tapjoy;

import android.content.Context;
import android.content.Intent;
import java.util.Map;

public class TapjoyFullScreenAd {
    private static final String TAG = "Full Screen Ad";
    private static TapjoyFeaturedAppNotifier featuredAppNotifier;
    private static TapjoyFullScreenAdNotifier fullScreenAdNotifier;
    private Context context;
    private Map<String, String> legacyFullScreenAdParams;
    private static String baseURL = null;
    private static String htmlResponseData = null;

    public TapjoyFullScreenAd(Context ctx) {
        this.context = ctx;
    }

    public void getFullScreenAd(TapjoyFullScreenAdNotifier notifier) {
        TapjoyLog.i(TAG, "getFullScreenAd");
        getFullScreenAd(null, notifier);
    }

    public void getFullScreenAd(String currencyID, TapjoyFullScreenAdNotifier notifier) {
        fullScreenAdNotifier = notifier;
        getFullScreenAdLegacy(currencyID);
    }

    public void getFeaturedApp(TapjoyFeaturedAppNotifier notifier) {
        TapjoyLog.i(TAG, "getFeaturedApp");
        getFeaturedApp(null, notifier);
    }

    public void getFeaturedApp(String currencyID, TapjoyFeaturedAppNotifier notifier) {
        featuredAppNotifier = notifier;
        getFullScreenAdLegacy(currencyID);
    }

    public void showFullScreenAd() {
        if (htmlResponseData != null && htmlResponseData.length() > 0) {
            Intent intent = new Intent(this.context, TapjoyFullScreenAdWebView.class);
            intent.setFlags(268435456);
            intent.putExtra("html", htmlResponseData);
            intent.putExtra(TJAdUnitConstants.EXTRA_BASE_URL, baseURL);
            intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
            this.context.startActivity(intent);
        }
    }

    public void showFeaturedAppFullScreenAd() {
        if (htmlResponseData != null && htmlResponseData.length() > 0) {
            Intent intent = new Intent(this.context, TapjoyFeaturedAppWebView.class);
            intent.setFlags(268435456);
            intent.putExtra("html", htmlResponseData);
            intent.putExtra(TJAdUnitConstants.EXTRA_BASE_URL, baseURL);
            intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
            this.context.startActivity(intent);
        }
    }

    public void setDisplayCount(int count) {
    }

    public void getFullScreenAdLegacy(String currencyID) {
        TapjoyLog.i(TAG, "Getting Full Screen Ad");
        this.legacyFullScreenAdParams = TapjoyConnectCore.getURLParams();
        TapjoyUtil.safePut(this.legacyFullScreenAdParams, TapjoyConstants.TJC_CURRENCY_ID, currencyID, true);
        this.legacyFullScreenAdParams.putAll(TapjoyConnectCore.getVideoParams());
        new Thread(new Runnable() {
            @Override
            public void run() {
                TapjoyHttpURLResponse httpResponse = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_FEATURED_APP_URL_PATH, TapjoyFullScreenAd.this.legacyFullScreenAdParams);
                TapjoyFullScreenAd.baseURL = TapjoyConnectCore.getHostURL();
                if (httpResponse != null) {
                    switch (httpResponse.statusCode) {
                        case 200:
                            TapjoyFullScreenAd.htmlResponseData = httpResponse.response;
                            if (TapjoyFullScreenAd.featuredAppNotifier != null) {
                                TapjoyFullScreenAd.featuredAppNotifier.getFeaturedAppResponse(null);
                            }
                            if (TapjoyFullScreenAd.fullScreenAdNotifier != null) {
                                TapjoyFullScreenAd.fullScreenAdNotifier.getFullScreenAdResponse();
                            }
                            break;
                        default:
                            if (TapjoyFullScreenAd.featuredAppNotifier != null) {
                                TapjoyFullScreenAd.featuredAppNotifier.getFeaturedAppResponseFailed("Error retrieving full screen ad data from the server.");
                            }
                            if (TapjoyFullScreenAd.fullScreenAdNotifier != null) {
                                TapjoyFullScreenAd.fullScreenAdNotifier.getFullScreenAdResponseFailed(1);
                            }
                            break;
                    }
                    return;
                }
                if (TapjoyFullScreenAd.featuredAppNotifier != null) {
                    TapjoyFullScreenAd.featuredAppNotifier.getFeaturedAppResponseFailed("Error retrieving full screen ad data from the server.");
                }
                if (TapjoyFullScreenAd.fullScreenAdNotifier != null) {
                    TapjoyFullScreenAd.fullScreenAdNotifier.getFullScreenAdResponseFailed(2);
                }
            }
        }).start();
    }
}
