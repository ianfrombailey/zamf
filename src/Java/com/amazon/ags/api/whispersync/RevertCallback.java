package com.amazon.ags.api.whispersync;

import com.amazon.ags.api.ErrorCode;

public interface RevertCallback {
    void onPlayerCancelled();

    void onRevertFailure(ErrorCode errorCode);
}
