package com.amazon.ags.api.whispersync;

public interface RevertBlobCallback extends RevertCallback {
    boolean onRevertedGameData(byte[] bArr);
}
