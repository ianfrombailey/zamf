package com.skplanet.internal.dodo.dev;

import android.content.Context;
import android.webkit.WebChromeClient;

public class DevChromeClient extends WebChromeClient {
    private Context context;

    public DevChromeClient(Context ctx) {
        this.context = ctx;
    }

    @Override
    public void onConsoleMessage(String message, int lineNumber, String sourceID) {
    }
}
