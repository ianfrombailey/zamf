package com.jirbo.adcolony;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.net.Uri;
import android.os.Bundle;
import android.view.View;
import android.webkit.WebChromeClient;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;

public class AdColonyBrowser extends Activity {
    static String url;
    FrameLayout layout;
    boolean page_loaded = false;
    WebView web_view;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(1);
        getWindow().setFlags(1024, 1024);
        getWindow().requestFeature(2);
        setVolumeControlStream(3);
        this.web_view = new WebView(this);
        this.web_view.getSettings().setJavaScriptEnabled(true);
        this.web_view.getSettings().setBuiltInZoomControls(true);
        final Activity activity = this;
        this.web_view.setWebChromeClient(new WebChromeClient() {
            @Override
            public void onProgressChanged(WebView view, int progress) {
                activity.setProgress(progress * 1000);
            }
        });
        this.web_view.setWebViewClient(new WebViewClient() {
            @Override
            public void onReceivedError(WebView view, int errorCode, String description, String failing_url) {
                AdColony.logError("Error viewing URL: " + description);
                activity.finish();
            }

            @Override
            public void onPageFinished(WebView view, String url2) {
                AdColonyBrowser.this.page_loaded = true;
            }

            @Override
            public boolean shouldOverrideUrlLoading(WebView view, String url2) {
                if (!url2.startsWith("market:")) {
                    return false;
                }
                Intent intent = new Intent("android.intent.action.VIEW", Uri.parse(url2));
                AdColonyBrowser.this.startActivity(intent);
                return true;
            }
        });
        this.layout = new FrameLayout(this);
        this.layout.addView(this.web_view);
        this.layout.addView(new LoadingView(this));
        setContentView(this.layout);
        this.web_view.loadUrl(url);
        AdColony.logInfo("Viewing " + url);
    }

    @Override
    public void onRestart() {
        super.onRestart();
        finish();
    }

    class LoadingView extends View {
        Rect bounds;
        int stall_count;
        Paint text_paint;

        public LoadingView(Activity activity) {
            super(activity);
            this.bounds = new Rect();
            this.text_paint = new Paint(1);
            this.stall_count = 10;
            this.text_paint.setTextSize(20.0f);
            this.text_paint.setColor(-1);
        }

        @Override
        public void onDraw(Canvas canvas) {
            if (!AdColonyBrowser.this.page_loaded) {
                canvas.drawARGB(255, 0, 0, 0);
                getDrawingRect(this.bounds);
                canvas.drawText("Loading...", 0.0f, this.bounds.height() - 6, this.text_paint);
                invalidate();
            }
        }
    }
}
