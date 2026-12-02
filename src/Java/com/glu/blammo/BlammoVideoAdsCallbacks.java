package com.glu.blammo;

import com.glu.plugins.aads.video.VideoAdsCallbacks;

// video ad events are not used by the game.
public class BlammoVideoAdsCallbacks implements VideoAdsCallbacks {
    @Override
    public void onPrepareVideoCompleted(String network, String zoneID, String type, int amount) {
    }

    @Override
    public void onPrepareVideoFailed(String network, String zoneID, Throwable throwable) {
    }

    @Override
    public void onLaunchVideoStarted(String network, String zoneID) {
    }

    @Override
    public void onLaunchVideoCompleted(String network, String zoneID) {
    }

    @Override
    public void onLaunchVideoFailed(String network, String zoneID, Throwable throwable) {
    }

    @Override
    public void onVideoRewardReceived(String network, String zoneID, String type, int amount) {
    }

    @Override
    public void onVideoRewardFailed(String network, String zoneID, Throwable throwable) {
    }
}
