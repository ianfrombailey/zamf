package com.glu.plugins.ajavatools;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.view.KeyEvent;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import com.glu.plugins.anotificationsmanager.ANotificationManager;

public class AJTInternet {
    private static String WEBVIEW_GO;
    private static String WEBVIEW_URL;

    public static void LoadWebView(String url, String gameObject) {
        AJavaTools.Log("LoadWebView( " + url + ", " + gameObject + " )");
        WEBVIEW_URL = url;
        WEBVIEW_GO = gameObject;
        AJavaTools.getPlatformEnvironment().getCurrentActivity().startActivity(new Intent(AJavaTools.getPlatformEnvironment().getCurrentActivity(), WebActivity.class));
    }

    public static class WebActivity extends Activity {
        private static WebView webview;

        @Override
        protected void onCreate(Bundle savedInstanceState) {
            super.onCreate(savedInstanceState);
            webview = new WebView(this);
            WebSettings webSettings = webview.getSettings();
            webSettings.setJavaScriptEnabled(true);
            webSettings.setPluginsEnabled(true);
            webSettings.setAllowFileAccess(true);
            webview.setBackgroundColor(0);
            webview.setWebChromeClient(new WebChromeClient());
            webview.setWebViewClient(new WebViewClient() {
                @Override
                public boolean shouldOverrideUrlLoading(WebView view, String url) {
                    if (url.startsWith("market://") || url.startsWith("amzn://")) {
                        Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url));
                        AJavaTools.getPlatformEnvironment().getCurrentActivity().startActivity(intent);
                        return true;
                    }
                    if (url.startsWith("unity://")) {
                        if (AJTInternet.WEBVIEW_GO != null && !AJTInternet.WEBVIEW_GO.equals("")) {
                            AJavaTools.getCallbacks().onWebViewEvent(url.substring(url.indexOf("://") + 3));
                        }
                        WebActivity.this.finish();
                        return true;
                    }
                    return false;
                }
            });
            setContentView(webview);
            webview.loadUrl(AJTInternet.WEBVIEW_URL);
        }

        @Override
        public void onPause() {
            super.onPause();
            try {
                Class.forName("android.webkit.WebView").getMethod("onPause", (Class[]) null).invoke(webview, (Object[]) null);
            } catch (Exception e) {
                if (AJavaTools.DEBUG) {
                    e.printStackTrace();
                }
            }
        }

        @Override
        public void onResume() {
            super.onPause();
            try {
                Class.forName("android.webkit.WebView").getMethod("onResume", (Class[]) null).invoke(webview, (Object[]) null);
            } catch (Exception e) {
                if (AJavaTools.DEBUG) {
                    e.printStackTrace();
                }
            }
        }

        @Override
        public boolean onKeyDown(int keyCode, KeyEvent event) {
            if (event.getAction() == 0) {
                switch (keyCode) {
                    case 4:
                        if (!webview.canGoBack()) {
                            if (AJTInternet.WEBVIEW_GO != null && !AJTInternet.WEBVIEW_GO.equals("")) {
                                AJavaTools.getCallbacks().onWebViewEvent("back");
                            }
                            finish();
                        } else {
                            webview.goBack();
                        }
                        return true;
                }
            }
            return super.onKeyDown(keyCode, event);
        }
    }

    public static String getGameURL() {
        if (AJTUtil.GetProperty(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE).equals("google")) {
            return "market://details?id=" + AJTGameInfo.GetPackageName();
        }
        if (AJTUtil.GetProperty(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE).equals("amazon")) {
            return "amzn://apps/android?p=" + AJTGameInfo.GetPackageName();
        }
        return "http://m.glu.com";
    }

    public static String getMoreGamesURL() {
        if (AJTUtil.GetProperty(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE).equals("google")) {
            return "market://search?q=pub:%22Glu%20Mobile%22";
        }
        if (AJTUtil.GetProperty(ANotificationManager.SHAREDPREF_KEY_BUILD_TYPE).equals("amazon")) {
            return "amzn://apps/android?p=" + AJTGameInfo.GetPackageName() + "&showAll=1";
        }
        return "http://m.glu.com";
    }
}
