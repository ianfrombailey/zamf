package com.amazon.ags.api;

import com.amazon.ags.api.RequestResponse;

public interface AGResponseCallback<T extends RequestResponse> {
    void onComplete(T t);
}
