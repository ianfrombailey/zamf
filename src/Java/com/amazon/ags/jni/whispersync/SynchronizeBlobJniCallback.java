package com.amazon.ags.jni.whispersync;

import com.amazon.ags.api.ErrorCode;
import com.amazon.ags.api.whispersync.SynchronizeBlobCallback;

public class SynchronizeBlobJniCallback implements SynchronizeBlobCallback {
    private static final String TAG = SynchronizeBlobJniCallback.class.getSimpleName();
    protected long m_CallbackPointer;
    protected int m_DeveloperTag;

    public SynchronizeBlobJniCallback(int developerTag, long callbackPointer) {
        this.m_DeveloperTag = developerTag;
        this.m_CallbackPointer = callbackPointer;
    }

    @Override
    public void onAlreadySynchronized() {
        WhisperSyncJni.getSynchronizeBlobAlreadySynchronized(this.m_CallbackPointer, this.m_DeveloperTag);
    }

    @Override
    public void onConflictDeferral() {
        WhisperSyncJni.getSynchronizeBlobConflictDeferral(this.m_CallbackPointer, this.m_DeveloperTag);
    }

    @Override
    public void onGameUploadSuccess() {
        WhisperSyncJni.getSynchronizeBlobGameUploadSuccess(this.m_CallbackPointer, this.m_DeveloperTag);
    }

    @Override
    public void onSynchronizeFailure(ErrorCode errorCode) {
        WhisperSyncJni.getSynchronizeBlobSynchronizeFailure(this.m_CallbackPointer, errorCode.ordinal(), this.m_DeveloperTag);
    }

    @Override
    public boolean onNewGameData(byte[] data) {
        return WhisperSyncJni.getSynchronizeBlobResponseNewGameData(data, this.m_CallbackPointer, this.m_DeveloperTag);
    }
}
