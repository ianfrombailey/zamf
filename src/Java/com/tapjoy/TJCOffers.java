package com.tapjoy;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import java.util.HashMap;

public class TJCOffers {
    private static final String TAG = "TapjoyOffers";
    Context context;

    public TJCOffers(Context ctx) {
        this.context = ctx;
    }

    public void showOffers() {
        showOffersWithCurrencyID(null, false);
    }

    public void showOffersWithCurrencyID(String currencyID, boolean enableCurrencySelector) {
        showOffersWithCurrencyID(currencyID, enableCurrencySelector, null, null);
    }

    public void showOffersWithCurrencyID(String currencyID, boolean enableCurrencySelector, TJEventData eventData, String callbackID) {
        String multipleCurrencySelector = enableCurrencySelector ? "1" : "0";
        HashMap<String, String> offersURLParams = new HashMap<>(TapjoyConnectCore.getURLParams());
        TapjoyUtil.safePut(offersURLParams, TapjoyConstants.TJC_CURRENCY_ID, currencyID, true);
        TapjoyUtil.safePut(offersURLParams, TapjoyConstants.TJC_MULTIPLE_CURRENCY_SELECTOR_FLAG, multipleCurrencySelector, true);
        offersURLParams.putAll(TapjoyConnectCore.getVideoParams());
        Intent intent = new Intent(this.context, TJCOffersWebView.class);
        if (eventData != null) {
            TapjoyLog.i(TAG, "showOffers for eventName: " + eventData.name);
        }
        if (callbackID != null && callbackID.length() > 0) {
            intent.putExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID, callbackID);
        }
        intent.putExtra(TJAdUnitConstants.EXTRA_VIEW_TYPE, 2);
        intent.putExtra(TJAdUnitConstants.EXTRA_TJEVENT, eventData);
        intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
        intent.putExtra(TapjoyConstants.EXTRA_URL_PARAMS, offersURLParams);
        if (this.context instanceof Activity) {
            ((Activity) this.context).startActivityForResult(intent, 0);
        } else {
            intent.setFlags(268435456);
            this.context.startActivity(intent);
        }
    }
}
