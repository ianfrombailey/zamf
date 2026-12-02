package com.tapjoy;

import android.content.Context;
import java.util.HashMap;
import java.util.Map;

public class TapjoyEvent {
    public static final int EVENT_TYPE_IAP = 1;
    public static final int EVENT_TYPE_SHUTDOWN = 2;
    private static final String TAG = "Event";
    private static TapjoyURLConnection tapjoyURLConnection = null;
    private Context context;

    public TapjoyEvent(Context ctx) {
        this.context = ctx;
        tapjoyURLConnection = new TapjoyURLConnection();
    }

    public void sendShutDownEvent() {
        sendEvent(2, null);
    }

    public void sendIAPEvent(String name, float price, int quantity, String currencyCode) {
        Map<String, String> params = new HashMap<>();
        TapjoyUtil.safePut(params, createEventParameter(TapjoyConstants.TJC_EVENT_IAP_NAME), name, true);
        TapjoyUtil.safePut(params, createEventParameter(TapjoyConstants.TJC_EVENT_IAP_PRICE), String.valueOf(price), true);
        TapjoyUtil.safePut(params, createEventParameter("quantity"), String.valueOf(quantity), true);
        TapjoyUtil.safePut(params, createEventParameter(TapjoyConstants.TJC_EVENT_IAP_CURRENCY_ID), currencyCode, true);
        sendEvent(1, params);
    }

    public String createEventParameter(String parameter) {
        return "ue[" + parameter + "]";
    }

    public void sendEvent(int type, Map<String, String> eventData) {
        TapjoyLog.i(TAG, "sendEvent type: " + type);
        Map<String, String> eventURLParams = TapjoyConnectCore.getGenericURLParams();
        TapjoyUtil.safePut(eventURLParams, TapjoyConstants.TJC_EVENT_TYPE_ID, String.valueOf(type), true);
        if (eventData != null) {
            eventURLParams.putAll(eventData);
        }
        new Thread(new EventThread(eventURLParams)).start();
    }

    public class EventThread implements Runnable {
        private Map<String, String> params;

        public EventThread(Map<String, String> urlParams) {
            this.params = urlParams;
        }

        @Override
        public void run() {
            String url = TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_EVENT_URL_PATH;
            TapjoyHttpURLResponse httpResponse = TapjoyEvent.tapjoyURLConnection.getResponseFromURL(url, this.params, 1);
            if (httpResponse != null) {
                switch (httpResponse.statusCode) {
                    case 0:
                        TapjoyLog.e(TapjoyEvent.TAG, "Event network error: " + httpResponse.statusCode);
                        TapjoyConnectCore.saveOfflineLog(url + "?" + this.params);
                        break;
                    case 200:
                        TapjoyLog.i(TapjoyEvent.TAG, "Successfully sent Tapjoy event");
                        break;
                    case 400 /* 400 */:
                        TapjoyLog.e(TapjoyEvent.TAG, "Error sending event: " + httpResponse.response);
                        break;
                    default:
                        TapjoyLog.e(TapjoyEvent.TAG, "Unknown error: " + httpResponse.statusCode);
                        break;
                }
                return;
            }
            TapjoyLog.e(TapjoyEvent.TAG, "Server/network error");
        }
    }
}
