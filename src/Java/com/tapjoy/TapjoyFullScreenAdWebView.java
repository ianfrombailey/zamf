package com.tapjoy;

import android.os.Bundle;

public class TapjoyFullScreenAdWebView extends TJAdUnitView {
    private static final String TAG = "Full Screen Ad";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        TapjoyLog.i(TAG, "TapjoyFullScreenAdWebView onCreate");
        super.onCreate(savedInstanceState);
        TapjoyConnectCore.viewWillOpen(1);
        TapjoyConnectCore.viewDidOpen(1);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) {
            TapjoyConnectCore.viewWillClose(1);
            TapjoyConnectCore.viewDidClose(1);
        }
    }
}
