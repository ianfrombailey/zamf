package com.sessionm.core;

import android.content.Context;
import java.io.File;
import java.util.Properties;

public class Config {
    public static final String ADS_URL = "ads.server.url";
    public static final String ADS_URL_DEV = "ads.server.url.dev";
    public static final String ADS_URL_STAGING = "ads.server.url.staging";
    public static final String API_VERSION = "api.version";
    public static final String APP_CACHE_PATH = "app.cache.path";
    public static final String COLLECT_LOCATION_KEY = "com.sessionm.location.collect";
    public static final String INSTALL_TRACKING_FILE = "com.sessionm.install";
    public static final String INSTALL_TRACKING_KEY = "com.sessionm.install.key";
    public static final String KEY_SESSIONM_UUID = "uuid";
    public static final String LOCATION_FILE = "com.sessionm.location";
    public static final String PORTAL_SERVER_URL = "portal.server.url";
    public static final String PORTAL_SERVER_URL_DEV = "portal.server.url.dev";
    public static final String PORTAL_SERVER_URL_PRODUCTION = "portal.server.url.production";
    public static final String PORTAL_SERVER_URL_STAGING = "portal.server.url.staging";
    public static final String SDK_VERSION = "sdk.version";
    public static final String SERVER_URL = "api.server.url";
    public static final String SERVER_URL_DEV = "api.server.url.dev";
    public static final String SERVER_URL_PRODUCTION = "api.server.url.production";
    public static final String SERVER_URL_STAGING = "api.server.url.staging";
    public static final String SESSION_START_KEY = "com.sessionm.session.stats.start";
    public static final String SESSION_STAT_FILE = "com.sessionm.session.stats";
    public static final String UUID_FILE = "deviceIDFile";
    private static final Config instance = new Config();
    private final Properties props = new Properties();
    private ServerType serverType = ServerType.PRODUCTION;

    public enum ServerType {
        PRODUCTION,
        STAGING,
        DEVELOPMENT,
        CUSTOM
    }

    public static Config getInstance() {
        return instance;
    }

    private Config() {
        this.props.put("sdk.version", "1.5.0");
        this.props.put("api.server.url", "https://api.sessionm.com");
        this.props.put("api.server.url.dev", "https://api.tb.sessionm.com");
        this.props.put("api.server.url.staging", "http://m.s.sessionm.com");
        this.props.put("api.server.url.production", "https://api.sessionm.com");
        this.props.put("portal.server.url", "https://portal.sessionm.com");
        this.props.put("portal.server.url.dev", "https://portal.tb.sessionm.com");
        this.props.put("portal.server.url.staging", "http://m.s.sessionm.com");
        this.props.put("portal.server.url.production", "https://portal.sessionm.com");
        this.props.put("ads.server.url", "https://ads.sessionm.com");
        this.props.put("ads.server.url.staging", "http://m.s.sessionm.com");
        this.props.put("ads.server.url.dev", "https://ads.tb.sessionm.com");
        this.props.put("api.version", "6");
    }

    public String getValue(String str) {
        if (str == null || str.length() == 0) {
            return null;
        }
        return this.props.getProperty(str);
    }

    public ServerType getServerType() {
        return this.serverType;
    }

    public void setServerType(ServerType serverType, String... strArr) {
        this.serverType = serverType;
        String value = "";
        String value2 = "";
        String value3 = "";
        if (this.serverType == ServerType.DEVELOPMENT) {
            value = getValue("api.server.url.dev");
            value2 = getValue("portal.server.url.dev");
            value3 = getValue("ads.server.url.dev");
        } else if (this.serverType == ServerType.STAGING) {
            value = getValue("api.server.url.staging");
            value2 = getValue("portal.server.url.staging");
            value3 = getValue("ads.server.url.staging");
        } else if (this.serverType == ServerType.PRODUCTION) {
            value = getValue("api.server.url.production");
            value2 = getValue("portal.server.url.production");
            value3 = getValue("ads.server.url");
        } else if (this.serverType == ServerType.CUSTOM) {
            if (strArr != null && strArr.length != 0) {
                value3 = strArr[0];
                value2 = value3;
                value = value3;
            } else {
                return;
            }
        }
        if (value != null && value.length() != 0) {
            this.props.setProperty("api.server.url", value);
            this.props.setProperty("portal.server.url", value2);
            this.props.setProperty("ads.server.url", value3);
        }
    }

    public String getServerURL() {
        return getValue("api.server.url");
    }

    public String getAdsUrl() {
        return getValue("ads.server.url");
    }

    public String getPortalUrl() {
        return getValue("portal.server.url");
    }

    public String getRequestCachePath(Context context) {
        return new File(context.getCacheDir(), "sessionmrequestcache").getPath();
    }

    public String getWebCachePath(Context context) {
        return new File(context.getCacheDir(), "sessionmwebcache").getPath();
    }

    public String getGeoDbPath(Context context) {
        return new File(context.getFilesDir(), "sessionmgeodb").getPath();
    }

    public String getWebDbPath(Context context) {
        return new File(context.getFilesDir(), "sessionmwebdb").getPath();
    }
}
