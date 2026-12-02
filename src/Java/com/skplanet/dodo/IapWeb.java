package com.skplanet.dodo;

import android.R;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.ActivityNotFoundException;
import android.content.ComponentName;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.ServiceConnection;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.net.Uri;
import android.net.http.SslError;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Message;
import android.os.RemoteException;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.webkit.JavascriptInterface;
import android.webkit.SslErrorHandler;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.LinearLayout;
import android.widget.Toast;
import com.skplanet.internal.dodo.dev.DevChromeClient;
import com.skplanet.internal.dodo.dodo048;
import com.skplanet.internal.dodo.dodo055;
import com.skplanet.internal.dodo.dodo056;
import com.skplanet.internal.dodo.util.dodo027;
import com.tmoney.aidl.ITMoneyBillingService;
import com.tmoney.aidl.ITMoneyBillingServiceCallback;
import java.net.InetAddress;
import java.net.UnknownHostException;
import java.util.LinkedHashMap;
import java.util.Locale;

public class IapWeb extends Activity {
    private Object _q;
    private Object _r;
    private ITMoneyBillingService _ts;
    private AlertDialog alertIsp;
    private WebView mBrowser;
    private Context mContext;
    private ProgressDialog mDialog;
    private dodo048 mJb;
    private Locale mLocale;
    private LinearLayout mMainContatiner;
    private int mOrientation;
    private dodo056 mPluginMode;
    private LinearLayout mWebContainer;
    private static final LinkedHashMap<String, String> _koMap = new LinkedHashMap<>();
    private static final LinkedHashMap<String, String> _enMap = new LinkedHashMap<>();
    private dodo053 _mh = new dodo053(this);
    private final dodo054 _tcb = new dodo054(this);
    private final String SCHEMA = "intmoneybilling://";
    private final String PURCHSE = "1";

    private native boolean dodo049(Intent intent);

    private native void dodo050(String str, String str2);

    private native boolean dodo051(String str);

    private native boolean dodo052(int i, String str);

