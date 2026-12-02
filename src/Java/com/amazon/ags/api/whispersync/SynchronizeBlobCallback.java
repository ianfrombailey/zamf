package com.amazon.ags.api.whispersync;

public interface SynchronizeBlobCallback extends SynchronizeCallback {
    boolean onNewGameData(byte[] bArr);
}
