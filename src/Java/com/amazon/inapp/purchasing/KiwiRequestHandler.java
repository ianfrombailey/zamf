package com.amazon.inapp.purchasing;

import com.amazon.android.Kiwi;
import java.util.Set;

final class KiwiRequestHandler implements RequestHandler {
    static final String HANDLER_THREAD_NAME = "KiwiRequestHandlerHandlerThread";
    private static final String TAG = "KiwiRequestHandler";
    private final HandlerAdapter _handler = HandlerManager.getHandlerAdapter(HANDLER_THREAD_NAME);

    KiwiRequestHandler() {
    }

    @Override
    public void sendContentDownloadRequest(String str, String str2, String str3) {
    }

    @Override
    public void sendGetUserIdRequest(final String requestId) {
        if (Logger.isTraceOn()) {
            Logger.trace(TAG, "sendGetUserIdRequest");
        }
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                Kiwi.addCommandToCommandTaskPipeline(new KiwiGetUserIdCommandTask(requestId));
            }
        });
    }

    @Override
    public void sendPurchaseRequest(final String requestId, final String sku) {
        if (Logger.isTraceOn()) {
            Logger.trace(TAG, "sendPurchaseRequest");
        }
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                Kiwi.addCommandToCommandTaskPipeline(new KiwiPurchaseRequestCommandTask(requestId, sku));
            }
        });
    }

    @Override
    public void sendItemDataRequest(final Set<String> skus, final String requestId) {
        if (Logger.isTraceOn()) {
            Logger.trace(TAG, "sendItemDataRequest");
        }
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                Kiwi.addCommandToCommandTaskPipeline(new KiwiGetItemDataRequestCommandTask(skus, requestId));
            }
        });
    }

    @Override
    public void sendPurchaseUpdatesRequest(final Offset offset, final String requestId) {
        if (Logger.isTraceOn()) {
            Logger.trace(TAG, "sendPurchaseUpdatesRequest");
        }
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                Kiwi.addCommandToCommandTaskPipeline(new KiwiPurchaseUpdatesCommandTask(offset, requestId));
            }
        });
    }

    @Override
    public void sendPurchaseResponseReceivedRequest(final String requestId) {
        if (Logger.isTraceOn()) {
            Logger.trace(TAG, "sendPurchaseResponseReceivedRequest");
        }
        this._handler.post(new Runnable() {
            @Override
            public void run() {
                Kiwi.addCommandToCommandTaskPipeline(new KiwiResponseReceivedCommandTask(requestId));
            }
        });
    }
}
