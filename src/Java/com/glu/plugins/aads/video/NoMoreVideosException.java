package com.glu.plugins.aads.video;

public class NoMoreVideosException extends VideoAdsException {
    public NoMoreVideosException() {
    }

    public NoMoreVideosException(String detailMessage) {
        super(detailMessage);
    }

    public NoMoreVideosException(String detailMessage, Throwable throwable) {
        super(detailMessage, throwable);
    }

    public NoMoreVideosException(Throwable throwable) {
        super(throwable);
    }
}
