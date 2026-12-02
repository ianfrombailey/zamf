package com.amazon.inapp.purchasing;

import android.content.Intent;
import android.os.Bundle;
import java.util.Collection;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

class SandboxRequestHandler$2 implements Runnable {
    final SandboxRequestHandler this$0;
    final String val$requestId;
    final PurchaseResponse val$response;
    final String val$sku;

    SandboxRequestHandler$2(SandboxRequestHandler this$0, String str, String str2, PurchaseResponse purchaseResponse) {
        this.this$0 = this$0;
        this.val$requestId = str;
        this.val$sku = str2;
        this.val$response = purchaseResponse;
    }

    @Override
    public void run() {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxRequestHandler", "Running Runnable for sendPurchaseRequest with requestId: " + this.val$requestId + " sku: " + this.val$sku);
        }
        PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
        if (purchasingObserver != null) {
            purchasingObserver.onPurchaseResponse(this.val$response);
        }
    }
}
