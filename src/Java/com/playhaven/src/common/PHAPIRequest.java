package com.playhaven.src.common;

import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;
import com.playhaven.src.publishersdk.content.PHContentView;
import com.playhaven.src.utils.PHStringUtil;
import java.io.IOException;
import java.io.UnsupportedEncodingException;
import java.lang.ref.WeakReference;
import java.nio.ByteBuffer;
import java.security.NoSuchAlgorithmException;
import java.util.HashMap;
import java.util.Hashtable;
import java.util.Locale;
import org.json.JSONException;
import org.json.JSONObject;

public class PHAPIRequest implements PHAsyncRequest.Delegate {
    public static final String API_CACHE_SUBDIR = "apicache";
    private static WeakReference<SharedPreferences> preferences;
    private final String SESSION_PREFERENCES;
    private Hashtable<String, String> additionalParams;
    private PHAsyncRequest conn;
    public Delegate delegate;
    protected String fullUrl;
    private int requestTag;
    private HashMap<String, String> signedParams;
    private String urlPath;
    public static final Integer PRECACHE_FILE_KEY_INDEX = 0;
    public static final Integer APP_CACHE_VERSION = 100;

    public interface Delegate {
        void requestFailed(PHAPIRequest pHAPIRequest, Exception exc);

        void requestSucceeded(PHAPIRequest pHAPIRequest, JSONObject jSONObject);
    }

    public PHAPIRequest(Context context) {
        this.SESSION_PREFERENCES = "com_playhaven_sdk_session";
        if (context != null) {
            synchronized (PHAPIRequest.class) {
                PHConfig.cacheDeviceInfo(context);
                preferences = new WeakReference<>(context.getSharedPreferences("com_playhaven_sdk_session", 2));
            }
        }
        if (PHConfig.token == null || PHConfig.secret == null || PHConfig.token.length() == 0 || PHConfig.secret.length() == 0) {
            throw new IllegalArgumentException("You must set your token and secret from the Playhaven dashboard");
        }
    }

    public PHAPIRequest(Context context, Delegate delegate) {
        this(context);
        this.delegate = delegate;
    }

    public String baseURL() {
        return this.urlPath;
    }

    public void cancel() {
        PHStringUtil.log(toString() + " canceled!");
        finish();
    }

    public String createAPIURL(String str) {
        return PHConfig.api + str;
    }

    protected void finish() {
        this.conn.cancel(true);
    }

    public Hashtable<String, String> getAdditionalParams() {
        return this.additionalParams;
    }

    public PHAsyncRequest getConnection() {
        return this.conn;
    }

    public Hashtable<String, String> getPostParams() {
        return null;
    }

    public int getRequestTag() {
        return this.requestTag;
    }

    public PHAsyncRequest.RequestType getRequestType() {
        return PHAsyncRequest.RequestType.Get;
    }

    public HashMap<String, String> getSignedParams() throws NoSuchAlgorithmException, UnsupportedEncodingException {
        if (this.signedParams == null) {
            String str = PHConfig.device_id != null ? PHConfig.device_id : "null";
            String strValueOf = String.valueOf(PHConfig.device_size);
            String strBase64Digest = PHStringUtil.base64Digest(PHStringUtil.generateUUID());
            if (PHConfig.token == null || PHConfig.secret == null) {
                throw new UnsupportedOperationException("You must set both the token and secret from the Playhaven Dashboard!");
            }
            Object[] objArr = new Object[4];
            objArr[0] = PHConfig.token;
            objArr[1] = str != null ? str : PHContentView.BROADCAST_EVENT;
            objArr[2] = strBase64Digest != null ? strBase64Digest : PHContentView.BROADCAST_EVENT;
            objArr[3] = PHConfig.secret;
            String strHexDigest = PHStringUtil.hexDigest(String.format("%s:%s:%s:%s", objArr));
            String str2 = PHConfig.app_package;
            String str3 = PHConfig.app_version;
            String str4 = PHConfig.device_model;
            String str5 = String.format("%s %s", PHConfig.os_name, Integer.valueOf(PHConfig.os_version));
            String str6 = PHConfig.sdk_version;
            String strValueOf2 = String.valueOf(PHConfig.screen_size.width());
            String strValueOf3 = String.valueOf(PHConfig.screen_size.height());
            String strValueOf4 = String.valueOf(PHConfig.screen_density_type);
            String strValueOf5 = PHConfig.connection == PHConfig.ConnectionType.NO_PERMISSION ? null : String.valueOf(PHConfig.connection.ordinal());
            Hashtable<String, String> additionalParams = getAdditionalParams();
            HashMap<String, String> map = additionalParams != null ? new HashMap<>(additionalParams) : new HashMap<>();
            this.signedParams = new HashMap<>();
            this.signedParams.put("device", str);
            this.signedParams.put("token", PHConfig.token);
            this.signedParams.put("signature", strHexDigest);
            this.signedParams.put("nonce", strBase64Digest);
            this.signedParams.put("app", str2);
            this.signedParams.put("app_version", str3);
            this.signedParams.put("hardware", str4);
            this.signedParams.put("os", str5);
            this.signedParams.put("idiom", strValueOf);
            this.signedParams.put("width", strValueOf2);
            this.signedParams.put("height", strValueOf3);
            this.signedParams.put("sdk_version", str6);
            this.signedParams.put("sdk_platform", "android");
            this.signedParams.put("orientation", "0");
            this.signedParams.put("dpi", strValueOf4);
            this.signedParams.put("languages", Locale.getDefault().getLanguage());
            if (strValueOf5 != null) {
                this.signedParams.put("connection", strValueOf5);
            }
            map.putAll(this.signedParams);
            this.signedParams = map;
        }
        return this.signedParams;
    }

