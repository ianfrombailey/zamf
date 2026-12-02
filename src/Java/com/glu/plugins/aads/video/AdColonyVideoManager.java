package com.glu.plugins.aads.video;

import android.app.Activity;
import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.glu.plugins.aads._amiscutils.AndroidUtils;
import com.google.common.base.Preconditions;
import com.google.common.util.concurrent.AbstractService;
import com.google.common.util.concurrent.Service;
import com.jirbo.adcolony.AdColony;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutionException;

public class AdColonyVideoManager extends AbstractService {
    private String appVersion;
    private String[] args;
    private VideoAdsCallbacks callbacks;
    private AAdsPlatformEnvironment platformEnvironment;
    private String[] rewardTypes;
    private ArrayList<VideoAds> videos;

    public AdColonyVideoManager(AAdsPlatformEnvironment platformEnvironment, VideoAdsCallbacks callbacks, String appID, String appVersion, List<String> zones, List<String> rewardTypes) {
        Preconditions.checkNotNull(platformEnvironment, "platformEnvironment == null");
        Preconditions.checkNotNull(callbacks, "callbacks == null");
        Preconditions.checkNotNull(appID, "appID == null");
        Preconditions.checkNotNull(appVersion, "appVersion == null");
        Preconditions.checkNotNull(zones, "zones == null");
        Preconditions.checkArgument(zones.size() == rewardTypes.size(), "zones.size() != rewardTypes.size()");
        this.platformEnvironment = platformEnvironment;
        this.callbacks = callbacks;
        this.appVersion = appVersion;
        this.videos = new ArrayList<>(zones.size());
        int zoneCount = zones.size();
        this.args = new String[zoneCount + 1];
        this.rewardTypes = new String[zoneCount];
        this.args[0] = appID;
        for (int i = 0; i < zoneCount; i++) {
            this.args[i + 1] = zones.get(i);
            this.rewardTypes[i] = rewardTypes.get(i);
        }
    }

    public void init() {
        if (state() != Service.State.NEW) {
            throw new IllegalStateException("Can be initialized once");
        }
        startAndWait();
    }

    public void destroy() {
        stopAndWait();
    }

    public void onResume(Activity activity) {
        if (isRunning()) {
            AdColony.resume(activity);
        }
    }

    public void onPause(Activity activity) {
        if (isRunning()) {
            AdColony.pause();
        }
    }

    public void setCustomID(String id) {
        AdColony.setCustomID(id);
    }

    public void prepareNextVideo(String rewardType) {
        Preconditions.checkNotNull(rewardType, "prepareNextVideo(null)");
        for (VideoAds vid : this.videos) {
            if (vid.getCurrentRewardType().equals(rewardType)) {
                vid.prepareNextVideo();
                return;
            }
        }
        AAds.LogError("Attempted to prepare a video that doesn't exist");
    }

    public boolean isVideoAdAvailable(String rewardType) {
        Preconditions.checkNotNull(rewardType, "isVideoAdAvailable(null)");
        for (VideoAds vid : this.videos) {
            if (vid.getCurrentRewardType().equals(rewardType)) {
                return vid.isVideoAvailable();
            }
        }
        AAds.LogError("attempted to check for a video that doesn't exist");
        return false;
    }

    public void launch(String rewardType) {
        Preconditions.checkNotNull(rewardType, "isVideoAdAvailable(null)");
        for (VideoAds vid : this.videos) {
            if (vid.getCurrentRewardType().equals(rewardType) && vid.isVideoAvailable()) {
                vid.launch();
                return;
            }
        }
        AAds.LogError("Attempted to play video that is not available");
    }

    public VideoAds newVideoAds(VideoAdsCallbacks callbacks, String zone, String rewardType) {
        assertRunning();
        return new AdColonyVideoAds(this.platformEnvironment, callbacks, zone, rewardType);
    }

    @Override
    protected void doStart() {
        try {
            AndroidUtils.runOnUIThreadBlocking(new Runnable() {
                @Override
                public void run() {
                    AdColony.configure(AdColonyVideoManager.this.platformEnvironment.getCurrentActivity(), AdColonyVideoManager.this.appVersion, AdColonyVideoManager.this.args);
                    AdColony.resume(AdColonyVideoManager.this.platformEnvironment.getCurrentActivity());
                }
            });
            notifyStarted();
            for (int i = 0; i < this.rewardTypes.length; i++) {
                VideoAds temp = newVideoAds(this.callbacks, this.args[i + 1], this.rewardTypes[i]);
                temp.init();
                this.videos.add(temp);
            }
        } catch (InterruptedException e) {
            notifyFailed(e);
        } catch (ExecutionException e2) {
            notifyFailed(e2);
        }
    }

    @Override
    protected void doStop() {
        AdColony.pause();
        this.platformEnvironment = null;
        this.appVersion = null;
        this.args = null;
        notifyStopped();
    }

    private void assertRunning() {
        if (!isRunning()) {
            throw new IllegalStateException("Not initialized");
        }
    }
}
