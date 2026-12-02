package com.tapjoy;

import android.content.Context;
import android.content.Intent;
import android.util.Log;
import java.util.HashMap;
import java.util.Map;
import java.util.UUID;

public class TJEvent {
    private static final String TAG = "TJEvent";
    private boolean autoShowContent;
    private TJEventCallback callback;
    private boolean contentAvailable;
    private boolean contentShown;
    private Context context;
    private TJEventData eventData;
    private Map<String, String> eventParams;
    private Map<String, String> urlParams;

    public TJEvent(Context c, String eventName, TJEventCallback cb) {
        this(c, eventName, null, cb);
    }

    public TJEvent(Context c, String eventName, String value, TJEventCallback cb) {
        this.contentShown = false;
        this.contentAvailable = false;
        this.autoShowContent = true;
        this.context = c;
        this.callback = cb;
        this.eventData = new TJEventData();
        this.eventData.name = eventName;
        this.eventData.value = value;
        this.eventData.guid = UUID.randomUUID().toString();
        while (TJEventManager.get(this.eventData.guid) != null) {
            this.eventData.guid = UUID.randomUUID().toString();
        }
        TJEventManager.put(this.eventData.guid, this);
    }

    public TJEventCallback getCallback() {
        return this.callback;
    }

    public void enableAutoPresent(boolean autoPresent) {
        this.autoShowContent = autoPresent;
    }

    public String getGUID() {
        return this.eventData.guid;
    }

    public String getName() {
        return this.eventData.name;
    }

    public void send() {
        this.contentShown = false;
        if (this.callback == null) {
            Log.e(TAG, "TJEventSendCallback is null");
        }
        if (TapjoyConnectCore.getInstance() == null || !TapjoyConnectCore.getInstance().isInitialized()) {
            Log.e(TAG, "ERROR -- SDK not initialized -- requestTapjoyConnect must be called first");
            if (this.callback != null) {
                this.callback.sendEventFail(this, new TJError(0, "SDK not initialized -- requestTapjoyConnect must be called first"));
                return;
            }
            return;
        }
        if (this.context == null) {
            if (this.callback != null) {
                this.callback.sendEventFail(this, new TJError(0, "Context is null -- TJEvent requires a valid Context."));
                return;
            }
            return;
        }
        if (this.eventData.name == null || this.eventData.name.length() == 0) {
            if (this.callback != null) {
                this.callback.sendEventFail(this, new TJError(0, "Invalid eventName -- TJEvent requires a valid eventName."));
                return;
            }
            return;
        }
        this.urlParams = TapjoyConnectCore.getGenericURLParams();
        if (this.eventParams == null) {
            this.eventParams = new HashMap();
        }
        TapjoyUtil.safePut(this.eventParams, "event_name", this.eventData.name, true);
        TapjoyUtil.safePut(this.eventParams, TJAdUnitConstants.PARAM_EVENT_VALUE, this.eventData.value, true);
        this.urlParams.putAll(this.eventParams);
        this.urlParams.putAll(TapjoyConnectCore.getTimeStampAndVerifierParams());
        this.eventData.url = TJAdUnitConstants.SERVICE_HOST_URL;
        this.eventData.baseURL = TJAdUnitConstants.SERVICE_HOST_URL.substring(0, TJAdUnitConstants.SERVICE_HOST_URL.indexOf(47, TJAdUnitConstants.SERVICE_HOST_URL.indexOf("//") + "//".length() + 1));
        new Thread() {
            @Override
            public void run() {
                TapjoyURLConnection tapjoyConnection = new TapjoyURLConnection();
                TapjoyHttpURLResponse result = tapjoyConnection.getResponseFromURL(TJEvent.this.eventData.url, TJEvent.this.urlParams);
                TJEvent.this.eventData.httpStatusCode = result.statusCode;
                TJEvent.this.eventData.httpResponse = result.response;
                if (result != null && TJEvent.this.callback != null) {
                    switch (result.statusCode) {
                        case 0:
                            TJEvent.this.callback.sendEventFail(TJEvent.this, new TJError(result.statusCode, result.response));
                            TJEvent.this.urlParams.remove("timestamp");
                            TJEvent.this.urlParams.remove(TapjoyConstants.TJC_VERIFIER);
                            TapjoyConnectCore.saveOfflineLog(TJEvent.this.eventData.url + TapjoyUtil.convertURLParams((Map<String, String>) TJEvent.this.urlParams, false));
                            break;
                        case 200:
                            TJEvent.this.contentAvailable = true;
                            TJEvent.this.callback.sendEventCompleted(TJEvent.this, TJEvent.this.contentAvailable);
                            if (TJEvent.this.autoShowContent) {
                                TJEvent.this.showContent();
                            }
                            break;
                        default:
                            TJEvent.this.callback.sendEventCompleted(TJEvent.this, TJEvent.this.contentAvailable);
                            break;
                    }
                }
            }
        }.start();
    }

    public void setParameters(Map<String, String> parameters) {
        this.eventParams = parameters;
    }

    public void showContent() {
        Intent intent;
        if (!this.contentAvailable) {
            Log.e(TAG, "cannot show content for non-200 send event");
            return;
        }
        if (this.callback == null) {
            Log.e(TAG, "TJEventShowCallback cb is null");
            return;
        }
        if (this.contentShown) {
            Log.e(TAG, "Content has already been shown for event " + this.eventData.name);
            return;
        }
        if (this.eventData.name.equals(TJAdUnitConstants.LEGACY_EVENT_NAME_FEATURED_AD)) {
            if (this.eventParams.containsKey(TapjoyConstants.FEATURED_APP_LEGACY)) {
                intent = new Intent(this.context, TapjoyFeaturedAppWebView.class);
            } else {
                intent = new Intent(this.context, TapjoyFullScreenAdWebView.class);
            }
            intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
        } else if (this.eventData.name.equals(TJAdUnitConstants.LEGACY_EVENT_NAME_DAILY_REWARD_AD)) {
            intent = new Intent(this.context, TapjoyDailyRewardAdWebView.class);
            intent.putExtra(TJAdUnitConstants.EXTRA_LEGACY_VIEW, true);
        } else {
            intent = new Intent(this.context, TJAdUnitView.class);
        }
        this.contentShown = true;
        intent.putExtra(TJAdUnitConstants.EXTRA_VIEW_TYPE, 1);
        intent.putExtra(TJAdUnitConstants.EXTRA_TJEVENT, this.eventData);
        intent.setFlags(268435456);
        this.context.startActivity(intent);
    }
}
