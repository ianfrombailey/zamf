package com.mobileapptracker;

import android.content.BroadcastReceiver;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.content.res.Resources;
import android.database.Cursor;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.Uri;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import android.util.Log;
import android.view.WindowManager;
import android.webkit.WebView;
import java.io.BufferedReader;
import java.io.File;
import java.io.InputStreamReader;
import java.io.UnsupportedEncodingException;
import java.net.URLEncoder;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.TimeZone;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.Semaphore;
import java.util.concurrent.TimeUnit;
import org.apache.http.HttpResponse;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.conn.ClientConnectionManager;
import org.apache.http.conn.scheme.PlainSocketFactory;
import org.apache.http.conn.scheme.Scheme;
import org.apache.http.conn.scheme.SchemeRegistry;
import org.apache.http.conn.ssl.SSLSocketFactory;
import org.apache.http.entity.StringEntity;
import org.apache.http.impl.client.DefaultHttpClient;
import org.apache.http.impl.conn.tsccm.ThreadSafeClientConnManager;
import org.apache.http.params.BasicHttpParams;
import org.apache.http.params.HttpConnectionParams;
import org.apache.http.params.HttpParams;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public class MobileAppTracker {
    private static final String ATTRIBUTION_ID_COLUMN_NAME = "aid";
    private static final String DATE_FORMAT = "yyyy-MM-dd HH:mm:ss";
    private static final int DELAY = 3000;
    private static final String IV = "heF9BATUfWuISyO8";
    private static final int MAX_DUMP_SIZE = 50;
    static final String PREFS_FACEBOOK_INTENT = "mat_fb_intent";
    private static final String PREFS_INSTALL = "mat_install";
    private static final String PREFS_MAT_ID = "mat_id";
    private static final String PREFS_NAME = "mat_queue";
    static final String PREFS_REFERRER = "mat_referrer";
    private static final String PREFS_VERSION = "mat_app_version";
    private static final String SDK_VERSION = "2.1";
    private static final String TAG = "MobileAppTracker";
    private static final int TIMEOUT = 5000;
    private SharedPreferences EventQueue;
    private SharedPreferences SP;
    private Encryption URLEnc;
    private HttpClient client;
    private boolean constructed;
    private Context context;
    private List<String> encryptList;
    private boolean httpsEncryption;
    private boolean initialized;
    private String install;
    private String key;
    private ConcurrentHashMap<String, String> paramTable;
    private ScheduledExecutorService pool;
    private Semaphore queueAvailable;
    private static final Uri ATTRIBUTION_ID_CONTENT_URI = Uri.parse("content://com.facebook.katana.provider.AttributionIdProvider");
    private static boolean DEBUG = false;

    public MobileAppTracker(Context context, String advertiserId, String key, boolean collectDeviceId, boolean collectMacAddress) {
        this.initialized = false;
        this.constructed = false;
        this.httpsEncryption = true;
        if (!this.constructed) {
            this.constructed = true;
            this.context = context;
            this.pool = Executors.newSingleThreadScheduledExecutor();
            this.queueAvailable = new Semaphore(1, true);
            SchemeRegistry registry = new SchemeRegistry();
            registry.register(new Scheme("http", PlainSocketFactory.getSocketFactory(), 80));
            registry.register(new Scheme("https", SSLSocketFactory.getSocketFactory(), 443));
            HttpParams params = new BasicHttpParams();
            HttpConnectionParams.setSocketBufferSize(params, 8192);
            HttpConnectionParams.setConnectionTimeout(params, TIMEOUT);
            HttpConnectionParams.setSoTimeout(params, TIMEOUT);
            ClientConnectionManager connManager = new ThreadSafeClientConnManager(params, registry);
            this.client = new DefaultHttpClient(connManager, params);
            this.paramTable = new ConcurrentHashMap<>();
            this.encryptList = Arrays.asList("ir", "d", "db", "dm", "ma", "ov", "cc", "l", "an", "pn", "av", "dc", "ad", "r", "c", "id", "ua", "tpid", "ar", "connection_type", "mobile_country_code", "mobile_network_code", "screen_density", "screen_layout_size", "ti", "android_purchase_status");
            this.initialized = initializeVariables(context, advertiserId, key, collectDeviceId, collectMacAddress);
            this.URLEnc = new Encryption(key, IV);
            this.EventQueue = context.getSharedPreferences(PREFS_NAME, 0);
            this.SP = context.getSharedPreferences(PREFS_INSTALL, 0);
            this.install = this.SP.getString("install", "");
            if (this.initialized && getQueueSize() > 0 && isOnline()) {
                dumpQueue();
            }
            BroadcastReceiver networkStateReceiver = new BroadcastReceiver() {
                @Override
                public void onReceive(Context context2, Intent intent) {
                    ConnectivityManager connectivityManager = (ConnectivityManager) context2.getSystemService(Context.CONNECTIVITY_SERVICE);
                    if (connectivityManager.getActiveNetworkInfo() == null || MobileAppTracker.this.getQueueSize() <= 0) {
                        return;
                    }
                    MobileAppTracker.this.dumpQueue();
                }
            };
            try {
                context.getApplicationContext().unregisterReceiver(networkStateReceiver);
            } catch (IllegalArgumentException e) {
            }
            IntentFilter filter = new IntentFilter("android.net.conn.CONNECTIVITY_CHANGE");
            context.getApplicationContext().registerReceiver(networkStateReceiver, filter);
        }
    }

    public MobileAppTracker(Context context, String advertiserId, String key) {
        this(context, advertiserId, key, true, true);
    }

    private void addEventToQueue(String event, String json) {
        try {
            this.queueAvailable.acquire();
        } catch (InterruptedException e) {
            e.printStackTrace();
        }
        JSONObject jsonEvent = new JSONObject();
        try {
            jsonEvent.put("link", event);
            if (json != null) {
                jsonEvent.put("json", json);
            }
        } catch (JSONException e2) {
            e2.printStackTrace();
        }
        SharedPreferences.Editor editor = this.EventQueue.edit();
        int count = this.EventQueue.getInt("queuesize", 0) + 1;
        String cnt = Integer.valueOf(count).toString();
        editor.putString(cnt, jsonEvent.toString());
        editor.putInt("queuesize", count);
        editor.commit();
        this.queueAvailable.release();
    }

    private int getQueueSize() {
        return this.EventQueue.getInt("queuesize", 0);
    }

    private void setQueueSize(int value) {
        SharedPreferences.Editor editor = this.EventQueue.edit();
        if (value < 0) {
            value = 0;
        }
        editor.putInt("queuesize", value);
        editor.commit();
    }

    private synchronized void dumpQueue() {
        int size = getQueueSize();
        if (size != 0) {
            int x = 1;
            if (size > MAX_DUMP_SIZE) {
                x = (size - 50) + 1;
            }
            while (x <= size) {
                String key = Integer.valueOf(x).toString();
                String eventJson = this.EventQueue.getString(key, null);
                if (eventJson != null) {
                    String link = null;
                    String json = null;
                    try {
                        JSONObject event = new JSONObject(eventJson);
                        link = (String) event.get("link");
                        if (event.has("json")) {
                            json = (String) event.get("json");
                        }
                    } catch (JSONException e) {
                        e.printStackTrace();
                    }
                    if (link != null) {
                        try {
                            setQueueSize(getQueueSize() - 1);
                            SharedPreferences.Editor editor = this.EventQueue.edit();
                            editor.remove(key);
                            editor.commit();
                            this.pool.execute(new getLink(link, json));
                        } catch (Exception e2) {
                            e2.printStackTrace();
                        }
                    }
                }
                x++;
            }
        }
    }

    public boolean isInitialized() {
        return this.initialized;
    }

    private boolean isOnline() {
        try {
            ConnectivityManager connectivityManager = (ConnectivityManager) this.context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager.getActiveNetworkInfo() != null) {
                return true;
            }
        } catch (Exception e) {
        }
        return false;
    }

    private boolean initializeVariables(Context context, String advertiserId, String key, boolean collectDeviceId, boolean collectMacAddress) {
        WifiManager wifiMan;
        WifiInfo wifiInfo;
        setAdvertiserId(advertiserId);
        setKey(key);
        setAction("conversion");
        if (!this.paramTable.containsKey("adv") || !this.paramTable.containsKey("ac")) {
            return false;
        }
        this.SP = context.getSharedPreferences(PREFS_MAT_ID, 0);
        String matId = this.SP.getString(PREFS_MAT_ID, "");
        if (matId.length() == 0) {
            matId = UUID.randomUUID().toString();
            SharedPreferences.Editor editor = this.SP.edit();
            editor.putString(PREFS_MAT_ID, matId);
            editor.commit();
        }
        setMatId(matId);
        setAndroidId(Settings.Secure.getString(context.getContentResolver(), "android_id"));
        setDeviceModel(Build.MODEL);
        setDeviceBrand(Build.MANUFACTURER);
        setOsVersion(Build.VERSION.RELEASE);
        if (collectDeviceId) {
            setDeviceId(getDeviceId(context));
        }
        if (collectMacAddress && (wifiMan = (WifiManager) context.getSystemService(Context.WIFI_SERVICE)) != null && (wifiInfo = wifiMan.getConnectionInfo()) != null && wifiInfo.getMacAddress() != null) {
            setMacAddress(wifiInfo.getMacAddress());
        }
        ConnectivityManager connManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo mWifi = connManager.getNetworkInfo(1);
        if (mWifi.isConnected()) {
            setConnectionType("WIFI");
        } else {
            setConnectionType("mobile");
        }
        setCountryCode("unknown");
        TelephonyManager tm = (TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE);
        if (tm != null) {
            if (tm.getNetworkCountryIso() != null) {
                setCountryCode(tm.getNetworkCountryIso());
            } else if (collectDeviceId && tm.getSimCountryIso() != null) {
                setCountryCode(tm.getSimCountryIso());
            }
            setCarrier(tm.getNetworkOperatorName());
            String networkOperator = tm.getNetworkOperator();
            if (networkOperator != null) {
                try {
                    String mcc = networkOperator.substring(0, 3);
                    String mnc = networkOperator.substring(3);
                    setMCC(mcc);
                    setMNC(mnc);
                } catch (Exception e) {
                }
            }
        }
        setLanguage(Locale.getDefault().getDisplayLanguage(Locale.US));
        setCurrencyCode("USD");
        try {
            Resources appR = context.getResources();
            CharSequence txt = appR.getText(appR.getIdentifier("app_name", "string", context.getPackageName()));
            setAppName(txt.toString());
        } catch (Resources.NotFoundException e2) {
            setAppName("unknown");
        }
        setPackageName(context.getPackageName());
        try {
            this.SP = context.getSharedPreferences(PREFS_REFERRER, 0);
            setReferrer(this.SP.getString("referrer", ""));
        } catch (ClassCastException e3) {
            setReferrer("unknown");
        }
        try {
            this.SP = context.getSharedPreferences(PREFS_INSTALL, 0);
            this.install = this.SP.getString("install", "");
        } catch (ClassCastException e4) {
            this.install = "";
        }
        try {
            setAppVersion(context.getPackageManager().getPackageInfo(this.context.getPackageName(), 0).versionCode);
        } catch (Exception e5) {
            setAppVersion(0);
        }
        try {
            String appFile = context.getPackageManager().getApplicationInfo(this.context.getPackageName(), 0).sourceDir;
            long insdate = new File(appFile).lastModified();
            Date installDate = new Date(insdate);
            SimpleDateFormat sdfDate = new SimpleDateFormat(DATE_FORMAT, Locale.US);
            sdfDate.setTimeZone(TimeZone.getTimeZone("UTC"));
            setInstallDate(sdfDate.format(installDate));
        } catch (PackageManager.NameNotFoundException e6) {
            setInstallDate("0");
        }
        Handler handler = new Handler(Looper.getMainLooper());
        handler.post(new getUserAgent(context));
        float density = context.getResources().getDisplayMetrics().density;
        if (density == 0.75d) {
            setScreenDensity("ldpi");
        } else if (density == 1.0d) {
            setScreenDensity("mdpi");
        } else if (density == 1.5d) {
            setScreenDensity("hdpi");
        } else if (density == 2.0d) {
            setScreenDensity("xhdpi");
        }
        WindowManager wm = (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
        int width = wm.getDefaultDisplay().getWidth();
        int height = wm.getDefaultDisplay().getHeight();
        setScreenSize(String.valueOf(Integer.toString(width)) + "x" + Integer.toString(height));
        return true;
    }

    public String setTracking(String publisherAdvertiserId, String targetPackageName, String publisherId, String campaignId, boolean doRedirect) {
        String trackingId = "";
        String redirectUrl = "";
        StringBuilder url = new StringBuilder("http://engine.mobileapptracking.com/serve?action=click");
        url.append("&publisher_advertiser_id=").append(publisherAdvertiserId);
        url.append("&package_name=").append(targetPackageName);
        if (publisherId != null) {
            url.append("&publisher_id=").append(publisherId);
        }
        if (campaignId != null) {
            url.append("&campaign_id=").append(campaignId);
        }
        url.append("&response_format=json");
        HttpGet request = new HttpGet(url.toString());
        try {
            HttpResponse response = this.client.execute(request);
            BufferedReader reader = new BufferedReader(new InputStreamReader(response.getEntity().getContent(), "UTF-8"), 8192);
            String json = reader.readLine();
            JSONObject jsonObject = new JSONObject(json);
            trackingId = jsonObject.getString(MATProvider.TRACKING_ID);
            redirectUrl = jsonObject.getString("url");
        } catch (Exception e) {
            e.printStackTrace();
        }
        ContentValues values = new ContentValues();
        values.put(MATProvider.PUBLISHER_PACKAGE_NAME, getPackageName());
        values.put(MATProvider.TRACKING_ID, trackingId);
        Uri CONTENT_URI = Uri.parse("content://" + targetPackageName + "/referrer_apps");
        this.context.getContentResolver().insert(CONTENT_URI, values);
        if (doRedirect) {
            try {
                Intent i = new Intent("android.intent.action.VIEW", Uri.parse(redirectUrl));
                i.addFlags(268435456);
                this.context.startActivity(i);
            } catch (Exception e2) {
            }
        }
        return redirectUrl;
    }

    public int trackInstall() {
        return trackInstall(this.context);
    }

    public synchronized int trackInstall(Context context) {
        int iTrack;
        this.SP = context.getSharedPreferences(PREFS_INSTALL, 0);
        this.install = this.SP.getString("install", "");
        if (!this.install.equals("")) {
            this.SP = context.getSharedPreferences(PREFS_VERSION, 0);
            String savedVersion = this.SP.getString("version", "");
            if (savedVersion.length() != 0 && Integer.parseInt(savedVersion) != getAppVersion()) {
                if (DEBUG) {
                    Log.d(TAG, "App version has changed since last trackInstall, sending update to server");
                }
                track("update", null, 0.0d, null);
                SharedPreferences.Editor editor = this.SP.edit();
                editor.putString("version", Integer.toString(getAppVersion()));
                editor.commit();
                iTrack = 3;
            } else {
                if (DEBUG) {
                    Log.d(TAG, "Install has been tracked before");
                }
                iTrack = 2;
            }
        } else {
            this.SP = context.getSharedPreferences(PREFS_INSTALL, 0);
            SharedPreferences.Editor editor2 = this.SP.edit();
            editor2.putString("install", "installed");
            editor2.commit();
            this.SP = context.getSharedPreferences(PREFS_VERSION, 0);
            SharedPreferences.Editor editor3 = this.SP.edit();
            editor3.putString("version", Integer.toString(getAppVersion()));
            editor3.commit();
            this.install = "installed";
            iTrack = track("install", null, 0.0d, null);
        }
        return iTrack;
    }

    public int trackUpdate() {
        this.SP = this.context.getSharedPreferences(PREFS_INSTALL, 0);
        SharedPreferences.Editor editor = this.SP.edit();
        editor.putString("install", "installed");
        editor.commit();
        this.SP = this.context.getSharedPreferences(PREFS_VERSION, 0);
        SharedPreferences.Editor editor2 = this.SP.edit();
        editor2.putString("version", Integer.toString(getAppVersion()));
        editor2.commit();
        return track("update", null, 0.0d, null);
    }

    public int trackPurchase(String event, int purchaseStatus, double revenue, String currency) {
        setPurchaseStatus(purchaseStatus);
        return track(event, null, revenue, currency);
    }

    public int trackAction(String eventid) {
        return track(eventid, null, 0.0d, null);
    }

    public int trackAction(String eventid, Map map) {
        JSONObject jsonObject = new JSONObject(map);
        JSONArray jsonArray = new JSONArray();
        jsonArray.put(jsonObject);
        return track(eventid, jsonArray.toString(), 0.0d, null);
    }

    public int trackAction(String eventid, List list) {
        JSONArray jsonArray = new JSONArray();
        for (int i = 0; i < list.size(); i++) {
            JSONObject jsonObject = new JSONObject((Map) list.get(i));
            jsonArray.put(jsonObject);
        }
        return track(eventid, jsonArray.toString(), 0.0d, null);
    }

    public int trackAction(String eventid, double revenue) {
        return track(eventid, null, revenue, null);
    }

    public int trackAction(String eventid, double revenue, String currency) {
        return track(eventid, null, revenue, currency);
    }

    private synchronized int track(String eventid, String json, double revenue, String currency) {
        int i;
        if (this.initialized) {
            this.paramTable.remove("ei");
            this.paramTable.remove("en");
            setAction("conversion");
            if (containsChar(eventid)) {
                if (eventid.equals("open")) {
                    setAction("open");
                } else if (eventid.equals("close")) {
                    setAction("close");
                } else if (eventid.equals("install")) {
                    setAction("install");
                } else if (eventid.equals("update")) {
                    setAction("update");
                } else {
                    setEventName(eventid);
                }
            } else {
                setEventId(eventid);
            }
            setRevenue(revenue);
            if (currency != null) {
                setCurrencyCode(currency);
            }
            String link = null;
            try {
                link = buildLink();
            } catch (Exception e) {
                e.printStackTrace();
            }
            if (isOnline()) {
                try {
                    this.pool.schedule(new getLink(link, json), 3000L, TimeUnit.MILLISECONDS);
                } catch (Exception e2) {
                    e2.printStackTrace();
                }
            } else {
                addEventToQueue(link, json);
                if (DEBUG) {
                    Log.d(TAG, "Not online: track will be queued");
                }
            }
            i = 1;
        } else {
            i = -1;
        }
        return i;
    }

    private String buildLink() {
        String encryption = "https://";
        if (!this.httpsEncryption) {
            encryption = "http://";
        }
        StringBuilder link = new StringBuilder(encryption);
        link.append(getAdvertiserId()).append(".engine.mobileapptracking.com/serve?s=android&ver=").append(SDK_VERSION).append("&pn=").append(getPackageName());
        for (String key : this.paramTable.keySet()) {
            if (!this.encryptList.contains(key)) {
                link.append("&").append(key).append("=").append(this.paramTable.get(key));
            }
        }
        if (DEBUG) {
            link.append("&debug=1&skip_dup=1");
        }
        Uri allTitles = Uri.parse("content://" + getPackageName() + "/referrer_apps");
        Cursor c = this.context.getContentResolver().query(allTitles, null, null, null, "publisher_package_name desc");
        if (c != null && c.moveToFirst()) {
            String trackingId = c.getString(c.getColumnIndex(MATProvider.TRACKING_ID));
            try {
                trackingId = URLEncoder.encode(trackingId, "UTF-8");
            } catch (Exception e) {
            }
            this.paramTable.put(MATProvider.TRACKING_ID, trackingId);
        }
        try {
            c.close();
        } catch (NullPointerException e2) {
        }
        return link.toString();
    }

    private String buildData(String origLink) {
        StringBuilder link = new StringBuilder(origLink);
        if (getReferrer() != null && getReferrer().length() == 0) {
            this.SP = this.context.getSharedPreferences(PREFS_REFERRER, 0);
            try {
                String referrer = this.SP.getString("referrer", "");
                if (referrer.length() != 0) {
                    setReferrer(referrer);
                }
            } catch (ClassCastException e) {
                e.printStackTrace();
            }
        }
        SimpleDateFormat sdfDate = new SimpleDateFormat(DATE_FORMAT, Locale.US);
        Date now = new Date();
        String currentTime = sdfDate.format(now);
        try {
            currentTime = URLEncoder.encode(currentTime, "UTF-8");
        } catch (UnsupportedEncodingException e2) {
            if (DEBUG) {
                Log.d(TAG, "convert system date failed");
            }
        }
        StringBuilder data = new StringBuilder();
        for (String encrypt : this.encryptList) {
            if (this.paramTable.get(encrypt) != null) {
                data.append("&").append(encrypt).append("=").append(this.paramTable.get(encrypt));
            }
        }
        data.append("&sd=").append(currentTime);
        try {
            if (getFacebookAttributionId() != null) {
                link.append("&fb_cookie_id=").append(getFacebookAttributionId());
            }
        } catch (Exception e3) {
            e3.printStackTrace();
        }
        this.SP = this.context.getSharedPreferences(PREFS_FACEBOOK_INTENT, 0);
        String intent = this.SP.getString("action", "");
        if (intent.length() != 0) {
            try {
                intent = URLEncoder.encode(intent, "UTF-8");
            } catch (UnsupportedEncodingException e4) {
            }
            link.append("&source=").append(intent);
            SharedPreferences.Editor editor = this.SP.edit();
            editor.remove("action");
            editor.commit();
        }
        try {
            data = new StringBuilder(this.URLEnc.bytesToHex(this.URLEnc.encrypt(data.toString())));
        } catch (Exception e5) {
            e5.printStackTrace();
        }
        link.append("&da=").append(data.toString());
        return link.toString();
    }

    public class getUserAgent implements Runnable {
        private Context context;

        public getUserAgent(Context context) {
            this.context = context;
        }

        @Override
        public void run() {
            try {
                WebView webview = new WebView(this.context);
                webview.setVisibility(8);
                MobileAppTracker.this.setUserAgent(webview.getSettings().getUserAgentString());
                webview.destroy();
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
    }

    public class getLink implements Runnable {
        private String json;
        private String link;
        public int status = -2;

        public getLink(String link, String json) {
            this.link = null;
            this.json = null;
            this.link = link;
            this.json = json;
        }

        @Override
        public void run() {
            HttpResponse response;
            if (MobileAppTracker.DEBUG) {
                Log.d(MobileAppTracker.TAG, "Sending event to server...");
            }
            try {
                this.link = MobileAppTracker.this.buildData(this.link);
            } catch (Exception e) {
                e.printStackTrace();
            }
            try {
                if (this.json == null) {
                    response = MobileAppTracker.this.client.execute(new HttpGet(this.link));
                } else {
                    JSONObject data = new JSONObject();
                    JSONArray value = new JSONArray(this.json);
                    data.put("data", value);
                    StringEntity se = new StringEntity(data.toString());
                    se.setContentType("application/json");
                    HttpPost request = new HttpPost(this.link);
                    request.setEntity(se);
                    response = MobileAppTracker.this.client.execute(request);
                }
                this.status = response.getStatusLine().getStatusCode();
                if (this.status == 200) {
                    if (MobileAppTracker.DEBUG) {
                        Log.d(MobileAppTracker.TAG, "Event was sent");
                    }
                    BufferedReader reader = new BufferedReader(new InputStreamReader(response.getEntity().getContent(), "UTF-8"), 8192);
                    String success = reader.readLine();
                    reader.close();
                    if (success != null) {
                        String success2 = success.split("\\s*\\\"status\\\"\\s*\\:\\s*")[1];
                        if (!success2.startsWith("\"rejected\"")) {
                            if (MobileAppTracker.DEBUG) {
                                Log.d(MobileAppTracker.TAG, "Event was accepted by server");
                                return;
                            }
                            return;
                        } else {
                            String statusCode = success2.split("\\s*\\\"status_code\\\"\\:\\s*")[1].substring(0, 2);
                            if (MobileAppTracker.DEBUG) {
                                Log.d(MobileAppTracker.TAG, "Event was rejected by server: status code " + statusCode);
                                return;
                            }
                            return;
                        }
                    }
                    return;
                }
                MobileAppTracker.this.addEventToQueue(this.link, this.json);
                if (MobileAppTracker.DEBUG) {
                    Log.d(MobileAppTracker.TAG, "Event failed with status " + this.status);
                }
            } catch (Exception e2) {
                this.status = -3;
            }
        }
    }

    public String getAction() {
        return this.paramTable.get("ac");
    }

    public void setAction(String action) {
        putInParamTable("ac", action);
    }

    public String getAndroidId() {
        return this.paramTable.get("ad");
    }

    private void setAndroidId(String android_id) {
        putInParamTable("ad", android_id);
    }

    public String getAppName() {
        return this.paramTable.get("an");
    }

    private void setAppName(String app_name) {
        putInParamTable("an", app_name);
    }

    public int getAppVersion() {
        return Integer.parseInt(this.paramTable.get("av"));
    }

    private void setAppVersion(int app_version) {
        putInParamTable("av", Integer.toString(app_version));
    }

    public String getAdvertiserId() {
        return this.paramTable.get("adv");
    }

    public void setAdvertiserId(String advertiser_id) {
        putInParamTable("adv", advertiser_id);
    }

    public String getCarrier() {
        return this.paramTable.get("dc");
    }

    private void setCarrier(String carrier) {
        putInParamTable("dc", carrier);
    }

    public String getConnectionType() {
        return this.paramTable.get("connection_type");
    }

    private void setConnectionType(String connection_type) {
        putInParamTable("connection_type", connection_type);
    }

    public String getCountryCode() {
        return this.paramTable.get("cc");
    }

    private void setCountryCode(String country_code) {
        putInParamTable("cc", country_code);
    }

    public String getCurrencyCode() {
        return this.paramTable.get("c");
    }

    public void setCurrencyCode(String currency_code) {
        putInParamTable("c", currency_code);
    }

    public String getDeviceBrand() {
        return this.paramTable.get("db");
    }

    private void setDeviceBrand(String device_brand) {
        putInParamTable("db", device_brand);
    }

    public String getDeviceId() {
        return this.paramTable.get("d");
    }

    private void setDeviceId(String device_id) {
        putInParamTable("d", device_id);
    }

    public String getDeviceModel() {
        return this.paramTable.get("dm");
    }

    private void setDeviceModel(String device_model) {
        putInParamTable("dm", device_model);
    }

    public String getEventId() {
        return this.paramTable.get("ei");
    }

    public void setEventId(String event_id) {
        putInParamTable("ei", event_id);
    }

    public String getEventName() {
        return this.paramTable.get("en");
    }

    public void setEventName(String event_name) {
        putInParamTable("en", event_name);
    }

    public String getInstallDate() {
        return this.paramTable.get("id");
    }

    private void setInstallDate(String install_date) {
        putInParamTable("id", install_date);
    }

    public final String getKey() {
        return this.key;
    }

    public void setKey(String key) {
        this.key = key;
        this.URLEnc = new Encryption(key, IV);
    }

    public String getLanguage() {
        return this.paramTable.get("l");
    }

    private void setLanguage(String language) {
        putInParamTable("l", language);
    }

    public String getMacAddress() {
        return this.paramTable.get("ma");
    }

    private void setMacAddress(String mac_address) {
        putInParamTable("ma", mac_address);
    }

    public String getMatId() {
        return this.paramTable.get("mi");
    }

    private void setMatId(String mat_id) {
        putInParamTable("mi", mat_id);
    }

    public String getMCC() {
        return this.paramTable.get("mobile_country_code");
    }

    private void setMCC(String mcc) {
        putInParamTable("mobile_country_code", mcc);
    }

    public String getMNC() {
        return this.paramTable.get("mobile_network_code");
    }

    private void setMNC(String mnc) {
        putInParamTable("mobile_network_code", mnc);
    }

    public String getOsId() {
        return this.paramTable.get("oi");
    }

    public void setOsId(String os_id) {
        putInParamTable("oi", os_id);
    }

    public String getOsVersion() {
        return this.paramTable.get("ov");
    }

    private void setOsVersion(String os_version) {
        putInParamTable("ov", os_version);
    }

    public String getPackageName() {
        return this.paramTable.get("pn");
    }

    public void setPackageName(String package_name) {
        putInParamTable("pn", package_name);
    }

    private void setPurchaseStatus(int purchaseStatus) {
        putInParamTable("android_purchase_status", Integer.toString(purchaseStatus));
    }

    public String getReferrer() {
        return this.paramTable.get("ir");
    }

    public void setReferrer(String referrer) {
        putInParamTable("ir", referrer);
    }

    public String getRefId() {
        return this.paramTable.get("ar");
    }

    public void setRefId(String ref_id) {
        putInParamTable("ar", ref_id);
    }

    public String getRevenue() {
        return this.paramTable.get("r");
    }

    public void setRevenue(double revenue) {
        putInParamTable("r", Double.toString(revenue));
    }

    public String getScreenDensity() {
        return this.paramTable.get("screen_density");
    }

    private void setScreenDensity(String density) {
        putInParamTable("screen_density", density);
    }

    public String getScreenSize() {
        return this.paramTable.get("screen_layout_size");
    }

    private void setScreenSize(String screensize) {
        putInParamTable("screen_layout_size", screensize);
    }

    public String getSiteId() {
        return this.paramTable.get("si");
    }

    public void setSiteId(String site_id) {
        putInParamTable("si", site_id);
    }

    public String getTRUSTeId() {
        return this.paramTable.get("tpid");
    }

    public void setTRUSTeId(String tpid) {
        putInParamTable("tpid", tpid);
    }

    private void setUserAgent(String user_agent) {
        putInParamTable("ua", user_agent);
    }

    public String getUserId() {
        return this.paramTable.get("ui");
    }

    public void setUserId(String user_id) {
        putInParamTable("ui", user_id);
    }

    private void putInParamTable(String key, String value) {
        try {
            value = URLEncoder.encode(value, "UTF-8");
            this.paramTable.put(key, value);
        } catch (UnsupportedEncodingException e) {
            if (DEBUG) {
                Log.d(TAG, "Failed encoding " + value);
            }
        } catch (NullPointerException e2) {
            if (DEBUG) {
                Log.d(TAG, "Failed to set " + key + ": received null");
            }
        }
    }

    public void setHttpsEncryption(boolean use_https) {
        this.httpsEncryption = use_https;
    }

    public void setDebugMode(boolean debug) {
        DEBUG = debug;
    }

    private String getDeviceId(Context context) {
        return ((TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE)).getDeviceId();
    }

    private static boolean containsChar(String s) {
        for (char c : s.toCharArray()) {
            if (Character.isLetter(c)) {
                return true;
            }
        }
        return false;
    }

    private String getFacebookAttributionId() {
        String[] projection = {ATTRIBUTION_ID_COLUMN_NAME};
        Cursor c = this.context.getContentResolver().query(ATTRIBUTION_ID_CONTENT_URI, projection, null, null, null);
        if (c == null || !c.moveToFirst()) {
            return null;
        }
        return c.getString(c.getColumnIndex(ATTRIBUTION_ID_COLUMN_NAME));
    }
}
