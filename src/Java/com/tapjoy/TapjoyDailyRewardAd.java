package com.tapjoy;

import android.content.Context;
import android.content.Intent;
import java.util.Map;

public class TapjoyDailyRewardAd {
    private static final String TAG = "Daily Reward";
    private static TapjoyDailyRewardAdNotifier dailyRewardNotifier;
    private static String htmlResponseData = null;
    private Context context;
    private Map<String, String> legacyDailyRewardAdParams;

    public TapjoyDailyRewardAd(Context ctx) {
        this.context = ctx;
    }

    public void getDailyRewardAd(TapjoyDailyRewardAdNotifier notifier) {
        TapjoyLog.i(TAG, "Getting Daily Reward Ad");
        getDailyRewardAdWithCurrencyID(null, notifier);
    }

    public void getDailyRewardAdWithCurrencyID(String currencyID, TapjoyDailyRewardAdNotifier notifier) {
        dailyRewardNotifier = notifier;
        getDailyRewardAdLegacy(currencyID);
    }

    public void showDailyRewardAd() {
        TapjoyLog.i(TAG, "Displaying Daily Reward ad...");
        if (htmlResponseData != null && htmlResponseData.length() > 0) {
            Intent intent = new Intent(this.context, TapjoyDailyRewardAdWebView.class);
            intent.setFlags(268435456);
            intent.putExtra("html", htmlResponseData);
            intent.putExtra(TJAdUnitConstants.EXTRA_BASE_URL, TapjoyConnectCore.getHostURL());
            intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
            this.context.startActivity(intent);
        }
    }

    public void getDailyRewardAdLegacy(String currencyID) {
        this.legacyDailyRewardAdParams = TapjoyConnectCore.getURLParams();
        TapjoyUtil.safePut(this.legacyDailyRewardAdParams, TapjoyConstants.TJC_CURRENCY_ID, currencyID, true);
        new Thread(new Runnable() {
            @Override
            public void run() {
                TapjoyHttpURLResponse httpResponse = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_DAILY_REWARD_URL_PATH, TapjoyDailyRewardAd.this.legacyDailyRewardAdParams);
                if (httpResponse != null) {
                    switch (httpResponse.statusCode) {
                        case 200:
                            TapjoyDailyRewardAd.htmlResponseData = httpResponse.response;
                            TapjoyDailyRewardAd.dailyRewardNotifier.getDailyRewardAdResponse();
                            break;
                        case 204:
                            TapjoyDailyRewardAd.dailyRewardNotifier.getDailyRewardAdResponseFailed(1);
                            break;
                    }
                    return;
                }
                TapjoyDailyRewardAd.dailyRewardNotifier.getDailyRewardAdResponseFailed(2);
            }
        }).start();
    }
}