    public String getURL() throws NoSuchAlgorithmException, UnsupportedEncodingException {
        if (this.fullUrl == null) {
            this.fullUrl = String.format("%s?%s", baseURL(), signedParamsStr());
        }
        return this.fullUrl;
    }

    public void handleRequestSuccess(JSONObject jSONObject) {
        if (this.delegate == null) {
            return;
        }
        if (jSONObject != null) {
            this.delegate.requestSucceeded(this, jSONObject);
        } else {
            requestFailed(new JSONException("Couldn't parse json"));
        }
    }

    public void processRequestResponse(JSONObject jSONObject) {
        String strOptString = jSONObject.optString("error");
        JSONObject jSONObjectOptJSONObject = jSONObject.optJSONObject("errobj");
        if ((!JSONObject.NULL.equals(jSONObjectOptJSONObject) && jSONObjectOptJSONObject.length() > 0) || (!jSONObject.isNull("error") && strOptString.length() > 0)) {
            requestFailed(new Exception("Request failed with error: " + strOptString));
            return;
        }
        JSONObject jSONObjectOptJSONObject2 = jSONObject.optJSONObject("response");
        if (JSONObject.NULL.equals(jSONObjectOptJSONObject2) || jSONObjectOptJSONObject2.equals(PHContentView.BROADCAST_EVENT) || jSONObjectOptJSONObject2.equals("undefined") || jSONObjectOptJSONObject2.length() == 0) {
            jSONObjectOptJSONObject2 = new JSONObject();
        }
        handleRequestSuccess(jSONObjectOptJSONObject2);
    }

    @Override
    public void requestFailed(Exception exc) {
        if (this.delegate != null) {
            this.delegate.requestFailed(this, exc);
        }
    }

    @Override
    public void requestFinished(ByteBuffer byteBuffer, int i) {
        PHStringUtil.log("Received response code: " + i);
        if (i != 200) {
            requestFailed(new IOException("Request failed with code: " + i));
            return;
        }
        if (byteBuffer == null || byteBuffer.array() == null) {
            return;
        }
        try {
            String str = new String(byteBuffer.array(), "UTF8");
            PHStringUtil.log("Unparsed JSON: " + str);
            processRequestResponse(new JSONObject(str));
        } catch (UnsupportedEncodingException e) {
            PHCrashReport.reportCrash(e, "PHAPIRequest - requestFinished", PHCrashReport.Urgency.low);
        } catch (JSONException e2) {
            requestFailed(new JSONException("Could not parse JSON: " + e2.getMessage()));
        } catch (Exception e3) {
            PHCrashReport.reportCrash(e3, "PHAPIRequest - requestFinished", PHCrashReport.Urgency.critical);
        }
    }

    public void send() {
        this.conn = new PHAsyncRequest(this);
        if (PHConfig.username != null && PHConfig.password != null) {
            this.conn.setUsername(PHConfig.username);
            this.conn.setPassword(PHConfig.password);
        }
        this.conn.request_type = getRequestType();
        send(this.conn);
    }

    public void send(PHAsyncRequest pHAsyncRequest) {
        try {
            this.conn = pHAsyncRequest;
            if (this.conn.request_type == PHAsyncRequest.RequestType.Post) {
                this.conn.addPostParams(getPostParams());
            }
            PHStringUtil.log("Sending PHAPIRequest of type: " + getRequestType().toString());
            PHStringUtil.log("PHAPIRequest URL: " + getURL());
            this.conn.execute(Uri.parse(getURL()));
        } catch (Exception e) {
            PHCrashReport.reportCrash(e, "PHAPIRequest - send()", PHCrashReport.Urgency.critical);
        }
    }

    public void setAdditionalParameters(Hashtable<String, String> hashtable) {
        this.additionalParams = hashtable;
    }

    public void setBaseURL(String str) {
        this.urlPath = str;
    }

    public void setDelegate(Delegate delegate) {
        this.delegate = delegate;
    }

    public void setRequestTag(int i) {
        this.requestTag = i;
    }

    public String signedParamsStr() throws NoSuchAlgorithmException, UnsupportedEncodingException {
        return PHStringUtil.createQuery(getSignedParams());
    }
}
