package com.jirbo.adcolony;

import android.app.Activity;
import android.content.Intent;

public final class AdColonyVideoAd {
    static int vc_amount;
    static String vc_name;
    static volatile boolean video_playing;
    boolean for_vc;
    AdColonyImage img_exit_normal;
    AdColonyImage img_exit_pressed;
    AdColonyVideoListener listener;
    String tracking_rand;
    String tracking_timestamp;
    AdManager.VideoInfo video_info;
    String zone_id;
    AdManager.VideoZoneInfo zone_info;

    public AdColonyVideoAd() {
        this.zone_info = AdColony.adManager().findVideoZoneInfo();
        if (this.zone_info != null) {
            this.zone_id = this.zone_info.zone();
        }
        isReady();
    }

    public AdColonyVideoAd(String zone_id) {
        this.zone_id = zone_id;
        isReady();
    }

    public boolean isReady() {
        if (!AdColonyDialog.isReady() || !AdColonyVideoDialog.isReady()) {
            return false;
        }
        if (this.img_exit_normal == null) {
            AdManager.ResourceGroup resources = AdColony.adManager().resources;
            if (!resources.isReady("close-button-normal") || !resources.isReady("close-button-pushed")) {
                return false;
            }
            this.img_exit_normal = new AdColonyImage(resources.get("close-button-normal").filepath());
            this.img_exit_pressed = new AdColonyImage(resources.get("close-button-pushed").filepath());
        }
        return AdColony.adManager().isVideoAvailable();
    }

    public boolean show(AdColonyVideoListener listener) {
        return show(listener, false);
    }

    public void offerV4VC(AdColonyVideoListener listener, boolean show_result) {
        if (getV4VCAvailable()) {
            vc_name = this.zone_info.vcRewardName();
            vc_amount = this.zone_info.vcRewardAmount();
            this.listener = listener;
            AdColony.vc_post_popup = show_result;
            new AdColonyDialog(vc_amount + " " + vc_name + ".", AdColonyDialog.pre_popup, this);
            return;
        }
        if (isReady()) {
            new AdColonyDialog("", AdColonyDialog.maxed_out, this);
        }
    }

    public boolean showV4VC(AdColonyVideoListener listener) {
        return showV4VC(listener, false);
    }

    public boolean showV4VC(AdColonyVideoListener listener, boolean show_result) {
        AdColony.vc_post_popup = show_result;
        if (!getV4VCAvailable()) {
            this.listener = listener;
            onFinished(false);
            return false;
        }
        vc_name = this.zone_info.vcRewardName();
        vc_amount = this.zone_info.vcRewardAmount();
        return show(listener, true);
    }

    boolean show(AdColonyVideoListener listener, boolean for_vc) {
        this.listener = listener;
        this.for_vc = for_vc;
        if (this.zone_id == null) {
            this.zone_info = AdColony.adManager().findVideoZoneInfo();
        } else {
            this.zone_info = AdColony.adManager().findVideoZoneInfo(this.zone_id);
        }
        if (!AdColony.ads_disabled && this.zone_info != null && !video_playing) {
            this.video_info = this.zone_info.chooseVideo();
            if (this.video_info != null && this.video_info.isReady() && this.zone_info.updateCurInterval()) {
                this.tracking_timestamp = "" + (System.currentTimeMillis() / 1000);
                this.tracking_rand = "" + ((int) (Math.random() * 32768.0d));
                ReportingManager.logVideoRequest(this);
                this.zone_info.setCurPlays(this.zone_info.getCurPlays() + 1);
                video_playing = true;
                ReportingManager.logVideoStart(this);
                Activity activity = AdColony.activity();
                AdColonyVideo.video_ad = this;
                AdColonyVideo.video_finished = false;
                AdColonyVideo.video_seek_to_ms = 0;
                AdColonyVideo.video_width = 0;
                AdColonyVideo.video_height = 0;
                AdColonyVideo.is_replay = false;
                if (listener != null) {
                    listener.onAdColonyVideoStarted();
                }
                if (AdColony.is_tablet) {
                    activity.startActivity(new Intent(activity, AdColonyOverlay.class));
                    return true;
                }
                activity.startActivity(new Intent(activity, AdColonyFullscreen.class));
                return true;
            }
        }
        onFinished(false);
        return false;
    }

    public boolean getV4VCAvailable() {
        if (refreshZoneInfo()) {
            return this.zone_info.V4VCAvailable();
        }
        return false;
    }

    public int getV4VCAmount() {
        if (refreshZoneInfo()) {
            return this.zone_info.vcRewardAmount();
        }
        return 0;
    }

    public String getV4VCName() {
        return refreshZoneInfo() ? this.zone_info.vcRewardName() : "undefined";
    }

    boolean refreshZoneInfo() {
        if (this.zone_id == null) {
            return false;
        }
        this.zone_info = AdColony.adManager().findVideoZoneInfo(this.zone_id);
        return this.zone_info != null;
    }

    void onFinished(boolean success) {
        video_playing = false;
        if (success && this.for_vc) {
            this.zone_info.awardVirtualCurrency();
            if (AdColony.vc_post_popup) {
                AdColony.on_vc_success_handler.obtainMessage(0, this).sendToTarget();
                return;
            }
        }
        if (this.listener != null) {
            this.listener.onAdColonyVideoFinished();
        }
    }

    public int getV4VCPlays() {
        if (refreshZoneInfo()) {
            return this.zone_info.getCurVCPlays();
        }
        return 0;
    }

    public int getV4VCPlayCap() {
        if (refreshZoneInfo()) {
            return this.zone_info.vcPlaycap();
        }
        return 0;
    }

    void track(String type) {
        JSON.JSObject urls = this.video_info.properties.get(type);
        if (urls != null) {
            for (int i = 0; i < urls.count(); i++) {
                String url = urls.get(i).toString();
                ReportingManager.submitTrackingURL(replace(replace(url, "[ADCOLONY_TIMESTAMP]", this.tracking_timestamp), "[ADCOLONY_RAND]", this.tracking_rand));
            }
        }
    }

    String replace(String url, String placeholder, String new_value) {
        int index = url.indexOf(placeholder);
        while (index >= 0) {
            url = url.substring(0, index) + new_value + url.substring(placeholder.length() + index);
            index = url.indexOf(placeholder);
        }
        return url;
    }
}