    @Override
    protected native void onActivityResult(int i, int i2, Intent intent);

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(1);
        this.mContext = getApplicationContext();
        this.alertIsp = new AlertDialog.Builder(this).setIcon(R.drawable.ic_dialog_alert).setTitle("알림").setMessage("모바일 ISP 어플리케이션이 설치되어 있지 않습니다.\nT store로 이동하셔서 자동으로 설치를 받으시겠습니까?").setPositiveButton("설치", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                Intent intent = new Intent();
                intent.addFlags(536870912);
                intent.setClassName("com.skt.skaf.A000Z00040", "com.skt.skaf.A000Z00040.A000Z00040");
                intent.setAction("COLLAB_ACTION");
                intent.putExtra("com.skt.skaf.COL.URI", "PRODUCT_VIEW/0000025711/0/PAYMENT".getBytes());
                intent.putExtra("com.skt.skaf.COL.REQUESTER", "A000Z00040");
                IapWeb.this.startActivity(intent);
                IapWeb.this.finish();
            }
        }).setNegativeButton("취소", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int which) {
                Toast.makeText(IapWeb.this, "결제를 취소하셨습니다.", 0).show();
                IapWeb.this.finish();
            }
        }).create();
        setupConfiguration();
        setupScreen();
        setupBrowser();
        setContentView(this.mMainContatiner);
        if (savedInstanceState == null) {
            bindInteract();
            if (!dodo049(getIntent())) {
            }
            if (!dodo051(((dodo027) this._q).dodo025())) {
            }
        }
    }

    // declared after onCreate: the original numbers its two dialog listeners first
    private WebViewClient mViewClient = new WebViewClient() {
        @Override
        public void onReceivedSslError(WebView view, SslErrorHandler handler, SslError error) {
            handler.proceed();
        }

        @Override
        public void onReceivedError(WebView view, int errorCode, String description, String failingUrl) {
            IapWeb.this.dodo052(-101, description);
        }

        @Override
        public void onPageFinished(WebView view, String url) {
            IapWeb.this.mDialog.dismiss();
            super.onPageFinished(view, url);
            IapWeb.this.mBrowser.loadUrl("javascript:window.IAPLibrary.hasWeb(window.IAPWeb == undefined)");
        }

        @Override
        public void onPageStarted(WebView view, String url, Bitmap favicon) {
            IapWeb.this.mDialog = ProgressDialog.show(IapWeb.this, null, IapWeb.this.getString("loading"));
            IapWeb.this.mDialog.setCancelable(true);
            super.onPageStarted(view, url, favicon);
            IapWeb.this.mJb.hasWeb(false);
        }

        @Override
        public boolean shouldOverrideUrlLoading(WebView view, String url) {
            if (url.startsWith("intmoney:")) {
                Uri uri = Uri.parse(url);
                Intent intent = new Intent("android.intent.action.VIEW", uri);
                intent.addFlags(268435456);
                intent.addFlags(536870912);
                IapWeb.this.startActivity(intent);
                return true;
            }
            if (!url.startsWith("http://") && !url.startsWith("https://") && !url.startsWith("javascript:")) {
                Uri uri2 = Uri.parse(url);
                try {
                    IapWeb.this.startActivity(new Intent("android.intent.action.VIEW", uri2));
                    if (url.startsWith("ispmobile:://")) {
                    }
                    return true;
                } catch (ActivityNotFoundException e) {
                    if (!url.startsWith("ispmobile://")) {
                        return true;
                    }
                    view.loadData("<html><body></body></html>", "text/html", "euc-kr");
                    IapWeb.this.alertIsp.show();
                    return false;
                }
            }
            view.loadUrl(url);
            return true;
        }
    };

    private ServiceConnection _tcc = new ServiceConnection() {
        @Override
        public void onServiceConnected(ComponentName arg0, IBinder arg1) {
            IapWeb.this._ts = ITMoneyBillingService.Stub.asInterface(arg1);
            try {
                IapWeb.this._ts.registerCallback(IapWeb.this._tcb);
            } catch (RemoteException e) {
            }
        }

        @Override
        public void onServiceDisconnected(ComponentName name) {
            IapWeb.this._ts = null;
        }
    };

    @Override
    protected void onDestroy() {
        super.onDestroy();
        this.mBrowser.destroy();
        this.mJb.exitGracefully();
        unbindInteract();
    }

    @Override
    protected void onPause() {
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
    }

    @Override
    protected void onStart() {
        super.onStart();
    }

    @Override
    protected void onStop() {
        super.onStop();
    }

    @Override
    protected void onRestoreInstanceState(Bundle savedInstanceState) {
        super.onRestoreInstanceState(savedInstanceState);
        this.mBrowser.restoreState(savedInstanceState);
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        this.mBrowser.saveState(outState);
    }

    private void setupConfiguration() {
        Configuration cf = getResources().getConfiguration();
        this.mOrientation = cf.orientation;
        this.mLocale = cf.locale;
        this.mPluginMode = dodo056.getInstance();
    }

    private void setupScreen() {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(-1, -1, 1.0f);
        this.mMainContatiner = new LinearLayout(this);
        this.mMainContatiner.setOrientation(1);
        this.mMainContatiner.setLayoutParams(params);
        this.mWebContainer = new LinearLayout(this);
        LinearLayout.LayoutParams params2 = new LinearLayout.LayoutParams(-1, -1);
        this.mWebContainer.setLayoutParams(params2);
        this.mBrowser = new WebView(this);
        this.mBrowser.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));
        this.mWebContainer.addView(this.mBrowser);
        this.mMainContatiner.addView(this.mWebContainer, 0);
    }

    private void setupBrowser() {
        WebSettings ws = this.mBrowser.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setLoadsImagesAutomatically(true);
        ws.setSavePassword(false);
        ws.setUserAgentString(null);
        ws.setDomStorageEnabled(true);
        ws.setDatabaseEnabled(true);
        ws.setDatabasePath(getDir("databases", 0).getPath());
        this.mBrowser.setVerticalScrollbarOverlay(true);
        this.mBrowser.setScrollbarFadingEnabled(true);
        this.mJb = new dodo048(this, this.mBrowser, this._mh);
        this.mBrowser.addJavascriptInterface(this.mJb, "IAPLibrary");
        this.mBrowser.addJavascriptInterface(new dodo055(this), "IAPFile");
        this.mBrowser.setWebViewClient(this.mViewClient);
        this.mBrowser.setWebChromeClient(new DevChromeClient(this));
    }

    @Override
    @JavascriptInterface
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case 4:
                if (!this.mJb.checkIapWebInstance()) {
                    dodo050("key", "back");
                } else if (this.mBrowser.canGoBack()) {
                    this.mBrowser.goBack();
                }
                return true;
            default:
                return super.onKeyDown(keyCode, event);
        }
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        if (this.mOrientation != newConfig.orientation) {
            if (newConfig.orientation == 2) {
                dodo050("orientation", "landscape");
            } else if (newConfig.orientation == 1) {
                dodo050("orientation", "portrait");
            }
            this.mOrientation = newConfig.orientation;
        }
        if (!this.mLocale.equals(newConfig.locale)) {
            dodo050("lang", newConfig.locale.getLanguage());
            this.mLocale = newConfig.locale;
        }
    }

    private void bindInteract() {
        Intent intent = new Intent("com.tmoney.action.TMONEY_INBILLING_SERVICE");
        intent.setData(Uri.parse("intmoneybilling://" + getPackageName() + "/1"));
        bindService(intent, this._tcc, 1);
    }

    private void unbindInteract() {
        try {
            if (this._ts != null) {
                this._ts.unregisterCallback(this._tcb);
            }
            unbindService(this._tcc);
        } catch (Exception e) {
        }
    }

    static final class dodo054 extends ITMoneyBillingServiceCallback.Stub {
        private final Object _object;

        @Override
        public native void onBalance(int i, Bundle bundle) throws RemoteException;

        @Override
        public native void onBillingState(int i, int i2, int i3, int i4, String str, Bundle bundle) throws RemoteException;

        dodo054(Object o) {
            this._object = o;
        }

        @Override
        public void init() throws RemoteException {
        }
    }

    static final class dodo053 extends Handler implements dodo048.dodo044 {
        static final int MSG_A2W = 101;
        static final int MSG_T2W_BALANCE_RESPONSE = 302;
        static final int MSG_T2W_BILLING_RESPONSE = 312;
        static final int MSG_W2R = 201;
        static final int MSG_W2T_BALANCE_REQUEST = 301;
        static final int MSG_W2T_BILLING_REQUEST = 311;
        private final Object _object;

        @Override
        public native void dodo045(int i, Bundle bundle);

        @Override
        public native void dodo046(int i, String str);

        @Override
        public native void handleMessage(Message message);

        dodo053(Object o) {
            this._object = o;
        }
    }

    static {
        _koMap.put("loading", "페이지 로딩중입니다. 잠시만 기다려주세요.");
        _enMap.put("loading", "Now Loading...... Please wait.");
    }

    private final String getString(String key) {
        return (Locale.KOREAN.equals(Locale.getDefault()) || Locale.KOREA.equals(Locale.getDefault())) ? _koMap.get(key) : _enMap.get(key);
    }

    public static int lookupHost(String hostname) {
        try {
            InetAddress inetAddress = InetAddress.getByName(hostname);
            byte[] addrBytes = inetAddress.getAddress();
            int addr = ((addrBytes[3] & 255) << 24) | ((addrBytes[2] & 255) << 16) | ((addrBytes[1] & 255) << 8) | (addrBytes[0] & 255);
            System.out.println(addr);
            return addr;
        } catch (UnknownHostException e) {
            return -1;
        }
    }
}
