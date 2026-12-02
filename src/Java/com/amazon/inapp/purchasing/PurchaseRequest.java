package com.amazon.inapp.purchasing;

class PurchaseRequest extends Request {
    private final String _sku;

    PurchaseRequest(String str) {
        Validator.validateNotNull(str, "sku");
        this._sku = str;
    }

    @Override
    Runnable getRunnable() {
        return new Runnable() {
            @Override
            public void run() {
                ImplementationFactory.getRequestHandler().sendPurchaseRequest(PurchaseRequest.this._sku, PurchaseRequest.this.getRequestId());
            }
        };
    }
}
