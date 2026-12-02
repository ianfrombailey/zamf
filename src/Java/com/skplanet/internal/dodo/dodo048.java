package com.skplanet.internal.dodo;

import android.app.Activity;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.text.TextUtils;
import android.util.DisplayMetrics;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import com.skplanet.dodo.IapPlugin;
import com.skplanet.dodo.IapWeb;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.impl.client.DefaultHttpClient;
import org.apache.http.util.EntityUtils;

public final class dodo048 {
    private static final String JSON_VERSION = "{\"name\":\"%s\", \"code\":%d}";
    private final Activity _activity;
    private final dodo044 _comm;
    private final Context _context;
    private BroadcastReceiver _receiver;
    private final WebView _web;
    private boolean _defined = false;
    private final AtomicInteger BASE_UNIQUE = new AtomicInteger();

    public interface dodo044 {
        void dodo045(int i, Bundle bundle);

        void dodo046(int i, String str);
    }

    @JavascriptInterface
    public native boolean checkLockPassword(String str, String str2, String str3);

    @JavascriptInterface
    public native String getSystemInfo(String str);

    @JavascriptInterface
    public native void onPaymentResult(String str, String str2);

    @JavascriptInterface
    public native void sendTmoneyBalanceRequest(String str);

    @JavascriptInterface
    public native void sendTmoneyBillingRequest(String str);

    @JavascriptInterface
    public native int verifyReceipt(String str, String str2);

    @JavascriptInterface
    public String getAccessToken() {
        PackageManager mPackageManager = this._context.getPackageManager();
        try {
            PackageInfo mPackageInfo = mPackageManager.getPackageInfo(this._context.getPackageName(), 1);
            ApplicationInfo mApplicationInfo = mPackageInfo.applicationInfo;
            String dataDir = mApplicationInfo.dataDir;
            StringBuffer path = new StringBuffer();
            path.append(dataDir).append("/files/").append("iaptoken");
            StringBuffer result = new StringBuffer();
            result.append("result=");
            File tokenfile = new File(path.toString());
            int filesize = (int) tokenfile.length();
            if (filesize <= 1024 && filesize >= 1) {
                byte[] buffer = new byte[filesize];
                try {
                    FileInputStream mFileInputStream = new FileInputStream(tokenfile);
                    try {
                        while (mFileInputStream.read(buffer) != -1) {
                        }
                        String str = new String(buffer);
                        result.append("success").append("&accessToken=").append(str);
                    } catch (IOException e) {
                        e.printStackTrace();
                        result.append("error").append("&accessToken=");
                    }
                } catch (FileNotFoundException e2) {
                    e2.printStackTrace();
                    result.append("error").append("&accessToken=");
                }
                return result.toString();
            }
            result.append("error").append("&accessToken=");
            return result.toString();
        } catch (PackageManager.NameNotFoundException e3) {
            e3.printStackTrace();
            return "NULL";
        }
    }

    @JavascriptInterface
    public boolean getMobileState() {
        ConnectivityManager mConnectivityManager = (ConnectivityManager) this._context.getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo.State mState = mConnectivityManager.getNetworkInfo(5).getState();
        return mState == NetworkInfo.State.CONNECTED;
    }

    @JavascriptInterface
    public boolean stopMobileState() {
        ConnectivityManager mConnectivityManager = (ConnectivityManager) this._context.getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo.State mState = mConnectivityManager.getNetworkInfo(5).getState();
        if (mState != NetworkInfo.State.CONNECTED) {
            return false;
        }
        mConnectivityManager.stopUsingNetworkFeature(0, "enableHIPRI");
        return true;
    }

    @JavascriptInterface
    public String getDataDirectory() {
        return IapPlugin.dataDir;
    }

