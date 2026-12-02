package com.tapjoy;

import android.content.res.Configuration;
import android.os.AsyncTask;
import android.os.Bundle;

public class TapjoyDailyRewardAdWebView extends TJAdUnitView {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        TapjoyConnectCore.viewWillOpen(2);
        TapjoyConnectCore.viewDidOpen(2);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (isFinishing()) {
            TapjoyConnectCore.viewWillClose(2);
            TapjoyConnectCore.viewDidClose(2);
        }
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        if (this.webView != null) {
            RefreshTask refreshTask = new RefreshTask();
            refreshTask.execute(new Void[0]);
        }
    }

    private class RefreshTask extends AsyncTask<Void, Void, Boolean> {
        private RefreshTask() {
        }

        @Override
        protected Boolean doInBackground(Void... params) {
            try {
                Thread.sleep(200L);
            } catch (InterruptedException e) {
                e.printStackTrace();
            }
            return true;
        }

        @Override
        protected void onPostExecute(Boolean result) {
            if (TapjoyDailyRewardAdWebView.this.webView != null) {
                TapjoyDailyRewardAdWebView.this.webView.loadUrl("javascript:window.onorientationchange();");
            }
        }
    }
}
