package com.amazon.ags.api.whispersync;

import com.amazon.ags.api.ErrorCode;

public interface SynchronizeCallback {
    void onAlreadySynchronized();

    void onConflictDeferral();

    void onGameUploadSuccess();

    void onSynchronizeFailure(ErrorCode errorCode);
}
