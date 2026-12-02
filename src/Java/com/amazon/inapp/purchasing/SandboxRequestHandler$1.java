package com.amazon.inapp.purchasing;

import android.content.Intent;
import android.os.Bundle;
import java.util.Collection;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

class SandboxRequestHandler$1 implements Runnable {
    final SandboxRequestHandler this$0;
    final String val$location;
    final String val$sku;

    SandboxRequestHandler$1(SandboxRequestHandler this$0, String str, String str2) {
        this.this$0 = this$0;
        this.val$sku = str;
        this.val$location = str2;
    }

    @Override
    public void run() {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxRequestHandler", "Running runnable for sentContentDonwloadRequest with sku " + this.val$sku + " and location " + this.val$location);
        }
        if (PurchasingManager.getPurchasingObserver() != null) {
        }
    }
}
