package com.amazon.inapp.purchasing;

import android.content.Intent;
import android.os.Bundle;
import java.util.Collection;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

class SandboxRequestHandler$3 implements Runnable {
    final SandboxRequestHandler this$0;
    final ItemDataResponse val$response;
    final Set val$skus;

    SandboxRequestHandler$3(SandboxRequestHandler this$0, Set set, ItemDataResponse itemDataResponse) {
        this.this$0 = this$0;
        this.val$skus = set;
        this.val$response = itemDataResponse;
    }

    @Override
    public void run() {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxRequestHandler", "Running Runnable for sendItemDataRequest with SKUs: " + this.val$skus);
        }
        PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
        if (purchasingObserver != null) {
            purchasingObserver.onItemDataResponse(this.val$response);
        }
    }
}
