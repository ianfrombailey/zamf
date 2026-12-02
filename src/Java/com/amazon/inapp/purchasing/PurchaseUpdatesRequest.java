package com.amazon.inapp.purchasing;

final class PurchaseUpdatesRequest extends Request {
    private final Offset _offset;

    PurchaseUpdatesRequest(Offset offset) {
        Validator.validateNotNull(offset, "offset");
        this._offset = offset;
    }

    @Override
    Runnable getRunnable() {
        return new Runnable() {
            @Override
            public void run() {
                ImplementationFactory.getRequestHandler().sendPurchaseUpdatesRequest(PurchaseUpdatesRequest.this._offset, PurchaseUpdatesRequest.this.getRequestId());
            }
        };
    }
}
