package com.glu.plugins.ainapppurchase.tstore;

import android.os.Bundle;

final class RequestResult {
    private final int code;
    private final String id;
    private final String message;

    public RequestResult(Bundle bundle) {
        if (bundle == null) {
            throw new IllegalArgumentException("bundle == null");
        }
        this.code = bundle.getInt("req.rescode", -1);
        this.message = bundle.getString("req.resmsg");
        this.id = bundle.getString("req.id");
    }

    public int code() {
        return this.code;
    }

    public String message() {
        return this.message;
    }

    public String id() {
        return this.id;
    }
}
