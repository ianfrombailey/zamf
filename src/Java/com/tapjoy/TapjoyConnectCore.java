package com.tapjoy;

import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.content.pm.FeatureInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.net.ConnectivityManager;
import android.net.Uri;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import android.util.Log;
import java.lang.reflect.Field;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Hashtable;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.Timer;
import java.util.TimerTask;
import java.util.Vector;
import org.w3c.dom.Document;

public class TapjoyConnectCore {
    private static final String TAG = "TapjoyConnect";
    private boolean initialized;
    private static Context context = null;
    private static TapjoyConnectCore tapjoyConnectCore = null;
    private static TapjoyURLConnection tapjoyURLConnection = null;
    private static TapjoyConnectNotifier connectNotifier = null;
    private static TapjoyViewNotifier viewNotifier = null;
    private static String androidID = "";
    private static String sessionID = "";
    private static String deviceID = "";
    private static String sha2DeviceID = "";
    private static String macAddress = "";
    private static String deviceModel = "";
    private static String deviceManufacturer = "";
    private static String deviceType = "";
    private static String deviceOSVersion = "";
    private static String deviceCountryCode = "";
    private static String deviceLanguage = "";
    private static String appID = "";
    private static String appVersion = "";
    private static String libraryVersion = "";
    private static String bridgeVersion = "";
    private static String deviceScreenDensity = "";
    private static String deviceScreenLayoutSize = "";
    private static String userID = "";
    private static boolean deviceLocation = false;
    private static String platformName = "";
    private static String carrierName = "";
    private static String carrierCountryCode = "";
    private static String mobileCountryCode = "";
    private static String mobileNetworkCode = "";
    private static String connectionType = "";
    private static String connectionSubType = "";
    private static String storeName = "";
    private static String secretKey = "";
    private static String plugin = TapjoyConstants.TJC_PLUGIN_NATIVE;
    private static String sdkType = "";
    private static String hostURL = TapjoyConstants.TJC_SERVICE_URL;
    private static String redirectDomain = "";
    private static boolean videoEnabled = false;
    private static String videoIDs = "";
    private static float currencyMultiplier = 1.0f;
    private static boolean shareFacebook = false;
    private static boolean shareTwitter = false;
    private static boolean shareGooglePlus = false;
    private static boolean shareLinkedIn = false;
    private static boolean storeView = false;
    private static String paidAppActionID = null;
    private static long lastTimeStamp = 0;
    private static Hashtable<String, String> connectFlags = null;
    private static String matchingPackageNames = "";
    private long elapsed_time = 0;
    private Timer timer = null;
    private boolean appPaused = false;

    public static TapjoyConnectCore getInstance() {
        return tapjoyConnectCore;
    }

    public static void requestTapjoyConnect(Context applicationContext, String app_ID, String secret_Key) {
        requestTapjoyConnect(applicationContext, app_ID, secret_Key, null);
    }

    public static void requestTapjoyConnect(Context applicationContext, String app_ID, String secret_Key, Hashtable<String, String> flags) {
        requestTapjoyConnect(applicationContext, app_ID, secret_Key, flags, null);
    }

    public static void requestTapjoyConnect(Context applicationContext, String app_ID, String secret_Key, Hashtable<String, String> flags, TapjoyConnectNotifier notifier) {
        appID = app_ID;
        secretKey = secret_Key;
        connectFlags = flags;
        connectNotifier = notifier;
        tapjoyConnectCore = new TapjoyConnectCore(applicationContext);
    }

    public TapjoyConnectCore(Context applicationContext) {
        this.initialized = false;
        context = applicationContext;
        tapjoyURLConnection = new TapjoyURLConnection();
        if (init()) {
            TapjoyLog.i(TAG, "URL parameters: " + getURLParams());
            callConnect();
            sendOfflineLogs();
            if (getFlagValue(TapjoyConnectFlag.USER_ID) != null && getFlagValue(TapjoyConnectFlag.USER_ID).length() > 0) {
                TapjoyLog.i(TAG, "Setting userID to: " + getFlagValue(TapjoyConnectFlag.USER_ID));
                setUserID(getFlagValue(TapjoyConnectFlag.USER_ID));
            }
            this.initialized = true;
        }
    }

    public void callConnect() {
        new Thread(new ConnectThread()).start();
    }

    public void appPause() {
        this.appPaused = true;
    }

    public void appResume() {
        if (this.appPaused) {
            generateSessionID();
            this.appPaused = false;
        }
    }

    public static Map<String, String> getURLParams() {
        Map<String, String> params = getGenericURLParams();
        params.putAll(getTimeStampAndVerifierParams());
        return params;
    }

