package com.amazon.inapp.purchasing;

import android.content.Context;

public class BasePurchasingObserver extends PurchasingObserver {
    public BasePurchasingObserver(Context context) {
        super(context);
    }

    @Override
    public void onGetUserIdResponse(GetUserIdResponse getUserIdResponse) {
    }

    @Override
    public void onItemDataResponse(ItemDataResponse itemDataResponse) {
    }

    @Override
    public void onPurchaseResponse(PurchaseResponse purchaseResponse) {
    }

    @Override
    public void onPurchaseUpdatesResponse(PurchaseUpdatesResponse purchaseUpdatesResponse) {
    }

    @Override
    public void onSdkAvailable(boolean z) {
    }
}
