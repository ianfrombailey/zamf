package com.glu.plugins.aads.video;

import com.google.common.util.concurrent.AbstractIdleService;
import com.google.common.util.concurrent.Service;

public class VideoAdsImpl extends AbstractIdleService implements VideoAds {
    @Override
    public void init() {
        if (state() != Service.State.NEW) {
            throw new IllegalStateException("Can be initialized once");
        }
        startAndWait();
    }

    @Override
    public void destroy() {
        stopAndWait();
    }

    @Override
    public void prepareNextVideo() {
        assertRunning();
    }

    @Override
    public void launch() {
        assertRunning();
    }

    @Override
    public boolean isVideoAvailable() {
        assertRunning();
        return false;
    }

    @Override
    public int getCurrentVideoRewardAmount() {
        assertRunning();
        return 0;
    }

    @Override
    public String getCurrentRewardType() {
        assertRunning();
        return null;
    }

    @Override
    public String getCurrentVideoNetwork() {
        assertRunning();
        return null;
    }

    @Override
    protected void startUp() throws Exception {
    }

    @Override
    protected void shutDown() throws Exception {
    }

    private void assertRunning() {
        if (!isRunning()) {
            throw new IllegalStateException("Not initialized");
        }
    }
}
