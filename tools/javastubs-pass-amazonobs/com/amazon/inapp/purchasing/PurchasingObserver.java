package com.amazon.inapp.purchasing;

// compile-only: PurchasingObserver plus a method the original code calls but the dex class lacks (see USERS).

import android.content.Context;
import java.lang.ref.WeakReference;

public abstract class PurchasingObserver {
    private WeakReference<Context> _contextReference;

    public PurchasingObserver(Context context) {
        if (context == null) {
            throw new IllegalArgumentException("Provided Context must not be null");
        }
        this._contextReference = new WeakReference<>(context.getApplicationContext());
    }

    final Context getContext() {
        return this._contextReference.get();
    }

    public abstract void onGetUserIdResponse(GetUserIdResponse getUserIdResponse);

    public abstract void onItemDataResponse(ItemDataResponse itemDataResponse);

    public abstract void onPurchaseResponse(PurchaseResponse purchaseResponse);

    public abstract void onPurchaseUpdatesResponse(PurchaseUpdatesResponse purchaseUpdatesResponse);

    public abstract void onSdkAvailable(boolean z);

    // the call SandboxRequestHandler$4 makes, which the dex's PurchasingObserver doesn't have
    public void onContentDownloadResponse(ContentDownloadResponse contentDownloadResponse) {
    }
}
