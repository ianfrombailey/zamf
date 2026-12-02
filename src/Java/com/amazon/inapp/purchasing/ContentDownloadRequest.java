package com.amazon.inapp.purchasing;

final class ContentDownloadRequest extends Request {
    private final String _location;
    private final String _sku;

    ContentDownloadRequest(String str, String str2) {
        Validator.validateNotNull(str, "sku");
        Validator.validateNotNull(str2, "location");
        this._sku = str;
        this._location = str2;
    }

    @Override
    Runnable getRunnable() {
        return new Runnable() {
            @Override
            public void run() {
                ImplementationFactory.getRequestHandler().sendContentDownloadRequest(ContentDownloadRequest.this._sku, ContentDownloadRequest.this._location, ContentDownloadRequest.this.getRequestId());
            }
        };
    }
}
