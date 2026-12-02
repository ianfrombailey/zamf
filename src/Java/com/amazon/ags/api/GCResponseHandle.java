package com.amazon.ags.api;

import com.amazon.ags.api.RequestResponse;

public interface GCResponseHandle<T extends RequestResponse> {
    T getResponse();

    boolean isDone();
}
