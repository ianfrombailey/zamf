package com.jirbo.adcolony;

import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Handler;
import android.os.Message;
import android.util.AttributeSet;
import android.view.Display;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;

public class AdColonyBannerAd extends FrameLayout {
    int banner_width = 320;
    int banner_height = 50;
    boolean custom;
    boolean hidden;
    boolean loaded;
    Handler refresh_handler = new Handler() {
        @Override
        public void handleMessage(Message m) {
            if (!AdColony.isConfigured() || !AdColony.activity().isFinishing()) {
                AdColonyBannerAd.this.refresh();
            }
        }
    };
    String url;
    WebView web_view;
    String zone_id;
    AdManager.BannerZoneInfo zone_info;

    public AdColonyBannerAd(Context context, AttributeSet attributes) {
        super(context, attributes);
        this.web_view = new WebView(context);
        String tag_value = attributes.getAttributeValue("http://schemas.android.com/apk/res/android", "tag");
        if (tag_value != null) {
            String[] tags = tag_value.split("\\|");
            for (String tag : tags) {
                if (tag.startsWith("url:")) {
                    this.custom = true;
                    this.url = tag.substring(4);
                } else if (tag.startsWith("zone:")) {
                    this.zone_id = tag.substring(5);
                } else if (tag.startsWith("width:")) {
                    try {
                        this.banner_width = Integer.parseInt(tag.substring(6));
                    } catch (NumberFormatException e) {
                        AdColony.logError("Malformed 'width' in banner layout - must be followed by an integer number of pixels (do not specify 'px').");
                    }
                } else if (tag.startsWith("height:")) {
                    try {
                        this.banner_height = Integer.parseInt(tag.substring(7));
                    } catch (NumberFormatException e2) {
                        AdColony.logError("Malformed 'height' in banner layout - must be followed by an integer number of pixels (do not specify 'px').");
                    }
                } else {
                    AdColony.logError("Malformed tag '" + tag + "' in banner layout.");
                }
            }
        }
        init();
    }

    public AdColonyBannerAd(Context context) {
        super(context);
        this.web_view = new WebView(context);
        init();
    }

    public AdColonyBannerAd(Context context, String zone_id) {
        super(context);
        this.zone_id = zone_id;
        this.web_view = new WebView(context);
        init();
    }

    public AdColonyBannerAd(Context context, String url, int banner_width, int banner_height) {
        super(context);
        this.web_view = new WebView(context);
        this.url = url;
        this.banner_width = banner_width;
        this.banner_height = banner_height;
        this.custom = true;
        init();
    }

    protected void init() {
        this.web_view.setWebViewClient(new WebViewClient() {
            @Override
            public void onReceivedError(WebView view, int errorCode, String description, String failing_url) {
                AdColony.logError("BannerAd WebView error: " + description);
            }

            @Override
            public void onPageFinished(WebView view, String url) {
                AdColonyBannerAd.this.loaded = true;
                if (!AdColonyBannerAd.this.hidden) {
                    AdColonyBannerAd.this.removeAllViews();
                    AdColonyBannerAd.this.addView(AdColonyBannerAd.this.web_view, new FrameLayout.LayoutParams(AdColonyBannerAd.this.getWidth(), AdColonyBannerAd.this.getHeight(), 17));
                }
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url));
                AdColony.activity().startActivity(intent);
                return true;
            }
        });
        this.web_view.setVerticalScrollbarOverlay(true);
        this.web_view.setHorizontalScrollbarOverlay(true);
        if (AdColony.isConfigured()) {
            refresh();
        } else {
            this.refresh_handler.sendMessageDelayed(this.refresh_handler.obtainMessage(0), 100L);
        }
    }

    public boolean isHidden() {
        return this.hidden;
    }

    public void show() {
        if (this.hidden) {
            this.hidden = false;
            if (this.loaded) {
                removeAllViews();
                addView(this.web_view, new FrameLayout.LayoutParams(getWidth(), getHeight(), 17));
            }
        }
    }

    public void hide() {
        if (!this.hidden) {
            this.hidden = true;
            if (this.loaded) {
                removeAllViews();
            }
        }
    }

    public void refresh() {
        int i;
        if (!AdColony.isConfigured()) {
            this.refresh_handler.sendMessageDelayed(this.refresh_handler.obtainMessage(0), 100L);
            return;
        }
        if (!this.custom) {
            if (this.zone_id == null && this.zone_info != null) {
                this.zone_id = this.zone_info.zone();
            }
            this.zone_info = AdColony.adManager().findBannerZoneInfo(this.zone_id);
            if (this.zone_info == null || AdColony.ads_disabled || !this.zone_info.properties.getString("active").equals("YES")) {
                this.refresh_handler.sendMessageDelayed(this.refresh_handler.obtainMessage(0), 5000);
                return;
            }
            int reload_period = this.zone_info.properties.getInt("reload_period", 0) * 1000;
            if (reload_period > 0) {
                this.refresh_handler.sendMessageDelayed(this.refresh_handler.obtainMessage(0), reload_period);
            }
            this.url = this.zone_info.properties.getString("url");
        }
        if ((this.banner_width == 0 || this.banner_height == 0) && (i = this.url.indexOf("windowtype=banner")) != -1) {
            String part = this.url.substring("windowtype=banner".length() + i);
            int i2 = part.indexOf(38);
            if (i2 != -1) {
                part = part.substring(0, i2);
            }
            String[] dims = part.split("x");
            try {
                this.banner_width = Integer.parseInt(dims[0]);
                this.banner_height = Integer.parseInt(dims[1]);
            } catch (Exception e) {
                this.banner_width = 320;
                this.banner_height = 50;
            }
        }
        AdColony.logInfo("Banner URL:  " + this.url);
        AdColony.logInfo("Size: " + this.banner_width + "x" + this.banner_height);
        this.web_view.loadUrl(this.url);
    }

    @Override
    public void onSizeChanged(int w, int h, int old_w, int old_h) {
        super.onSizeChanged(w, h, old_w, old_h);
        if (w != 0 && h != 0) {
            if (this.loaded && !this.hidden) {
                this.loaded = false;
                removeAllViews();
            }
            if (this.banner_width != 0 && this.banner_height != 0) {
                Display display = AdColony.activity().getWindowManager().getDefaultDisplay();
                display.getWidth();
                display.getHeight();
                this.web_view.setInitialScale((int) (100.0d * (((double) w) / ((double) this.banner_width))));
            }
        }
    }
}
