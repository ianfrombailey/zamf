package com.glu.plugins.aads.video;

public abstract class VideoAdsException extends Exception {
    public VideoAdsException() {
    }

    public VideoAdsException(String detailMessage) {
        super(detailMessage);
    }

    public VideoAdsException(String detailMessage, Throwable throwable) {
        super(detailMessage, throwable);
    }

    public VideoAdsException(Throwable throwable) {
        super(throwable);
    }
}
