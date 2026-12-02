package com.tapjoy.mraid.controller;

import android.R;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ResolveInfo;
import android.net.Uri;
import android.util.DisplayMetrics;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.URLUtil;
import com.tapjoy.TJAdUnitConstants;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.util.ConfigBroadcastReceiver;
import com.tapjoy.mraid.view.MraidView;
import java.util.List;
import org.json.JSONException;
import org.json.JSONObject;

public class Display extends Abstract {
    private static final String TAG = "MRAID Display";
    private boolean bMaxSizeSet;
    private Context context;
    private ConfigBroadcastReceiver mBroadCastReceiver;
    private float mDensity;
    private int mMaxHeight;
    private int mMaxWidth;
    private WindowManager mWindowManager;

    public Display(MraidView adView, Context c) {
        super(adView, c);
        this.bMaxSizeSet = false;
        this.mMaxWidth = -1;
        this.mMaxHeight = -1;
        this.context = c;
        DisplayMetrics metrics = new DisplayMetrics();
        this.mWindowManager = (WindowManager) c.getSystemService(Context.WINDOW_SERVICE);
        this.mWindowManager.getDefaultDisplay().getMetrics(metrics);
        this.mDensity = metrics.density;
    }

    @JavascriptInterface
    public void resize(String properties) {
        int width = 0;
        int height = 0;
        int offsetX = 0;
        int offsetY = 0;
        String customClosePosition = null;
        boolean allowOffScreen = true;
        try {
            JSONObject propertiesJSON = new JSONObject(properties);
            width = propertiesJSON.getInt("width");
            height = propertiesJSON.getInt("height");
            offsetX = propertiesJSON.getInt("offsetX");
            offsetY = propertiesJSON.getInt("offsetY");
            customClosePosition = propertiesJSON.getString("customClosePosition");
            allowOffScreen = propertiesJSON.getBoolean("allowOffScreen");
        } catch (Exception e) {
        }
        this.mMraidView.resize((int) (this.mDensity * width), (int) (this.mDensity * height), offsetX, offsetY, customClosePosition, allowOffScreen);
    }