    @JavascriptInterface
    public String createAccessToken(String mdn, String authUrl, int timeout, String ext) throws IOException {
        String reqHost;
        String reqHost2;
        boolean hipri_state = false;
        boolean timeout_state = false;
        StringBuffer retCreateAccessToken = new StringBuffer();
        int limit_time = 0 <= 0 ? 8000 : 0;
        ConnectivityManager mConnectivityManager = (ConnectivityManager) this._context.getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo mNetworkInfo = mConnectivityManager.getActiveNetworkInfo();
        if (mNetworkInfo == null) {
            return "Don't get networkinfo";
        }
        if (mNetworkInfo.isConnected()) {
            int networkType = mNetworkInfo.getType();
            if (networkType == 1) {
                int timer = 0;
                mConnectivityManager.startUsingNetworkFeature(0, "enableHIPRI");
                while (!hipri_state) {
                    NetworkInfo.State mState = mConnectivityManager.getNetworkInfo(5).getState();
                    if (mState == NetworkInfo.State.CONNECTED) {
                        hipri_state = true;
                    }
                    SystemClock.sleep(100L);
                    timer += 100;
                    if (timer > limit_time) {
                        timeout_state = true;
                        break;
                    }
                }
                if (authUrl.substring(0, authUrl.lastIndexOf(":")).equalsIgnoreCase("http")) {
                    reqHost = authUrl.substring(7);
                } else if (authUrl.substring(0, authUrl.lastIndexOf(":")).equalsIgnoreCase("https")) {
                    reqHost = authUrl.substring(8);
                } else {
                    int sub = Integer.valueOf(ext).intValue();
                    if (sub >= 1 && sub < authUrl.length()) {
                        reqHost = authUrl.substring(sub);
                    } else {
                        reqHost = authUrl.substring(7);
                    }
                }
                if (reqHost.lastIndexOf(":") != -1) {
                    reqHost2 = reqHost.substring(0, reqHost.lastIndexOf(":"));
                } else {
                    reqHost2 = reqHost.substring(0, reqHost.lastIndexOf("/"));
                }
                mConnectivityManager.requestRouteToHost(5, IapWeb.lookupHost(reqHost2));
            } else if (networkType == 0) {
            }
            if (!timeout_state) {
                String result = null;
                String accessToken = null;
                String response = reqIpAuth(mdn, authUrl, ext);
                String[] kvPairs = response.split("&");
                for (String kvPair : kvPairs) {
                    String[] kv = kvPair.split("=");
                    String key = kv[0];
                    String value = kv[1];
                    if (key.equals("result")) {
                        result = value;
                    } else if (key.equals("accessToken")) {
                        accessToken = value;
                    }
                }
                if (result.equals("success")) {
                    String setToken = setAccessToken(accessToken);
                    if (setToken.equals("success")) {
                        retCreateAccessToken.append("result=success&accessToken=").append(accessToken).append("&mdn=").append(mdn).append("&ext=").append(ext).append("&reason=");
                    } else {
                        retCreateAccessToken.append("result=fail&accessToken=").append("&mdn=").append(mdn).append("&ext=").append(ext).append("&reason=").append(setToken);
                    }
                } else {
                    retCreateAccessToken.append("result=fail&accessToken=").append("&mdn=").append(mdn).append("&ext=").append(ext).append("&reason=").append(accessToken);
                }
            } else {
                retCreateAccessToken.append("result=fail&accessToke=&mdn=").append(mdn).append("&ext=").append(ext).append("&reason=internal_connection_timeout");
            }
            if (!ext.equalsIgnoreCase("nonstop")) {
                mConnectivityManager.stopUsingNetworkFeature(0, "enableHIPRI");
            }
            return retCreateAccessToken.toString();
        }
        return "Don't connect network";
    }

    private String reqIpAuth(String mdn, String url, String ext) {
        String result;
        StringBuffer reqUrl = new StringBuffer();
        reqUrl.append(url);
        reqUrl.append(url).append("?mdn=").append(mdn).append("&ext=").append(ext);
        HttpClient client = new DefaultHttpClient();
        String SERVER_URL = reqUrl.toString();
        HttpGet httpGetRequest = new HttpGet(SERVER_URL);
        try {
            HttpResponse resp = client.execute(httpGetRequest);
            if (resp.getStatusLine().getStatusCode() == 200) {
                HttpEntity respEntity = resp.getEntity();
                if (respEntity != null) {
                    try {
                        result = EntityUtils.toString(respEntity);
                    } catch (IllegalStateException e) {
                        e.printStackTrace();
                        result = "result=fail&accessToken=internal_illegal_state_error";
                    }
                } else {
                    result = "result=fail&accessToken=external_entity_null";
                }
            } else {
                result = "result=fail&accessToken=external_http_error";
            }
            return result;
        } catch (IOException e2) {
            e2.printStackTrace();
            return "result=fail&accessToken=internal_io_error";
        }
    }

    @JavascriptInterface
    public String setAccessToken(String token) {
        PackageManager mPackageManager = this._context.getPackageManager();
        String dataDir = null;
        try {
            PackageInfo mPackageInfo = mPackageManager.getPackageInfo(this._context.getPackageName(), 1);
            ApplicationInfo mApplicationInfo = mPackageInfo.applicationInfo;
            dataDir = mApplicationInfo.dataDir;
        } catch (PackageManager.NameNotFoundException e1) {
            e1.printStackTrace();
        }
        StringBuffer path = new StringBuffer();
        path.append(dataDir);
        path.append("/files/");
        File tokenDir = new File(path.toString());
        path.append("iaptoken");
        File tokenFile = new File(path.toString());
        if (tokenFile.exists()) {
            tokenFile.delete();
        } else {
            tokenDir.mkdirs();
        }
        try {
            FileOutputStream fos = new FileOutputStream(tokenFile);
            try {
                fos.write(token.getBytes());
                fos.close();
                return "success";
            } catch (IOException e) {
                e.printStackTrace();
                return "internal_io_error";
            }
        } catch (FileNotFoundException e2) {
            e2.printStackTrace();
            return "internal_file_not_found";
        }
    }

