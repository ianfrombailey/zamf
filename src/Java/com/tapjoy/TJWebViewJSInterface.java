package com.tapjoy;

import android.os.AsyncTask;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import java.util.ArrayList;
import java.util.Collection;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONObject;

public class TJWebViewJSInterface {
    private static final String TAG = "TJWebViewJSInterface";
    TJWebViewJSInterfaceNotifier notifier;
    WebView webView;

    public TJWebViewJSInterface(WebView w, TJWebViewJSInterfaceNotifier n) {
        this.webView = w;
        this.notifier = n;
    }

    @JavascriptInterface
    public void dispatchMethod(String params) {
        TapjoyLog.i(TAG, "dispatchMethod params: " + params);
        try {
            JSONObject json = new JSONObject(params);
            JSONObject data = json.getJSONObject("data");
            String method = data.getString(TJAdUnitConstants.String.METHOD);
            TapjoyLog.i(TAG, "method: " + method);
            if (this.notifier != null) {
                this.notifier.dispatchMethod(method, json);
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public void callback(ArrayList<?> result, String methodName, String callbackID) {
        try {
            JSONArray arguments = new JSONArray((Collection) result);
            callbackToJavaScript(arguments, methodName, callbackID);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public void callback(Map<?, ?> result, String methodName, String callbackID) {
        try {
            JSONArray arguments = new JSONArray();
            JSONObject resultData = new JSONObject(result);
            arguments.put(resultData);
            callbackToJavaScript(arguments, methodName, callbackID);
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Exception in callback to JS: " + e.toString());
            e.printStackTrace();
        }
    }

    public void callbackToJavaScript(Object arguments, String methodName, String callbackID) {
        try {
            JSONObject data = new JSONObject();
            data.put(TJAdUnitConstants.String.ARGUMENTS, arguments);
            if (methodName != null && methodName.length() > 0) {
                data.put(TJAdUnitConstants.String.METHOD, methodName);
            }
            JSONObject message = new JSONObject();
            if (callbackID != null && callbackID.length() > 0) {
                message.put(TJAdUnitConstants.String.CALLBACK_ID, callbackID);
            }
            message.put("data", data);
            String js = "javascript:AndroidWebViewJavascriptBridge._handleMessageFromAndroid('" + message + "');";
            new LoadJSTask(this.webView).execute(js);
            TapjoyLog.i(TAG, "sendToJS: " + js);
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Exception in callback to JS: " + e.toString());
            e.printStackTrace();
        }
    }

    private class LoadJSTask extends AsyncTask<String, Void, String> {
        WebView webView;

        public LoadJSTask(WebView w) {
            this.webView = w;
        }

        @Override
        protected String doInBackground(String... params) {
            return params[0];
        }

        @Override
        protected void onPostExecute(String result) {
            if (this.webView != null) {
                this.webView.loadUrl(result);
            }
        }
    }
}
