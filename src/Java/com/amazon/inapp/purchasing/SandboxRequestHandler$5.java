package com.amazon.inapp.purchasing;

import android.content.Intent;
import android.os.Bundle;
import java.util.Collection;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

class SandboxRequestHandler$5 implements Runnable {
    final SandboxRequestHandler this$0;
    final Offset val$offset;
    final PurchaseUpdatesResponse val$response;

    SandboxRequestHandler$5(SandboxRequestHandler this$0, Offset offset, PurchaseUpdatesResponse purchaseUpdatesResponse) {
        this.this$0 = this$0;
        this.val$offset = offset;
        this.val$response = purchaseUpdatesResponse;
    }

    @Override
    public void run() {
        if (Logger.isTraceOn()) {
            Logger.trace("SandboxRequestHandler", "Running runnable for sendPurchaseUpdatesRequest with offset " + this.val$offset.toString());
        }
        PurchasingObserver purchasingObserver = PurchasingManager.getPurchasingObserver();
        if (purchasingObserver != null) {
            purchasingObserver.onPurchaseUpdatesResponse(this.val$response);
        }
    }
}
