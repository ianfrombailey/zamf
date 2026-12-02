package com.jirbo.adcolony;

import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.TimeZone;

class PendingEntry {
    String ad_id;
    boolean for_vc;
    String time;
    String type;
    String url;
    boolean vc_client_side;
    String video_id;
    String zone_id;

    static String timeOffset() {
        SimpleDateFormat formatter = new SimpleDateFormat("Z", Locale.US);
        return formatter.format(new Date());
    }

    PendingEntry(String type, String url) {
        this.type = type;
        this.url = url;
    }

    PendingEntry(String type, AdColonyVideoAd video_ad, AdManager.VideoInfo video_info, boolean for_vc) {
        this.type = type;
        this.for_vc = for_vc;
        AdManager.VideoZoneInfo zone_info = video_ad.zone_info;
        this.zone_id = zone_info.zone();
        this.vc_client_side = zone_info.clientSideVC();
        SimpleDateFormat formatter = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss'Z'", Locale.US);
        formatter.setTimeZone(TimeZone.getTimeZone("GMT"));
        this.time = formatter.format(new Date());
        if (video_info != null) {
            this.ad_id = video_info.adID();
            this.video_id = video_info.videoID();
            int i = this.video_id.indexOf(88);
            try {
                int version = Integer.parseInt(this.video_id.substring(i + 1));
                if (version != 0) {
                    this.time += "-" + version;
                }
            } catch (NumberFormatException e) {
            }
            if (for_vc) {
                this.time += "v";
            }
            this.video_id = video_info.videoURL();
            this.video_id = this.video_id.substring(this.video_id.lastIndexOf(47) + 1);
        }
    }

    public String toString() {
        return this.type + " : " + this.zone_id;
    }
}
