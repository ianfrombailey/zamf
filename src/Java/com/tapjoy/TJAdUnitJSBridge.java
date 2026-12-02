package com.tapjoy;

import android.annotation.SuppressLint;
import android.annotation.TargetApi;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.ResolveInfo;
import android.location.Criteria;
import android.location.Location;
import android.location.LocationListener;
import android.location.LocationManager;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.widget.RelativeLayout;
import com.tapjoy.mraid.view.MraidView;
import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Method;
import java.net.URL;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONObject;

@SuppressLint({"SetJavaScriptEnabled"})
public class TJAdUnitJSBridge {
    private static final String TAG = "TJAdUnitJSBridge";
    private Context context;
    private TJEventData eventData;
    private TJWebViewJSInterface jsBridge;
    private LocationListener locationListener;
    private LocationManager locationManager;
    private ProgressDialog progressDialog;
    private TJAdUnitJSBridge self;
    private WebView webView;
    private View bannerView = null;
    public boolean didLaunchOtherActivity = false;
    public boolean allowRedirect = true;
    public String otherActivityCallbackID = null;
    public boolean customClose = false;
    public boolean shouldClose = false;

    public TJAdUnitJSBridge(Context c, WebView w, TJEventData e) {
        TapjoyLog.i(TAG, "creating AdUnit/JS Bridge");
        this.context = c;
        this.eventData = e;
        this.self = this;
        this.webView = w;
        if (this.webView == null) {
            TapjoyLog.e(TAG, "Error: webView is NULL");
        } else {
            this.jsBridge = new TJWebViewJSInterface(this.webView, new TJWebViewJSInterfaceNotifier() {
                @Override
                public void dispatchMethod(String methodName, JSONObject json) {
                    String callbackID = null;
                    try {
                        try {
                            callbackID = json.getString(TJAdUnitConstants.String.CALLBACK_ID);
                        } catch (Exception e2) {
                            TapjoyLog.w(TJAdUnitJSBridge.TAG, e2.toString());
                        }
                        JSONObject data = json.getJSONObject("data");
                        Method m = TJAdUnitJSBridge.class.getMethod(methodName, JSONObject.class, String.class);
                        m.invoke(TJAdUnitJSBridge.this.self, data, callbackID);
                    } catch (Exception e3) {
                        e3.printStackTrace();
                        TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Boolean.FALSE);
                    }
                }
            });
            this.webView.addJavascriptInterface(this.jsBridge, TJAdUnitConstants.JAVASCRIPT_INTERFACE_ID);
        }
    }

    public void alert(JSONObject json, final String callbackID) {
        int buttonType;
        TapjoyLog.i(TAG, "alert_method: " + json);
        String title = "";
        String message = "";
        JSONArray buttons = null;
        try {
            title = json.getString("title");
            message = json.getString("message");
            buttons = json.getJSONArray(TJAdUnitConstants.String.BUTTONS);
        } catch (Exception e) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e.printStackTrace();
        }
        AlertDialog dialog = new AlertDialog.Builder(this.context).setTitle(title).setMessage(message).create();
        if (buttons == null || buttons.length() == 0) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            return;
        }
        ArrayList<String> b = new ArrayList<>();
        for (int i = 0; i < buttons.length(); i++) {
            switch (i) {
                case 0:
                    buttonType = -2;
                    break;
                case 1:
                    buttonType = -3;
                    break;
                default:
                    buttonType = -1;
                    break;
            }
            try {
                b.add(buttons.getString(i));
            } catch (Exception e2) {
                e2.printStackTrace();
            }
            dialog.setButton(buttonType, b.get(i), new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface dialog2, int which) {
                    int index = 0;
                    switch (which) {
                        case -3 /* -3 */:
                            index = 1;
                            break;
                        case -2:
                            index = 0;
                            break;
                        case -1:
                            index = 2;
                            break;
                    }
                    try {
                        TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Integer.valueOf(index));
                    } catch (Exception e3) {
                        e3.printStackTrace();
                    }
                }
            });
        }
        dialog.show();
    }

    public void checkAppInstalled(JSONObject json, String callbackID) {
        String packageName = "";
        try {
            packageName = json.getString(TJAdUnitConstants.String.BUNDLE);
        } catch (Exception e) {
            e.printStackTrace();
        }
        if (packageName != null && packageName.length() > 0) {
            List<ApplicationInfo> applications = this.context.getPackageManager().getInstalledApplications(0);
            for (ApplicationInfo appInfo : applications) {
                if (appInfo.packageName.equals(packageName)) {
                    invokeJSCallback(callbackID, Boolean.TRUE);
                    return;
                }
            }
        }
        invokeJSCallback(callbackID, Boolean.FALSE);
    }

    public void closeRequested() {
        this.shouldClose = true;
        invokeJSAdunitMethod(TJAdUnitConstants.String.CLOSE_REQUESTED, new Object[0]);
    }

    public void destroy() {
        if (this.locationListener != null && this.locationManager != null) {
            this.locationManager.removeUpdates(this.locationListener);
            this.locationManager = null;
            this.locationListener = null;
        }
    }

    public void dismiss(JSONObject json, String callbackID) {
        if (this.context instanceof TJAdUnitView) {
            invokeJSCallback(callbackID, Boolean.TRUE);
            ((Activity) this.context).finish();
        }
    }

    public void display() {
        invokeJSAdunitMethod("display", new Object[0]);
    }

    public void displayOffers(JSONObject json, String callbackID) {
        String currencyID = null;
        try {
            currencyID = json.getString(TJAdUnitConstants.String.CURRENCY_ID);
        } catch (Exception e) {
            TapjoyLog.w(TAG, "no currencyID for showOfferWall");
        }
        new TJCOffers(this.context).showOffersWithCurrencyID(currencyID, false, this.eventData, callbackID);
    }

    public void displayRichMedia(final JSONObject json, String callbackID) {
        boolean inline = false;
        String html = null;
        try {
            inline = json.getBoolean(TJAdUnitConstants.String.INLINE);
        } catch (Exception e) {
        }
        try {
            html = json.getString("html");
        } catch (Exception e2) {
            e2.printStackTrace();
        }
        if (html == null) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            return;
        }
        if (inline) {
            ((Activity) this.context).runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    String html2 = null;
                    try {
                        html2 = json.getString("html");
                    } catch (Exception e3) {
                        e3.printStackTrace();
                    }
                    if (TJAdUnitJSBridge.this.bannerView != null && TJAdUnitJSBridge.this.bannerView.getParent() != null) {
                        ((ViewGroup) TJAdUnitJSBridge.this.bannerView.getParent()).removeView(TJAdUnitJSBridge.this.bannerView);
                    }
                    MraidView banner = new MraidView(TJAdUnitJSBridge.this.context);
                    WebSettings webSettings = TJAdUnitJSBridge.this.webView.getSettings();
                    webSettings.setJavaScriptEnabled(true);
                    banner.setPlacementType(MraidView.PLACEMENT_TYPE.INLINE);
                    ViewGroup.LayoutParams layout = new ViewGroup.LayoutParams(640, 100);
                    banner.setLayoutParams(layout);
                    banner.setInitialScale(100);
                    banner.setBackgroundColor(0);
                    banner.loadDataWithBaseURL(null, html2, "text/html", "utf-8", null);
                    WindowManager windowManager = (WindowManager) ((Activity) TJAdUnitJSBridge.this.context).getSystemService(Context.WINDOW_SERVICE);
                    int screenWidth = windowManager.getDefaultDisplay().getWidth();
                    TJAdUnitJSBridge.this.bannerView = TapjoyUtil.scaleDisplayAd(banner, screenWidth);
                    ((Activity) TJAdUnitJSBridge.this.context).addContentView(TJAdUnitJSBridge.this.bannerView, new ViewGroup.LayoutParams(screenWidth, (int) (100.0d * (((double) screenWidth) / 640.0d))));
                }
            });
            return;
        }
        Intent intent = new Intent(this.context, TJAdUnitView.class);
        intent.putExtra(TJAdUnitConstants.EXTRA_TJEVENT, this.eventData);
        intent.putExtra(TJAdUnitConstants.EXTRA_VIEW_TYPE, 3);
        intent.putExtra("html", html);
        intent.putExtra(TJAdUnitConstants.EXTRA_BASE_URL, TapjoyConnectCore.getHostURL());
        intent.putExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID, callbackID);
        ((Activity) this.context).startActivityForResult(intent, 0);
    }

    public void displayStoreURL(JSONObject json, String callbackID) {
        displayURL(json, callbackID);
    }

    public void displayURL(JSONObject json, String callbackID) {
        try {
            String url = json.getString("url");
            this.didLaunchOtherActivity = true;
            this.otherActivityCallbackID = callbackID;
            Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url));
            ((Activity) this.context).startActivity(intent);
        } catch (Exception e) {
            invokeJSCallback(callbackID, Boolean.TRUE);
            e.printStackTrace();
        }
    }

    public void displayVideo(JSONObject json, String callbackID) {
        String cancelMessage = "";
        try {
            cancelMessage = json.getString(TJAdUnitConstants.String.CANCEL_MESSAGE);
        } catch (Exception e) {
            TapjoyLog.w(TAG, "no cancelMessage");
        }
        try {
            String url = json.getString("url");
            Intent videoIntent = new Intent(this.context, TapjoyVideoView.class);
            videoIntent.putExtra(TapjoyConstants.EXTRA_VIDEO_URL, url);
            videoIntent.putExtra(TapjoyConstants.EXTRA_VIDEO_CANCEL_MESSAGE, cancelMessage);
            videoIntent.putExtra(TapjoyConstants.EXTRA_VIDEO_SHOULD_DISMISS, true);
            videoIntent.putExtra(TJAdUnitConstants.EXTRA_CALLBACK_ID, callbackID);
            ((Activity) this.context).startActivityForResult(videoIntent, 0);
        } catch (Exception e2) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e2.printStackTrace();
        }
    }

    @SuppressLint({"WorldReadableFiles"})
    private File downloadFileFromURL(String url) {
        String ext = url.substring(url.lastIndexOf(46));
        try {
            URL fileURL = new URL(url);
            InputStream input = fileURL.openStream();
            OutputStream output = this.context.openFileOutput(TJAdUnitConstants.SHARE_FILENAME + ext, 1);
            byte[] buffer = new byte[4096];
            while (true) {
                int bytesRead = input.read(buffer, 0, buffer.length);
                if (bytesRead >= 0) {
                    output.write(buffer, 0, bytesRead);
                } else {
                    try {
                        break;
                    } catch (Exception e) {
                    }
                }
            }
            output.close();
            input.close();
        } catch (Exception e2) {
            e2.printStackTrace();
        }
        File file = new File(this.context.getFilesDir(), TJAdUnitConstants.SHARE_FILENAME + ext);
        return file;
    }

    public void getLocation(JSONObject json, String callbackID) {
        float accuracy = 100.0f;
        boolean enable = false;
        try {
            accuracy = Float.valueOf(json.getString(TJAdUnitConstants.String.GPS_ACCURACY)).floatValue();
        } catch (Exception e) {
        }
        try {
            enable = Boolean.valueOf(json.getString(TJAdUnitConstants.String.ENABLED)).booleanValue();
        } catch (Exception e2) {
            e2.printStackTrace();
        }
        this.locationManager = (LocationManager) this.context.getSystemService(Context.LOCATION_SERVICE);
        Criteria criteria = new Criteria();
        String bestProvider = this.locationManager.getBestProvider(criteria, false);
        if (this.locationListener == null) {
            this.locationListener = new LocationListener() {
                @Override
                public void onLocationChanged(Location location) {
                    if (TJAdUnitJSBridge.this.context == null || TJAdUnitJSBridge.this.webView == null) {
                        if (TJAdUnitJSBridge.this.locationManager != null && TJAdUnitJSBridge.this.locationListener != null) {
                            TapjoyLog.i(TJAdUnitJSBridge.TAG, "stopping updates");
                            TJAdUnitJSBridge.this.locationManager.removeUpdates(TJAdUnitJSBridge.this.locationListener);
                            return;
                        }
                        return;
                    }
                    if (location != null) {
                        HashMap<String, Object> result = new HashMap<>();
                        result.put(TJAdUnitConstants.String.LAT, Double.valueOf(location.getLatitude()));
                        result.put(TJAdUnitConstants.String.LONG, Double.valueOf(location.getLongitude()));
                        result.put(TJAdUnitConstants.String.ALTITUDE, Double.valueOf(location.getAltitude()));
                        result.put("timestamp", Long.valueOf(location.getTime()));
                        result.put(TJAdUnitConstants.String.SPEED, Float.valueOf(location.getSpeed()));
                        result.put(TJAdUnitConstants.String.COURSE, Float.valueOf(location.getBearing()));
                        TJAdUnitJSBridge.this.invokeJSAdunitMethod(TJAdUnitConstants.String.LOCATION_UPDATED, result);
                    }
                }

                @Override
                public void onProviderEnabled(String p) {
                }

                @Override
                public void onProviderDisabled(String p) {
                }

                @Override
                public void onStatusChanged(String p, int status, Bundle extras) {
                }
            };
        }
        if (enable) {
            if (bestProvider != null) {
                this.locationManager.requestLocationUpdates(bestProvider, 0L, accuracy, this.locationListener);
                invokeJSCallback(callbackID, Boolean.TRUE);
                return;
            } else {
                invokeJSCallback(callbackID, Boolean.FALSE);
                return;
            }
        }
        if (this.locationManager != null && this.locationListener != null) {
            this.locationManager.removeUpdates(this.locationListener);
        }
        invokeJSCallback(callbackID, Boolean.TRUE);
    }

    public void log(JSONObject json, String callbackID) {
        try {
            TapjoyLog.i(TAG, json.getString("message"));
            invokeJSCallback(callbackID, Boolean.TRUE);
        } catch (Exception e) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e.printStackTrace();
        }
    }

    public void openApp(JSONObject json, String callbackID) {
        try {
            String packageName = json.getString(TJAdUnitConstants.String.BUNDLE);
            Intent intent = this.context.getPackageManager().getLaunchIntentForPackage(packageName);
            this.context.startActivity(intent);
            invokeJSCallback(callbackID, Boolean.TRUE);
        } catch (Exception e) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e.printStackTrace();
        }
    }

    public void nativeEval(final JSONObject json, final String callbackID) {
        ((Activity) this.context).runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    TJAdUnitJSBridge.this.webView.loadUrl("javascript:" + json.getString(TJAdUnitConstants.String.COMMAND));
                    TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Boolean.TRUE);
                } catch (Exception e) {
                    TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Boolean.FALSE);
                }
            }
        });
    }

    public void present(JSONObject json, String callbackID) {
        try {
            Boolean transparent = false;
            Boolean visible = Boolean.valueOf(json.getString(TJAdUnitConstants.String.VISIBLE));
            try {
                transparent = Boolean.valueOf(json.getString(TJAdUnitConstants.String.TRANSPARENT));
            } catch (Exception e) {
            }
            try {
                this.customClose = Boolean.valueOf(json.getString(TJAdUnitConstants.String.CUSTOM_CLOSE)).booleanValue();
            } catch (Exception e2) {
            }
            new ShowWebView(this.webView).execute(visible, transparent);
            invokeJSCallback(callbackID, Boolean.TRUE);
        } catch (Exception e3) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e3.printStackTrace();
        }
    }

    public void invokeJSAdunitMethod(String methodName, Object... args) {
        this.jsBridge.callback(new ArrayList<>(Arrays.asList(args)), methodName, (String) null);
    }

    public void invokeJSAdunitMethod(String methodName, Map<String, Object> arguments) {
        this.jsBridge.callback(arguments, methodName, (String) null);
    }

    public void invokeJSCallback(String callbackID, Object... argArray) {
        this.jsBridge.callback(new ArrayList<>(Arrays.asList(argArray)), "", callbackID);
    }

    public void invokeJSCallback(String callbackID, Map<String, Object> arguments) {
        this.jsBridge.callback(arguments, "", callbackID);
    }

    public void sendActionCallback(JSONObject json, final String callbackID) {
        TJEventRequest request = new TJEventRequest();
        String type = null;
        try {
            type = json.getString("type");
        } catch (Exception e) {
            e.printStackTrace();
        }
        try {
            request.quantity = Integer.valueOf(json.getString("quantity")).intValue();
        } catch (Exception e2) {
            e2.printStackTrace();
        }
        try {
            request.identifier = json.getString(TJAdUnitConstants.String.IDENTIFIER);
        } catch (Exception e3) {
            e3.printStackTrace();
        }
        if (type == null || request.identifier == null) {
            TapjoyLog.i(TAG, "sendActionCallback: null type or identifier");
            invokeJSCallback(callbackID, Boolean.FALSE);
            return;
        }
        if (type.equals(TJAdUnitConstants.String.CURRENCY)) {
            request.type = 3;
        } else if (type.equals(TJAdUnitConstants.String.IN_APP_PURCHASE)) {
            request.type = 1;
        } else if (type.equals(TJAdUnitConstants.String.NAVIGATION)) {
            request.type = 4;
        } else if (type.equals(TJAdUnitConstants.String.VIRGUAL_GOOD)) {
            request.type = 2;
        }
        if (request.type == 0) {
            TapjoyLog.i(TAG, "unknown type: " + type);
            invokeJSCallback(callbackID, Boolean.FALSE);
            return;
        }
        request.callback = new TJEventRequestCallback() {
            @Override
            public void completed() {
                TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Boolean.TRUE);
            }

            @Override
            public void cancelled() {
                TJAdUnitJSBridge.this.invokeJSCallback(callbackID, Boolean.FALSE);
            }
        };
        TJEvent event = TJEventManager.get(this.eventData.guid);
        if (event != null) {
            event.getCallback().didRequestAction(event, request);
        }
    }

    public void setAllowRedirect(JSONObject json, String callbackID) {
        boolean enabled = true;
        try {
            enabled = json.getBoolean(TJAdUnitConstants.String.ENABLED);
        } catch (Exception e) {
        }
        this.allowRedirect = enabled;
        invokeJSCallback(callbackID, Boolean.TRUE);
    }

    public void setContext(Context c) {
        this.context = c;
    }

    public void setSpinnerVisible(JSONObject json, String callbackID) {
        String title = TJAdUnitConstants.SPINNER_TITLE;
        String message = "";
        try {
            boolean visible = json.getBoolean(TJAdUnitConstants.String.VISIBLE);
            try {
                title = json.getString("title");
                message = json.getString("message");
            } catch (Exception e) {
            }
            if (visible) {
                this.progressDialog = ProgressDialog.show(this.context, title, message);
            } else if (this.progressDialog != null) {
                this.progressDialog.dismiss();
            }
            invokeJSCallback(callbackID, Boolean.TRUE);
        } catch (Exception e2) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e2.printStackTrace();
        }
    }

    public void share(JSONObject json, String callbackID) {
        File localFile;
        try {
            String network = json.getString(TJAdUnitConstants.String.NETWORK);
            String message = json.getString("message");
            String imageURL = null;
            String linkURL = null;
            String localImageURL = null;
            boolean found = false;
            Intent share = new Intent("android.intent.action.SEND");
            try {
                imageURL = json.getString(TJAdUnitConstants.String.IMAGE_URL);
            } catch (Exception e) {
                TapjoyLog.i(TAG, "no imageURL");
            }
            try {
                linkURL = json.getString(TJAdUnitConstants.String.LINK_URL);
            } catch (Exception e2) {
                TapjoyLog.i(TAG, "no linkURL");
            }
            if (imageURL != null && (localFile = downloadFileFromURL(imageURL)) != null) {
                localImageURL = "file://" + localFile.getAbsolutePath();
            }
            if (linkURL != null) {
                message = message + "\n" + linkURL;
            }
            share.putExtra("android.intent.extra.TEXT", message);
            if (network.equals(TJAdUnitConstants.String.FACEBOOK)) {
                if (imageURL != null && localImageURL != null) {
                    share.setType("image/*");
                    share.putExtra("android.intent.extra.STREAM", Uri.parse(localImageURL));
                } else {
                    share.setType("text/plain");
                }
            } else if (network.equals(TJAdUnitConstants.String.TWITTER)) {
                share.setType("*/*");
                if (imageURL != null && localImageURL != null) {
                    share.putExtra("android.intent.extra.STREAM", Uri.parse(localImageURL));
                }
            }
            List<ResolveInfo> resInfo = this.context.getPackageManager().queryIntentActivities(share, 0);
            for (ResolveInfo info : resInfo) {
                if (info.activityInfo.packageName.toLowerCase(Locale.ENGLISH).contains(network) || info.activityInfo.name.toLowerCase(Locale.ENGLISH).contains(network)) {
                    share.setPackage(info.activityInfo.packageName);
                    found = true;
                    break;
                }
            }
            if (!found) {
                invokeJSCallback(callbackID, Boolean.FALSE);
                return;
            }
            this.didLaunchOtherActivity = true;
            this.otherActivityCallbackID = callbackID;
            Intent i = Intent.createChooser(share, TJAdUnitConstants.SHARE_CHOOSE_TITLE);
            ((Activity) this.context).startActivity(i);
        } catch (Exception e3) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            e3.printStackTrace();
        }
    }

    public void shouldClose(JSONObject json, String callbackID) {
        try {
            Boolean close = Boolean.valueOf(json.getString(TJAdUnitConstants.String.CLOSE));
            if (close.booleanValue() && (this.context instanceof TJAdUnitView)) {
                ((Activity) this.context).finish();
            }
            invokeJSCallback(callbackID, Boolean.TRUE);
        } catch (Exception e) {
            invokeJSCallback(callbackID, Boolean.FALSE);
            ((Activity) this.context).finish();
            e.printStackTrace();
        }
        this.shouldClose = false;
    }

    @TargetApi(11)
    private class ShowWebView extends AsyncTask<Boolean, Void, Boolean[]> {
        WebView webView;

        public ShowWebView(WebView w) {
            this.webView = w;
        }

        @Override
        protected Boolean[] doInBackground(Boolean... params) {
            return params;
        }

        @Override
        protected void onPostExecute(Boolean[] params) {
            final boolean visible = params[0].booleanValue();
            final boolean transparent = params[1].booleanValue();
            ((Activity) TJAdUnitJSBridge.this.context).runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (visible) {
                        ShowWebView.this.webView.setVisibility(0);
                        if (transparent) {
                            if (ShowWebView.this.webView.getParent() instanceof RelativeLayout) {
                                ((RelativeLayout) ShowWebView.this.webView.getParent()).getBackground().setAlpha(0);
                                ((RelativeLayout) ShowWebView.this.webView.getParent()).setBackgroundColor(0);
                            }
                            if (Build.VERSION.SDK_INT >= 11) {
                                ShowWebView.this.webView.setLayerType(1, null);
                                return;
                            }
                            return;
                        }
                        if (ShowWebView.this.webView.getParent() instanceof RelativeLayout) {
                            ((RelativeLayout) ShowWebView.this.webView.getParent()).getBackground().setAlpha(255);
                            ((RelativeLayout) ShowWebView.this.webView.getParent()).setBackgroundColor(-1);
                        }
                        if (Build.VERSION.SDK_INT >= 11) {
                            ShowWebView.this.webView.setLayerType(0, null);
                            return;
                        }
                        return;
                    }
                    ShowWebView.this.webView.setVisibility(4);
                    if (ShowWebView.this.webView.getParent() instanceof RelativeLayout) {
                        ((RelativeLayout) ShowWebView.this.webView.getParent()).getBackground().setAlpha(0);
                        ((RelativeLayout) ShowWebView.this.webView.getParent()).setBackgroundColor(0);
                    }
                }
            });
        }
    }
}