    public static Map<String, String> getGenericURLParams() {
        Map<String, String> params = getParamsWithoutAppID();
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_APP_ID_NAME, appID, true);
        return params;
    }

    private static Map<String, String> getParamsWithoutAppID() {
        Map<String, String> params = new HashMap<>();
        if (getFlagValue(TapjoyConnectFlag.SHA_2_UDID) != null && getFlagValue(TapjoyConnectFlag.SHA_2_UDID).equals("true")) {
            TapjoyUtil.safePut(params, TapjoyConstants.TJC_SHA2_DEVICE_ID_NAME, sha2DeviceID, true);
        } else {
            TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_ID_NAME, deviceID, true);
        }
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_USER_ID, userID, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_ANDROID_ID, androidID, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_MAC_ADDRESS, macAddress, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_NAME, deviceModel, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_TYPE_NAME, deviceType, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_OS_VERSION_NAME, deviceOSVersion, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_COUNTRY_CODE, deviceCountryCode, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_LANGUAGE, deviceLanguage, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_APP_VERSION_NAME, appVersion, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CONNECT_LIBRARY_VERSION_NAME, libraryVersion, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CONNECT_BRIDGE_VERSION_NAME, bridgeVersion, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_PLATFORM, platformName, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CURRENCY_MULTIPLIER, Float.toString(currencyMultiplier), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CARRIER_NAME, carrierName, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CARRIER_COUNTRY_CODE, carrierCountryCode, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_MOBILE_COUNTRY_CODE, mobileCountryCode, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_MOBILE_NETWORK_CODE, mobileNetworkCode, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_MANUFACTURER, deviceManufacturer, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_SCREEN_DENSITY, deviceScreenDensity, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_SCREEN_LAYOUT_SIZE, deviceScreenLayoutSize, true);
        connectionType = getConnectionType();
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CONNECTION_TYPE, connectionType, true);
        connectionSubType = getConnectionSubType();
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_CONNECTION_SUBTYPE, connectionSubType, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_PLUGIN, plugin, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SDK_TYPE, sdkType, true);
        TapjoyUtil.safePut(params, "store_name", storeName, true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_DEVICE_LOCATION, String.valueOf(deviceLocation), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SHARE_FACEBOOK, String.valueOf(shareFacebook), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SHARE_TWITTER, String.valueOf(shareTwitter), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SHARE_GOOGLEPLUS, String.valueOf(shareGooglePlus), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SHARE_LINKEDIN, String.valueOf(shareLinkedIn), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_STORE_VIEW, String.valueOf(storeView), true);
        if (sessionID == null || sessionID.length() == 0 || System.currentTimeMillis() - lastTimeStamp > 1800000) {
            sessionID = generateSessionID();
        } else {
            lastTimeStamp = System.currentTimeMillis();
        }
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_SESSION_ID, sessionID, true);
        return params;
    }

    private boolean init() {
        String value;
        if (!validatePermissions()) {
            Log.e(TAG, "Unable to initialize TapjoySDK because required permissions are missing.");
            return false;
        }
        PackageManager manager = context.getPackageManager();
        try {
            if (connectFlags == null) {
                connectFlags = new Hashtable<>();
            }
            if (manager != null) {
                ApplicationInfo appInfo = manager.getApplicationInfo(context.getPackageName(), 128);
                if (appInfo != null && appInfo.metaData != null) {
                    String[] arr$ = TapjoyConnectFlag.FLAG_ARRAY;
                    for (String key : arr$) {
                        Object obj = appInfo.metaData.get("tapjoy." + key);
                        if (obj != null && (value = obj.toString()) != null) {
                            TapjoyLog.i(TAG, "Found manifest flag: " + key + ", " + value);
                            connectFlags.put(key, value);
                        }
                    }
                    TapjoyLog.i(TAG, "Metadata successfully loaded");
                } else {
                    TapjoyLog.i(TAG, "No metadata present.");
                }
            }
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Error reading manifest meta-data: " + e.toString());
        }
        if (getFlagValue(TapjoyConnectFlag.ENABLE_LOGGING) != null && getFlagValue(TapjoyConnectFlag.ENABLE_LOGGING).equals("true")) {
            TapjoyLog.enableLogging(true);
        }
        try {
            androidID = Settings.Secure.getString(context.getContentResolver(), TapjoyConstants.TJC_ANDROID_ID);
            if (androidID != null) {
                androidID = androidID.toLowerCase();
            }
            PackageInfo packageInfo = manager.getPackageInfo(context.getPackageName(), 0);
            appVersion = packageInfo.versionName;
            deviceType = TapjoyConstants.TJC_DEVICE_PLATFORM_TYPE;
            platformName = TapjoyConstants.TJC_DEVICE_PLATFORM_TYPE;
            deviceModel = Build.MODEL;
            deviceManufacturer = Build.MANUFACTURER;
            deviceOSVersion = Build.VERSION.RELEASE;
            deviceCountryCode = Locale.getDefault().getCountry();
            deviceLanguage = Locale.getDefault().getLanguage();
            libraryVersion = TapjoyConstants.TJC_LIBRARY_VERSION_NUMBER;
            bridgeVersion = "1.0.3";
            hostURL = TapjoyConstants.TJC_SERVICE_URL;
            TelephonyManager telephonyManager = (TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE);
            if (telephonyManager != null) {
                carrierName = telephonyManager.getNetworkOperatorName();
                carrierCountryCode = telephonyManager.getNetworkCountryIso();
                if (telephonyManager.getNetworkOperator() != null && (telephonyManager.getNetworkOperator().length() == 5 || telephonyManager.getNetworkOperator().length() == 6)) {
                    mobileCountryCode = telephonyManager.getNetworkOperator().substring(0, 3);
                    mobileNetworkCode = telephonyManager.getNetworkOperator().substring(3);
                }
                if (isPermissionGranted("android.permission.READ_PHONE_STATE")) {
                    try {
                        if (getFlagValue(TapjoyConnectFlag.DEBUG_DEVICE_ID) != null && getFlagValue(TapjoyConnectFlag.DEBUG_DEVICE_ID).length() > 0) {
                            deviceID = getFlagValue(TapjoyConnectFlag.DEBUG_DEVICE_ID);
                        } else {
                            deviceID = telephonyManager.getDeviceId();
                        }
                        TapjoyLog.i(TAG, "deviceID: " + deviceID);
                        boolean validDeviceID = false;
                        if (deviceID == null) {
                            TapjoyLog.e(TAG, "Device id is null.");
                        } else if (deviceID.length() == 0 || deviceID.equals("000000000000000") || deviceID.equals("0")) {
                            TapjoyLog.e(TAG, "Device id is empty or an emulator.");
                        } else {
                            deviceID = deviceID.toLowerCase(Locale.getDefault());
                            validDeviceID = true;
                        }
                        TapjoyLog.i(TAG, "ANDROID SDK VERSION: " + Build.VERSION.SDK_INT);
                        if (Build.VERSION.SDK_INT >= 9) {
                            TapjoyLog.i(TAG, "TRYING TO GET SERIAL OF 2.3+ DEVICE...");
                            String serialID = getSerial();
                            if (!validDeviceID) {
                                deviceID = serialID;
                            }
                            if (deviceID == null) {
                                TapjoyLog.e(TAG, "SERIAL: Device id is null.");
                            } else if (deviceID.length() == 0 || deviceID.equals("000000000000000") || deviceID.equals("0") || deviceID.equals("unknown")) {
                                TapjoyLog.e(TAG, "SERIAL: Device id is empty or an emulator.");
                            } else {
                                deviceID = deviceID.toLowerCase(Locale.getDefault());
                                validDeviceID = true;
                            }
                        }
                        if (validDeviceID) {
                            sha2DeviceID = TapjoyUtil.SHA256(deviceID);
                        }
                    } catch (Exception e2) {
                        TapjoyLog.e(TAG, "Cannot get deviceID. e: " + e2.toString());
                        deviceID = null;
                    }
                } else {
                    TapjoyLog.i(TAG, "*** ignore deviceID");
                }
            }
            try {
                if (Build.VERSION.SDK_INT > 3) {
                    TapjoyDisplayMetricsUtil displayMetricsUtil = new TapjoyDisplayMetricsUtil(context);
                    deviceScreenDensity = "" + displayMetricsUtil.getScreenDensity();
                    deviceScreenLayoutSize = "" + displayMetricsUtil.getScreenLayoutSize();
                }
            } catch (Exception e) {
                TapjoyLog.e(TAG, "Error getting screen density/dimensions/layout: " + e.toString());
            }
            if (isPermissionGranted("android.permission.ACCESS_WIFI_STATE")) {
                try {
                    WifiManager wifiManager = (WifiManager) context.getSystemService(TapjoyConstants.TJC_CONNECTION_TYPE_WIFI);
                    if (wifiManager != null) {
                        WifiInfo wifiInfo = wifiManager.getConnectionInfo();
                        if (wifiInfo != null) {
                            macAddress = wifiInfo.getMacAddress();
                            if (macAddress != null) {
                                macAddress = macAddress.replace(":", "").toLowerCase();
                            }
                        }
                    }
                } catch (Exception e) {
                    TapjoyLog.e(TAG, "Error getting device mac address: " + e.toString());
                }
            } else {
                TapjoyLog.i(TAG, "*** ignore macAddress");
            }
            try {
                deviceLocation = detectCapability("android.hardware.location", "android.permission.ACCESS_FINE_LOCATION");
            } catch (Exception e) {
                TapjoyLog.e(TAG, "Error trying to detect capabilities on devicee: " + e.toString());
            }
            try {
                shareFacebook = detectSharingApplication("com.facebook.");
                shareTwitter = detectSharingApplication("com.twitter.");
                shareGooglePlus = detectSharingApplication("com.google.android.apps.plus");
                shareLinkedIn = detectSharingApplication("com.linkedin.");
            } catch (Exception e) {
                TapjoyLog.e(TAG, "Error trying to detect sharing applications installed on devicee: " + e.toString());
            }
            if (getFlagValue("store_name") != null && getFlagValue("store_name").length() > 0) {
                storeName = getFlagValue("store_name");
                ArrayList<String> supportedStores = new ArrayList<>(Arrays.asList(TapjoyConnectFlag.STORE_ARRAY));
                if (!supportedStores.contains(storeName)) {
                    TapjoyLog.w(TAG, "Warning -- undefined STORE_NAME: " + storeName);
                }
            }
            try {
                storeView = detectStore(storeName);
            } catch (Exception e) {
                TapjoyLog.e(TAG, "Error trying to detect store intent on devicee: " + e.toString());
            }
            TapjoyLog.i(TAG, "deviceID: " + deviceID + ((getFlagValue(TapjoyConnectFlag.DEBUG_DEVICE_ID) == null || getFlagValue(TapjoyConnectFlag.DEBUG_DEVICE_ID).length() <= 0) ? "" : " *debug_device_id*"));
            TapjoyLog.i(TAG, "sha2_udid: " + sha2DeviceID);
            Map<String, String> params = getGenericURLParams();
            for (Map.Entry<String, String> entry : params.entrySet()) {
                TapjoyLog.i(TAG, entry.getKey() + ": " + entry.getValue());
            }
            if (connectFlags != null) {
                TapjoyLog.i(TAG, "Connect Flags:");
                TapjoyLog.i(TAG, "--------------------");
                Set<Map.Entry<String, String>> entries = connectFlags.entrySet();
                for (Map.Entry<String, String> item : entries) {
                    TapjoyLog.i(TAG, "key: " + item.getKey() + ", value: " + Uri.encode(item.getValue()));
                    if (item.getKey().equals(TapjoyConnectFlag.SHA_2_UDID) && !sdkType.equals(TapjoyConstants.TJC_SDK_TYPE_CONNECT)) {
                        TapjoyLog.w(TAG, "WARNING -- only the Connect/Advertiser SDK can support sha_2_udid");
                        connectFlags.remove(TapjoyConnectFlag.SHA_2_UDID);
                    }
                }
                if (getFlagValue(TapjoyConnectFlag.DEBUG_HOST_URL) != null && getFlagValue(TapjoyConnectFlag.DEBUG_HOST_URL).length() > 0) {
                    hostURL = getFlagValue(TapjoyConnectFlag.DEBUG_HOST_URL);
                }
                redirectDomain = hostURL.substring(hostURL.indexOf("//") + "//".length(), hostURL.lastIndexOf("/"));
                TapjoyLog.i(TAG, "hostURL: [" + hostURL + "]");
                TapjoyLog.i(TAG, "redirectDomain: [" + redirectDomain + "]");
                TapjoyLog.i(TAG, "--------------------");
            }
        } catch (Exception e8) {
            TapjoyLog.e(TAG, "Error initializing Tapjoy parameters.  e=" + e8.toString());
            e8.printStackTrace();
        }
        if (deviceID != null && deviceID.length() > 0) {
            userID = deviceID;
        } else if (macAddress != null && macAddress.length() > 0) {
            userID = macAddress;
        } else if (androidID != null && androidID.length() > 0) {
            userID = androidID;
        } else {
            return false;
        }
        return true;
    }

    private class PaidAppTimerTask extends TimerTask {
        private PaidAppTimerTask() {
        }

        @Override
        public void run() {
            TapjoyConnectCore.this.elapsed_time += 10000;
            TapjoyLog.i(TapjoyConnectCore.TAG, "elapsed_time: " + TapjoyConnectCore.this.elapsed_time + " (" + ((TapjoyConnectCore.this.elapsed_time / 1000) / 60) + "m " + ((TapjoyConnectCore.this.elapsed_time / 1000) % 60) + "s)");
            SharedPreferences prefs = TapjoyConnectCore.context.getSharedPreferences(TapjoyConstants.TJC_PREFERENCE, 0);
            SharedPreferences.Editor editor = prefs.edit();
            editor.putLong(TapjoyConstants.PREF_ELAPSED_TIME, TapjoyConnectCore.this.elapsed_time);
            editor.commit();
            if (TapjoyConnectCore.this.elapsed_time >= 900000) {
                TapjoyLog.i(TapjoyConnectCore.TAG, "timer done...");
                if (TapjoyConnectCore.paidAppActionID != null && TapjoyConnectCore.paidAppActionID.length() > 0) {
                    TapjoyLog.i(TapjoyConnectCore.TAG, "Calling PPA actionComplete...");
                    TapjoyConnectCore.this.actionComplete(TapjoyConnectCore.paidAppActionID);
                }
                cancel();
            }
        }
    }

    private static boolean handleConnectResponse(String response) {
        Document document = TapjoyUtil.buildDocument(response);
        if (document == null) {
            return true;
        }
        String nodeValue = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("PackageNames"));
        if (nodeValue != null && nodeValue.length() > 0) {
            Vector<String> allPackageNames = new Vector<>();
            int current = 0;
            while (true) {
                int index = nodeValue.indexOf(44, current);
                if (index == -1) {
                    break;
                }
                TapjoyLog.i(TAG, "parse: " + nodeValue.substring(current, index).trim());
                allPackageNames.add(nodeValue.substring(current, index).trim());
                current = index + 1;
            }
            TapjoyLog.i(TAG, "parse: " + nodeValue.substring(current).trim());
            allPackageNames.add(nodeValue.substring(current).trim());
            matchingPackageNames = "";
            List<ApplicationInfo> applications = context.getPackageManager().getInstalledApplications(0);
            for (ApplicationInfo appInfo : applications) {
                if ((appInfo.flags & 1) != 1 && allPackageNames.contains(appInfo.packageName)) {
                    TapjoyLog.i(TAG, "MATCH: installed packageName: " + appInfo.packageName);
                    if (matchingPackageNames.length() > 0) {
                        matchingPackageNames += ",";
                    }
                    matchingPackageNames += appInfo.packageName;
                }
            }
        }
        String nodeValue2 = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Success"));
        return nodeValue2 != null && nodeValue2.equals("true");
    }

    private boolean handlePayPerActionResponse(String response) {
        Document document = TapjoyUtil.buildDocument(response);
        if (document != null) {
            String nodeValue = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Success"));
            if (nodeValue != null && nodeValue.equals("true")) {
                TapjoyLog.i(TAG, "Successfully sent completed Pay-Per-Action to Tapjoy server.");
                return true;
            }
            TapjoyLog.e(TAG, "Completed Pay-Per-Action call failed.");
        }
        return false;
    }

    public void release() {
        tapjoyConnectCore = null;
        tapjoyURLConnection = null;
        TapjoyLog.i(TAG, "Releasing core static instance.");
    }

    public static String getAppID() {
        return appID;
    }

    public static String getDeviceID() {
        return deviceID;
    }

    public static String getUserID() {
        return userID;
    }

    public static String getHostURL() {
        return hostURL;
    }

    public static String getRedirectDomain() {
        return redirectDomain;
    }

    public static Map<String, String> getVideoParams() {
        Map<String, String> params = new HashMap<>();
        if (videoEnabled) {
            if (videoIDs.length() > 0) {
                TapjoyUtil.safePut(params, TapjoyConstants.TJC_VIDEO_OFFER_IDS, videoIDs, true);
            }
        } else {
            TapjoyUtil.safePut(params, TapjoyConstants.TJC_HIDE_VIDEOS, String.valueOf(true), true);
        }
        TapjoyLog.i(TAG, "video parameters: " + params);
        return params;
    }

    public static String getCarrierName() {
        return carrierName;
    }

    public String getSerial() {
        String serial = null;
        try {
            Class<?> clazz = Class.forName("android.os.Build");
            Field field = clazz.getDeclaredField("SERIAL");
            if (!field.isAccessible()) {
                field.setAccessible(true);
            }
            serial = field.get(Build.class).toString();
            TapjoyLog.i(TAG, "serial: " + serial);
            return serial;
        } catch (Exception e) {
            TapjoyLog.e(TAG, e.toString());
            return serial;
        }
    }

    public static String getConnectionType() {
        String type = "";
        try {
            ConnectivityManager connectivityManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager != null && connectivityManager.getActiveNetworkInfo() != null) {
                switch (connectivityManager.getActiveNetworkInfo().getType()) {
                    case 1:
                    case 6:
                        type = TapjoyConstants.TJC_CONNECTION_TYPE_WIFI;
                        break;
                    default:
                        type = TapjoyConstants.TJC_CONNECTION_TYPE_MOBILE;
                        break;
                }
                TapjoyLog.i(TAG, "connectivity: " + connectivityManager.getActiveNetworkInfo().getType());
                TapjoyLog.i(TAG, "connection_type: " + type);
            }
        } catch (Exception e) {
            TapjoyLog.e(TAG, "getConnectionType error: " + e.toString());
        }
        return type;
    }

    public static String getConnectionSubType() {
        String subType = "";
        try {
            ConnectivityManager connectivityManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager == null) {
                return "";
            }
            subType = connectivityManager.getActiveNetworkInfo().getSubtypeName();
            TapjoyLog.i(TAG, "connection_sub_type: " + subType);
            return subType;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "getConnectionSubType error: " + e.toString());
            return subType;
        }
    }

    public static Map<String, String> getTimeStampAndVerifierParams() {
        Map<String, String> params = new HashMap<>();
        long time = System.currentTimeMillis() / 1000;
        String verifier = getVerifier(time);
        TapjoyUtil.safePut(params, "timestamp", String.valueOf(time), true);
        TapjoyUtil.safePut(params, TapjoyConstants.TJC_VERIFIER, verifier, true);
        return params;
    }

    protected boolean detectApplication(String name) {
        PackageManager pmanager = context.getPackageManager();
        List<ApplicationInfo> applications = pmanager.getInstalledApplications(0);
        for (ApplicationInfo application : applications) {
            if (application.packageName.startsWith(name)) {
                return true;
            }
        }
        return false;
    }

    protected boolean detectSharingApplication(String name) {
        PackageManager pmanager = context.getPackageManager();
        Intent sendIntent = new Intent("android.intent.action.SEND");
        sendIntent.setType("text/plain");
        List<ResolveInfo> activities = pmanager.queryIntentActivities(sendIntent, 0);
        for (ResolveInfo activity : activities) {
            if (activity.activityInfo.packageName.startsWith(name)) {
                return true;
            }
        }
        return false;
    }

    protected boolean detectCapability(String name, String permission) {
        PackageManager packageManager = context.getPackageManager();
        FeatureInfo[] featuresList = packageManager.getSystemAvailableFeatures();
        for (FeatureInfo feature : featuresList) {
            if (feature.name.matches(name)) {
                return permission == null || packageManager.checkPermission(permission, context.getPackageName()) == 0;
            }
        }
        return false;
    }

    protected boolean detectStore(String name) {
        boolean detected = false;
        PackageManager pmanager = context.getPackageManager();
        Intent sendIntent = new Intent("android.intent.action.VIEW");
        if (name.length() < 1) {
            sendIntent.setData(Uri.parse("market://details"));
            List<ResolveInfo> activities = pmanager.queryIntentActivities(sendIntent, 0);
            if (activities.size() > 0) {
                detected = true;
            }
        } else if (name.equals(TapjoyConnectFlag.STORE_GFAN)) {
            detected = detectApplication("com.mappn.gfan");
        } else if (name.equals(TapjoyConnectFlag.STORE_SKT)) {
            detected = detectApplication("com.skt.skaf.TSCINSTALL");
        }
        if (detected) {
        }
        return detected;
    }

    private static String generateSessionID() {
        String id = null;
        TapjoyLog.i(TAG, "generating sessionID...");
        try {
            id = TapjoyUtil.SHA256((System.currentTimeMillis() / 1000) + appID + deviceID);
            lastTimeStamp = System.currentTimeMillis();
            return id;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "unable to generate session id: " + e.toString());
            return id;
        }
    }

    public static Context getContext() {
        return context;
    }

    private static String getVerifierID() {
        if (deviceID != null && deviceID.length() > 0) {
            return deviceID;
        }
        if (macAddress != null && macAddress.length() > 0) {
            return macAddress;
        }
        if (androidID != null && androidID.length() > 0) {
            return androidID;
        }
        Log.e(TAG, "Error -- no valid device identifier");
        return null;
    }

    private static String getVerifier(long time) {
        try {
            String verifier = TapjoyUtil.SHA256(appID + ":" + getVerifierID() + ":" + time + ":" + secretKey);
            return verifier;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "getVerifier ERROR: " + e.toString());
            return "";
        }
    }

    public static String getAwardPointsVerifier(long time, int amount, String guid) {
        try {
            String verifier = TapjoyUtil.SHA256(appID + ":" + getVerifierID() + ":" + time + ":" + secretKey + ":" + amount + ":" + guid);
            return verifier;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "getAwardPointsVerifier ERROR: " + e.toString());
            return "";
        }
    }

    private static String getPackageNamesVerifier(long time, String packageNames) {
        try {
            String verifier = TapjoyUtil.SHA256(appID + ":" + deviceID + ":" + time + ":" + secretKey + ":" + packageNames);
            return verifier;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "getVerifier ERROR: " + e.toString());
            return "";
        }
    }

    public boolean isInitialized() {
        return this.initialized;
    }

    public static void setPlugin(String name) {
        plugin = name;
    }

    public static void setSDKType(String name) {
        sdkType = name;
    }

    public static void setUserID(String id) {
        userID = id;
        TapjoyLog.i(TAG, "URL parameters: " + getURLParams());
        new Thread(new Runnable() {
            @Override
            public void run() {
                TapjoyLog.i(TapjoyConnectCore.TAG, "setUserID...");
                TapjoyHttpURLResponse response = TapjoyConnectCore.tapjoyURLConnection.getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_USER_ID_URL_PATH, TapjoyConnectCore.getURLParams());
                if (response.response != null) {
                    if (TapjoyConnectCore.handleConnectResponse(response.response)) {
                    }
                    TapjoyLog.i(TapjoyConnectCore.TAG, "setUserID successful...");
                }
            }
        }).start();
    }

    public static void setVideoIDs(String ids) {
        videoIDs = ids;
    }

    public static void setVideoEnabled(boolean enabled) {
        videoEnabled = enabled;
    }

    public void setTapjoyViewNotifier(TapjoyViewNotifier notifier) {
        viewNotifier = notifier;
    }

    public static void viewWillClose(int type) {
        if (viewNotifier != null) {
            viewNotifier.viewWillClose(type);
        }
    }

    public static void viewDidClose(int type) {
        if (viewNotifier != null) {
            viewNotifier.viewDidClose(type);
        }
    }

    public static void viewWillOpen(int type) {
        if (viewNotifier != null) {
            viewNotifier.viewWillOpen(type);
        }
    }

    public static void viewDidOpen(int type) {
        if (viewNotifier != null) {
            viewNotifier.viewDidOpen(type);
        }
    }

    public static void setHostURL(String url) {
        hostURL = url;
    }

    private boolean validatePermissions() {
        ArrayList<String> permissions = new ArrayList<>(Arrays.asList("android.permission.INTERNET", "android.permission.ACCESS_NETWORK_STATE"));
        for (String permission : permissions) {
            if (!isPermissionGranted(permission)) {
                Log.e(TAG, "Missing required permission: " + permission);
                return false;
            }
        }
        return true;
    }

    private boolean isPermissionGranted(String permission) {
        PackageManager packageManager = context.getPackageManager();
        int status = packageManager.checkPermission(permission, context.getPackageName());
        return status == 0;
    }

    public static void saveOfflineLog(String message) {
        String saveMessage = message + "&original_timestamp=" + (System.currentTimeMillis() / 1000);
        SharedPreferences settings = context.getSharedPreferences(TapjoyConstants.PREF_OFFLINE_LOG, 0);
        SharedPreferences.Editor editor = settings.edit();
        editor.putString(Long.toString(System.currentTimeMillis()), saveMessage + "&offline=true");
        editor.commit();
    }

    public static Map<String, ?> getOfflineLogs() {
        SharedPreferences settings = context.getSharedPreferences(TapjoyConstants.PREF_OFFLINE_LOG, 0);
        return settings.getAll();
    }

    public static void removeOfflineLog(String key) {
        SharedPreferences settings = context.getSharedPreferences(TapjoyConstants.PREF_OFFLINE_LOG, 0);
        SharedPreferences.Editor editor = settings.edit();
        editor.remove(key);
        editor.commit();
    }

    public static void sendOfflineLogs() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                TapjoyURLConnection connection = new TapjoyURLConnection();
                Map<String, ?> requests = TapjoyConnectCore.getOfflineLogs();
                for (Map.Entry<String, ?> entry : requests.entrySet()) {
                    TapjoyLog.i(TapjoyConnectCore.TAG, "sending offline log: ");
                    String httpRequest = ((String) entry.getValue()) + "&" + TapjoyUtil.convertURLParams(TapjoyConnectCore.getTimeStampAndVerifierParams(), false);
                    TapjoyHttpURLResponse response = connection.getResponseFromURL(httpRequest, "");
                    if (response != null && response.statusCode == 200) {
                        TapjoyConnectCore.removeOfflineLog(entry.getKey());
                    }
                }
            }
        }).start();
    }

    public void actionComplete(String actionID) {
        TapjoyLog.i(TAG, "actionComplete: " + actionID);
        Map<String, String> actionURLParams = getParamsWithoutAppID();
        TapjoyUtil.safePut(actionURLParams, TapjoyConstants.TJC_APP_ID_NAME, actionID, true);
        actionURLParams.putAll(getTimeStampAndVerifierParams());
        TapjoyLog.i(TAG, "PPA URL parameters: " + actionURLParams);
        new Thread(new PPAThread(actionURLParams)).start();
    }

    public void enablePaidAppWithActionID(String paidAppPayPerActionID) {
        TapjoyLog.i(TAG, "enablePaidAppWithActionID: " + paidAppPayPerActionID);
        paidAppActionID = paidAppPayPerActionID;
        SharedPreferences prefs = context.getSharedPreferences(TapjoyConstants.TJC_PREFERENCE, 0);
        this.elapsed_time = prefs.getLong(TapjoyConstants.PREF_ELAPSED_TIME, 0L);
        TapjoyLog.i(TAG, "paidApp elapsed: " + this.elapsed_time);
        if (this.elapsed_time >= 900000) {
            if (paidAppActionID != null && paidAppActionID.length() > 0) {
                TapjoyLog.i(TAG, "Calling PPA actionComplete...");
                actionComplete(paidAppActionID);
                return;
            }
            return;
        }
        if (this.timer == null) {
            this.timer = new Timer();
            this.timer.schedule(new PaidAppTimerTask(), 10000L, 10000L);
        }
    }

    public class ConnectThread implements Runnable {
        public ConnectThread() {
        }

        @Override
        public void run() {
            TapjoyLog.i(TapjoyConnectCore.TAG, "starting connect call...");
            String connectHostURL = TapjoyConstants.TJC_CONNECT_SERVICE_URL;
            if (TapjoyConnectCore.getHostURL() != TapjoyConstants.TJC_SERVICE_URL) {
                connectHostURL = TapjoyConnectCore.getHostURL();
            }
            TapjoyHttpURLResponse httpResponse = TapjoyConnectCore.tapjoyURLConnection.getResponseFromURL(connectHostURL + TapjoyConstants.TJC_CONNECT_URL_PATH, TapjoyConnectCore.getURLParams());
            if (httpResponse == null || httpResponse.statusCode != 200) {
                if (TapjoyConnectCore.connectNotifier != null) {
                    TapjoyConnectCore.connectNotifier.connectFail();
                    return;
                }
                return;
            }
            if (!TapjoyConnectCore.handleConnectResponse(httpResponse.response)) {
                if (TapjoyConnectCore.connectNotifier != null) {
                    TapjoyConnectCore.connectNotifier.connectFail();
                }
            } else {
                TapjoyLog.i(TapjoyConnectCore.TAG, "Successfully connected to tapjoy site.");
                if (TapjoyConnectCore.connectNotifier != null) {
                    TapjoyConnectCore.connectNotifier.connectSuccess();
                }
            }
            if (TapjoyConnectCore.matchingPackageNames.length() > 0) {
                Map<String, String> params = TapjoyConnectCore.getGenericURLParams();
                TapjoyUtil.safePut(params, TapjoyConstants.TJC_PACKAGE_NAMES, TapjoyConnectCore.matchingPackageNames, true);
                long time = System.currentTimeMillis() / 1000;
                String verifier = TapjoyConnectCore.getPackageNamesVerifier(time, TapjoyConnectCore.matchingPackageNames);
                TapjoyUtil.safePut(params, "timestamp", String.valueOf(time), true);
                TapjoyUtil.safePut(params, TapjoyConstants.TJC_VERIFIER, verifier, true);
                TapjoyHttpURLResponse httpResponse2 = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_SDK_LESS_CONNECT, params);
                if (httpResponse2 != null && httpResponse2.statusCode == 200) {
                    TapjoyLog.i(TapjoyConnectCore.TAG, "Successfully pinged sdkless api.");
                }
            }
        }
    }

    public class PPAThread implements Runnable {
        private Map<String, String> params;

        public PPAThread(Map<String, String> urlParams) {
            this.params = urlParams;
        }

        @Override
        public void run() {
            TapjoyHttpURLResponse response = TapjoyConnectCore.tapjoyURLConnection.getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_CONNECT_URL_PATH, this.params);
            if (response.response != null) {
                TapjoyConnectCore.this.handlePayPerActionResponse(response.response);
            }
        }
    }

    public void setCurrencyMultiplier(float multiplier) {
        TapjoyLog.i(TAG, "setVirtualCurrencyMultiplier: " + multiplier);
        currencyMultiplier = multiplier;
    }

    public float getCurrencyMultiplier() {
        return currencyMultiplier;
    }

    public static String getFlagValue(String key) {
        String flag = "";
        if (connectFlags != null) {
            String flag2 = connectFlags.get(key);
            flag = flag2;
        }
        if (flag == null) {
            return "";
        }
        return flag;
    }

    public static String getSecretKey() {
        return secretKey;
    }

    public static String getSha2DeviceID() {
        return sha2DeviceID;
    }

    public static String getAndroidID() {
        return androidID;
    }

    public static String getSha1MacAddress() {
        try {
            String sha1MacAddress = TapjoyUtil.SHA1(macAddress);
            return sha1MacAddress;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Error generating sha1 of macAddress: " + e.toString());
            return null;
        }
    }

    public static String getMacAddress() {
        return macAddress;
    }
}
