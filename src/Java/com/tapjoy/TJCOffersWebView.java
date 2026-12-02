package com.tapjoy;

import android.annotation.TargetApi;
import android.os.Bundle;

@TargetApi(9)
public class TJCOffersWebView extends TJAdUnitView {
    private static final String TAG = "Offers";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        TapjoyConnectCore.viewWillOpen(0);
        TapjoyConnectCore.viewDidOpen(0);
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (this.offersURL != null && this.webView != null && this.pauseCalled && this.redirectedActivity) {
            TapjoyLog.i(TAG, "onResume reload offer wall: " + this.offersURL);
            this.webView.loadUrl(this.offersURL);
            this.historyIndex++;
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (!this.skipOfferWall && isFinishing()) {
            TapjoyConnectCore.viewWillClose(0);
            TapjoyConnectCore.viewDidClose(0);
        }
    }
}