    @JavascriptInterface
    public void open(String url, boolean back, boolean forward, boolean refresh) {
        TapjoyLog.i(TAG, "open: url: " + url + " back: " + back + " forward: " + forward + " refresh: " + refresh);
        if (!URLUtil.isValidUrl(url)) {
            TapjoyLog.i(TAG, "invalid URL");
            Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url));
            List<ResolveInfo> resInfo = this.context.getPackageManager().queryIntentActivities(intent, 0);
            if (resInfo.size() == 1) {
                this.context.startActivity(intent);
                return;
            } else if (resInfo.size() > 1) {
                Intent i = Intent.createChooser(intent, TJAdUnitConstants.SHARE_CHOOSE_TITLE);
                ((Activity) this.context).startActivity(i);
                return;
            } else {
                this.mMraidView.raiseError("Invalid url", "open");
                return;
            }
        }
        this.mMraidView.open(url, back, forward, refresh);
    }

    @JavascriptInterface
    public void useCustomClose(boolean input) {
        if (!input) {
            if (!input) {
                this.mMraidView.showCloseImageButton();
                return;
            }
            return;
        }
        this.mMraidView.removeCloseImageButton();
    }

    @JavascriptInterface
    public void openMap(String url, boolean fullscreen) {
        TapjoyLog.d(TAG, "openMap: url: " + url);
        this.mMraidView.openMap(url, fullscreen);
    }

    @JavascriptInterface
    public void setOrientationProperties(boolean allowOrientationChange, String forceOrientation) {
        TapjoyLog.d(TAG, "setOrientationProperties: allowOrientationChange: " + Boolean.toString(allowOrientationChange) + " forceOrientation: " + forceOrientation);
        this.mMraidView.setOrientationProperties(allowOrientationChange, forceOrientation);
    }

    @JavascriptInterface
    public void playAudio(String url, boolean autoPlay, boolean controls, boolean loop, boolean position, String startStyle, String stopStyle) {
        TapjoyLog.d(TAG, "playAudio: url: " + url + " autoPlay: " + autoPlay + " controls: " + controls + " loop: " + loop + " position: " + position + " startStyle: " + startStyle + " stopStyle: " + stopStyle);
        if (!URLUtil.isValidUrl(url)) {
            this.mMraidView.raiseError("Invalid url", "playAudio");
        } else {
            this.mMraidView.playAudio(url, autoPlay, controls, loop, position, startStyle, stopStyle);
        }
    }

    @JavascriptInterface
    public void playVideo(String url, boolean audioMuted, boolean autoPlay, boolean controls, boolean loop, int[] position, String startStyle, String stopStyle) {
        TapjoyLog.d(TAG, "playVideo: url: " + url + " audioMuted: " + audioMuted + " autoPlay: " + autoPlay + " controls: " + controls + " loop: " + loop + " x: " + position[0] + " y: " + position[1] + " width: " + position[2] + " height: " + position[3] + " startStyle: " + startStyle + " stopStyle: " + stopStyle);
        Abstract.Dimensions d = null;
        if (position[0] != -1) {
            Abstract.Dimensions d2 = new Abstract.Dimensions();
            d2.x = position[0];
            d2.y = position[1];
            d2.width = position[2];
            d2.height = position[3];
            d = getDeviceDimensions(d2);
        }
        int field = 0;
        if (url.contains("android.resource")) {
            int start = url.lastIndexOf("/") + 1;
            int end = url.lastIndexOf(".");
            String fileName = url.substring(start, end);
            try {
                field = R.raw.class.getField(fileName).getInt(null);
            } catch (Exception e) {
                e.printStackTrace();
            }
            String packageName = this.mContext.getPackageName();
            url = "android.resource://" + packageName + "/" + field;
        }
        this.mMraidView.playVideo(url, false, true, true, false, d, Abstract.FULL_SCREEN, Abstract.EXIT);
    }

    private Abstract.Dimensions getDeviceDimensions(Abstract.Dimensions d) {
        d.width = (int) Math.ceil(this.mDensity * d.width);
        d.height = (int) Math.ceil(this.mDensity * d.height);
        d.x = (int) (d.x * this.mDensity);
        d.y = (int) (d.y * this.mDensity);
        if (d.height < 0) {
            d.height = this.mMraidView.getHeight();
        }
        if (d.width < 0) {
            d.width = this.mMraidView.getWidth();
        }
        int[] loc = new int[2];
        this.mMraidView.getLocationInWindow(loc);
        if (d.x < 0) {
            d.x = loc[0];
        }
        if (d.y < 0) {
            d.y = loc[1] - 0;
        }
        return d;
    }

    @JavascriptInterface
    public void expand(String URL, String properties) {
        TapjoyLog.d(TAG, "expand: properties: " + properties + " url: " + URL);
        try {
            JSONObject propertiesJSON = new JSONObject(properties);
            JSONObject dimensions = new JSONObject();
            dimensions.put("width", propertiesJSON.get("width"));
            dimensions.put("height", propertiesJSON.get("height"));
            dimensions.put("x", 0);
            dimensions.put("y", 0);
            Abstract.Dimensions d = (Abstract.Dimensions) getFromJSON(dimensions, Abstract.Dimensions.class);
            this.mMraidView.expand(getDeviceDimensions(d), URL, (Abstract.Properties) getFromJSON(new JSONObject(properties), Abstract.Properties.class));
        } catch (IllegalAccessException e) {
            e.printStackTrace();
        } catch (InstantiationException e2) {
            e2.printStackTrace();
        } catch (NullPointerException e3) {
            e3.printStackTrace();
        } catch (NumberFormatException e4) {
            e4.printStackTrace();
        } catch (JSONException e5) {
            e5.printStackTrace();
        }
    }

    @JavascriptInterface
    public void close() {
        TapjoyLog.d(TAG, TJAdUnitConstants.String.CLOSE);
        this.mMraidView.close();
    }

    @JavascriptInterface
    public void hide() {
        TapjoyLog.d(TAG, "hide");
        this.mMraidView.hide();
    }

    @JavascriptInterface
    public void show() {
        TapjoyLog.d(TAG, "show");
        this.mMraidView.show();
    }

    public boolean isVisible() {
        return this.mMraidView.getVisibility() == 0;
    }

    public String dimensions() {
        return "{ \"top\" :" + ((int) (this.mMraidView.getTop() / this.mDensity)) + ",\"left\" :" + ((int) (this.mMraidView.getLeft() / this.mDensity)) + ",\"bottom\" :" + ((int) (this.mMraidView.getBottom() / this.mDensity)) + ",\"right\" :" + ((int) (this.mMraidView.getRight() / this.mDensity)) + "}";
    }

    public int getOrientation() {
        int orientation = this.mWindowManager.getDefaultDisplay().getOrientation();
        int ret = -1;
        switch (orientation) {
            case 0:
                ret = 0;
                break;
            case 1:
                ret = 90;
                break;
            case 2:
                ret = 180;
                break;
            case 3:
                ret = 270;
                break;
        }
        TapjoyLog.d(TAG, "getOrientation: " + ret);
        return ret;
    }

    public String getScreenSize() {
        DisplayMetrics metrics = new DisplayMetrics();
        this.mWindowManager.getDefaultDisplay().getMetrics(metrics);
        return "{ width: " + ((int) Math.ceil(metrics.widthPixels / metrics.density)) + ", height: " + ((int) Math.ceil(metrics.heightPixels / metrics.density)) + "}";
    }

    public String getSize() {
        return this.mMraidView.getSize();
    }

    public String getMaxSize() {
        return this.bMaxSizeSet ? "{ width: " + this.mMaxWidth + ", height: " + this.mMaxHeight + "}" : getScreenSize();
    }

    public void setMaxSize(int w, int h) {
        TapjoyLog.i(TAG, "setMaxSize: " + w + "x" + h);
        this.bMaxSizeSet = true;
        this.mMaxWidth = w;
        this.mMaxHeight = h;
    }

    public void onOrientationChanged(int orientation) {
        String script = "window.mraidview.fireChangeEvent({ orientation: " + orientation + "});";
        TapjoyLog.d(TAG, script);
        this.mMraidView.injectMraidJavaScript(script);
    }

    public void logHTML(String html) {
        TapjoyLog.d(TAG, html);
    }

    @Override
    public void stopAllListeners() {
        stopConfigurationListener();
        this.mBroadCastReceiver = null;
    }

    public void stopConfigurationListener() {
        try {
            this.mContext.unregisterReceiver(this.mBroadCastReceiver);
        } catch (Exception e) {
        }
    }

    public void startConfigurationListener() {
        try {
            if (this.mBroadCastReceiver == null) {
                this.mBroadCastReceiver = new ConfigBroadcastReceiver(this);
            }
            this.mContext.registerReceiver(this.mBroadCastReceiver, new IntentFilter("android.intent.action.CONFIGURATION_CHANGED"));
        } catch (Exception e) {
        }
    }
}
