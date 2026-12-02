package com.glu.plugins.aads.video;

import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.google.common.util.concurrent.AbstractService;
import com.google.common.util.concurrent.Service;
import com.jirbo.adcolony.AdColony;
import com.jirbo.adcolony.AdColonyV4VCListener;
import com.jirbo.adcolony.AdColonyVideoAd;
import com.jirbo.adcolony.AdColonyVideoListener;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

class AdColonyVideoAds extends AbstractService implements VideoAds {
    private static final String NETWORK_NAME = "adcolony";
    private VideoAdsCallbacks callbacks;
    private AdColonyVideoAd currentVideo;
    private boolean launched;
    private final XLogger log = XLoggerFactory.getXLogger(getClass());
    private final String rewardType;
    private AdColonyV4VCListener videoAwardListener;
    private AdColonyVideoListener videoFinishedListener;
    private final String zone;

    public AdColonyVideoAds(AAdsPlatformEnvironment platformEnvironment, VideoAdsCallbacks callbacks, String zone, String rewardType) {
        this.callbacks = callbacks;
        this.zone = zone;
        this.rewardType = rewardType;
    }

    private static boolean canWatchVideoAd(AdColonyVideoAd ad) {
        int caps = ad.getV4VCPlayCap();
        int count = ad.getV4VCPlays();
        boolean awardAvailable = ad.getV4VCAvailable();
        return awardAvailable && count < caps;
    }

    @Override
    public synchronized void init() {
        if (state() != Service.State.NEW) {
            throw new IllegalStateException("Can be initialized once");
        }
        startAndWait();
    }

    @Override
    public synchronized void destroy() {
        stopAndWait();
    }

    @Override
    public synchronized void prepareNextVideo() {
        assertRunning();
        if (this.currentVideo != null) {
            this.log.debug("Already prepared - ignore");
        } else {
            AdColonyVideoAd videoAd = new AdColonyVideoAd(this.zone);
            if (videoAd.getV4VCAmount() <= 0) {
                this.log.debug("Video exists, but not rewarded");
                this.callbacks.onPrepareVideoFailed(NETWORK_NAME, this.zone, new NoMoreVideosException("Video exists, but not rewarded"));
            } else {
                int count = videoAd.getV4VCPlays();
                int caps = videoAd.getV4VCPlayCap();
                this.log.debug("zone={}: {}/{}", this.zone, Integer.valueOf(count), Integer.valueOf(caps));
                if (count >= caps) {
                    this.log.debug("No more videos");
                    this.callbacks.onPrepareVideoFailed(NETWORK_NAME, this.zone, new NoMoreVideosException("Reached limit of videos a day"));
                } else {
                    this.log.debug("Can show another video");
                    this.currentVideo = videoAd;
                    this.callbacks.onPrepareVideoCompleted(NETWORK_NAME, this.zone, this.rewardType, getCurrentVideoRewardAmount());
                }
            }
        }
    }

    @Override
    public synchronized void launch() {
        assertRunning();
        if (this.launched) {
            this.log.debug("Already launched - ignore");
        } else {
            prepareNextVideo();
            if (this.currentVideo != null) {
                if (this.currentVideo.getV4VCAvailable()) {
                    this.log.debug("Launch video with reward");
                    this.currentVideo.showV4VC(this.videoFinishedListener);
                } else {
                    this.log.debug("Launch video without reward");
                    this.currentVideo.show(this.videoFinishedListener);
                }
                this.launched = true;
            } else {
                this.callbacks.onLaunchVideoFailed(NETWORK_NAME, this.zone, new NoMoreVideosException());
            }
        }
    }

    @Override
    public synchronized boolean isVideoAvailable() {
        assertRunning();
        return this.currentVideo != null;
    }

    @Override
    public synchronized int getCurrentVideoRewardAmount() {
        assertRunning();
        return this.currentVideo != null ? this.currentVideo.getV4VCAmount() : 0;
    }

    @Override
    public synchronized String getCurrentRewardType() {
        assertRunning();
        return this.rewardType;
    }

    @Override
    public synchronized String getCurrentVideoNetwork() {
        assertRunning();
        return NETWORK_NAME;
    }

    @Override
    protected void doStart() {
        this.videoFinishedListener = new AdColonyVideoListener() {
            @Override
            public void onAdColonyVideoStarted() {
                AdColonyVideoAds.this.log.entry(new Object[0]);
                AdColonyVideoAds.this.callbacks.onLaunchVideoStarted(AdColonyVideoAds.NETWORK_NAME, AdColonyVideoAds.this.zone);
            }

            @Override
            public void onAdColonyVideoFinished() {
                AdColonyVideoAds.this.log.entry(new Object[0]);
                AdColonyVideoAds.this.currentVideo = null;
                AdColonyVideoAds.this.launched = false;
                AdColonyVideoAds.this.callbacks.onLaunchVideoCompleted(AdColonyVideoAds.NETWORK_NAME, AdColonyVideoAds.this.zone);
            }
        };
        this.videoAwardListener = new AdColonyV4VCListener() {
            @Override
            public void onV4VCResult(boolean success, String currency, int amount) {
                AdColonyVideoAds.this.log.entry(Boolean.valueOf(success), currency, Integer.valueOf(amount));
                if (success) {
                    AdColonyVideoAds.this.callbacks.onVideoRewardReceived(AdColonyVideoAds.NETWORK_NAME, AdColonyVideoAds.this.zone, AdColonyVideoAds.this.rewardType, amount);
                } else {
                    AdColonyVideoAds.this.log.warn("No reward for watching video: zone={}, currency={}, amount={}", AdColonyVideoAds.this.zone, currency, Integer.valueOf(amount));
                    AdColonyVideoAds.this.callbacks.onVideoRewardFailed(AdColonyVideoAds.NETWORK_NAME, AdColonyVideoAds.this.zone, new VideoRewardUnavailableException());
                }
            }
        };
        AdColony.addV4VCListener(this.videoAwardListener);
        notifyStarted();
    }

    @Override
    protected void doStop() {
        AdColony.removeV4VCListener(this.videoAwardListener);
        this.currentVideo = null;
        this.videoFinishedListener = null;
        this.videoAwardListener = null;
        notifyStopped();
    }

    private void assertRunning() {
        if (!isRunning()) {
            throw new IllegalStateException("Not initialized");
        }
    }
}
