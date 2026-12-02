package com.chartboost.sdk.impl;

import android.content.Context;
import android.view.KeyEvent;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.RelativeLayout;
import java.net.URI;
import java.net.URLDecoder;
import org.json.JSONObject;
import org.json.JSONTokener;

public class v extends com.chartboost.sdk.b {
    private String h;

    // static with an explicit outer field d (renamed this$0)
    public static class a extends com.chartboost.sdk.b$b {
        public WebView c;
        final v d;

        public a(v vVar, Context context, String str) {
            super(vVar, context);
            this.d = vVar;
            setFocusable(false);
            this.c = new b(vVar, context);
            this.c.setWebViewClient(new c(vVar, vVar));
            addView(this.c);
            this.c.loadDataWithBaseURL("file:///android_asset/", str, "text/html", "utf-8", null);
        }

        @Override
        protected void a(int i, int i2) {
        }
    }

    public v(com.chartboost.sdk.impl.a aVar) {
        super(aVar);
        this.h = null;
    }

    @Override
    protected com.chartboost.sdk.b$b a(Context context) {
        return new a(this, context, this.h);
    }

    @Override
    public void a(JSONObject jSONObject) {
        String strOptString = jSONObject.optString("html");
        if (strOptString != null) {
            this.h = strOptString;
            a();
        }
    }

    private static class b extends WebView {
        final v a;

        public b(v vVar, Context context) {
            super(context);
            this.a = vVar;
            setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
            setBackgroundColor(0);
            getSettings().setJavaScriptEnabled(true);
        }

        @Override
        public boolean onKeyDown(int keyCode, KeyEvent event) {
            if ((keyCode == 4 || keyCode == 3) && this.a.a != null) {
                this.a.a.a();
            }
            return super.onKeyDown(keyCode, event);
        }
    }

    private static class c extends WebViewClient {
        final v a;
        private v b;

        public c(v vVar, v vVar2) {
            this.a = vVar;
            this.b = vVar2;
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            super.onPageFinished(view, url);
            if (this.b == null || this.b.c == null) {
                return;
            }
            this.b.c.a();
        }

        @Override
        public void onReceivedError(WebView view, int errorCode, String description, String failingUrl) {
            if (this.b.d != null) {
                this.b.d.a();
            }
        }

        @Override
        public boolean shouldOverrideUrlLoading(WebView webView, String url) {
            Exception e;
            String strDecode;
            JSONObject jSONObject = null;
            try {
                if (new URI(url).getScheme().equals("chartboost")) {
                    String[] strArrSplit = url.split("/");
                    Integer numValueOf = Integer.valueOf(strArrSplit.length);
                    if (numValueOf.intValue() < 3) {
                        if (this.b.a == null) {
                            return false;
                        }
                        this.b.a.a();
                        return false;
                    }
                    String str = strArrSplit[2];
                    if (str.equals("close")) {
                        if (this.b.a != null) {
                            this.b.a.a();
                        }
                    } else if (str.equals("link")) {
                        if (numValueOf.intValue() < 4) {
                            if (this.b.a == null) {
                                return false;
                            }
                            this.b.a.a();
                            return false;
                        }
                        try {
                            strDecode = URLDecoder.decode(strArrSplit[3], "UTF-8");
                            try {
                                jSONObject = numValueOf.intValue() < 4 ? new JSONObject(new JSONTokener(URLDecoder.decode(strArrSplit[4], "UTF-8"))) : null;
                            } catch (Exception e2) {
                                e = e2;
                                e.printStackTrace();
                            }
                        } catch (Exception e3) {
                            e = e3;
                            strDecode = null;
                        }
                        if (this.b.b != null) {
                            this.b.b.a(strDecode, jSONObject);
                        }
                    }
                }
                return true;
            } catch (Exception e4) {
                if (this.b.a == null) {
                    return false;
                }
                this.b.a.a();
                return false;
            }
        }
    }
}
