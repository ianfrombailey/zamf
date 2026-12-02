package com.amazon.inapp.purchasing;

import android.content.Intent;
import android.os.Bundle;
import java.util.Collection;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

class SandboxRequestHandler$4 implements Runnable {
    final SandboxRequestHandler this$0;
    final String val$location;
    final ContentDownloadResponse val$response;
    final String val$sku;

    SandboxRequestHandler$4(SandboxRequestHandler this$0, String str, String str2, ContentDownloadResponse contentDownloadResponse) {
        this.this$0 = this$0;
        this.val$sku = str;
        this.val$location = str2;
        this.val$response = contentDownloadResponse;
    }

    @Override
    public void run() {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxRequestHandler", "Running runnable for sentContentDonwloadRequest with sku " + this.val$sku + " and location " + this.val$location);
        }
        PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
        if (purchasingObserver != null) {
            purchasingObserver.onContentDownloadResponse(this.val$response);
        }
    }
}
