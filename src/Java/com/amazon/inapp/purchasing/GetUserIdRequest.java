package com.amazon.inapp.purchasing;

final class GetUserIdRequest extends Request {
    GetUserIdRequest() {
    }

    @Override
    Runnable getRunnable() {
        return new Runnable() {
            @Override
            public void run() {
                ImplementationFactory.getRequestHandler().sendGetUserIdRequest(GetUserIdRequest.this.getRequestId());
            }
        };
    }
}