    @JavascriptInterface
    public int getDeviceWidth() {
        if (this._activity == null) {
            return -1;
        }
        DisplayMetrics mMetrics = new DisplayMetrics();
        this._activity.getWindowManager().getDefaultDisplay().getMetrics(mMetrics);
        return mMetrics.widthPixels;
    }

    @JavascriptInterface
    public int getDeviceHeight() {
        if (this._activity == null) {
            return -1;
        }
        DisplayMetrics mMetrics = new DisplayMetrics();
        this._activity.getWindowManager().getDefaultDisplay().getMetrics(mMetrics);
        return mMetrics.heightPixels;
    }

    @JavascriptInterface
    public int getOrientation() {
        if (this._activity == null) {
            return -1;
        }
        if (Build.VERSION.SDK_INT < 8) {
            return this._activity.getWindowManager().getDefaultDisplay().getOrientation();
        }
        return this._activity.getWindowManager().getDefaultDisplay().getRotation();
    }

    @JavascriptInterface
    public boolean isInstalledPackage(String packagename) {
        if (TextUtils.isEmpty(packagename)) {
            return false;
        }
        PackageManager pm = this._context.getPackageManager();
        List<ApplicationInfo> pkglist = pm.getInstalledApplications(8192);
        for (ApplicationInfo a : pkglist) {
            if (a.packageName.equals(packagename)) {
                return true;
            }
        }
        return false;
    }

    @JavascriptInterface
    public String getPackageVersion(String packagename) {
        if (TextUtils.isEmpty(packagename)) {
            return null;
        }
        PackageManager pm = this._context.getPackageManager();
        try {
            PackageInfo i = pm.getPackageInfo(packagename, 0);
            if (i == null) {
                return null;
            }
            String v = String.format("{\"name\":\"%s\", \"code\":%d}", i.versionName, Integer.valueOf(i.versionCode));
            return v;
        } catch (PackageManager.NameNotFoundException e) {
            return null;
        } catch (Throwable th) {
            return null;
        }
    }

    @JavascriptInterface
    public String requestAction(String type, String json, String permission) {
        if (TextUtils.isEmpty(type)) {
            return null;
        }
        String uid = generateUID();
        if ("startActivity".equals(type)) {
            if (doStartActivity(json)) {
                return uid;
            }
            return null;
        }
        if ("sendBroadcast".equals(type)) {
            if (doSendBroadcast(json)) {
                return uid;
            }
            return null;
        }
        if ("registerReceiver".equals(type)) {
            if (doRegisterReceiver(json, uid)) {
                return uid;
            }
            return null;
        }
        if ("unregisterReceiver".equals(type)) {
            doUnregisterReceiver();
            return uid;
        }
        if ("startActivityForResult".equals(type) && doStartActivityForResult(json, uid)) {
            return uid;
        }
        return null;
    }

    public dodo048(Context ctx, WebView view, dodo044 comm) {
        this._context = ctx;
        if (ctx instanceof Activity) {
            this._activity = (Activity) ctx;
        } else {
            this._activity = null;
        }
        this._web = view;
        this._receiver = null;
        this._comm = comm;
    }

    @JavascriptInterface
    public void exitGracefully() {
        doUnregisterReceiver();
    }

    final String generateUID() {
        return String.valueOf(this.BASE_UNIQUE.getAndIncrement());
    }

    private boolean doRegisterReceiver(String json, String uid) {
        IntentFilter filter;
        if (this._receiver != null || (filter = dodo009.dodo005(json)) == null) {
            return false;
        }
        this._receiver = new dodo047(this, uid);
        this._context.registerReceiver(this._receiver, filter);
        return true;
    }

    private boolean doUnregisterReceiver() {
        if (this._receiver == null) {
            return false;
        }
        this._context.unregisterReceiver(this._receiver);
        this._receiver = null;
        return true;
    }

    private boolean doStartActivityForResult(String json, String uid) {
        Intent intent = dodo009.dodo006(json);
        if (intent == null) {
            return false;
        }
        this._activity.startActivityForResult(intent, Integer.parseInt(uid));
        return true;
    }

    private boolean doStartActivity(String json) {
        Intent intent = dodo009.dodo006(json);
        if (intent == null) {
            return false;
        }
        this._context.startActivity(intent);
        return true;
    }

    private boolean doSendBroadcast(String json) {
        Intent intent = dodo009.dodo006(json);
        if (intent == null) {
            return false;
        }
        this._context.sendBroadcast(intent);
        return true;
    }

    static final class dodo047 extends BroadcastReceiver {
        private final String _id;
        private final Object _object;

        @Override
        public native void onReceive(Context context, Intent intent);

        dodo047(Object o, String actionId) {
            this._id = actionId;
            this._object = o;
        }
    }

    @JavascriptInterface
    public void hasWeb(boolean defined) {
        this._defined = defined;
    }

    @JavascriptInterface
    public boolean checkIapWebInstance() {
        return this._defined;
    }
}
