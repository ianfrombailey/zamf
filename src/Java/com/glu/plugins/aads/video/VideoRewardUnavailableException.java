package com.glu.plugins.aads.video;

public class VideoRewardUnavailableException extends VideoAdsException {
    public VideoRewardUnavailableException() {
    }

    public VideoRewardUnavailableException(String detailMessage) {
        super(detailMessage);
    }

    public VideoRewardUnavailableException(String detailMessage, Throwable throwable) {
        super(detailMessage, throwable);
    }

    public VideoRewardUnavailableException(Throwable throwable) {
        super(throwable);
    }
}
