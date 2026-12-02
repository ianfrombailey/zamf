package com.tapjoy.mraid.controller;

import android.content.Context;
import android.content.IntentFilter;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import com.tapjoy.TapjoyConstants;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.util.NetworkBroadcastReceiver;
import com.tapjoy.mraid.view.MraidView;

public class Network extends Abstract {
    private static final String TAG = "MRAID Network";
    private NetworkBroadcastReceiver mBroadCastReceiver;
    private ConnectivityManager mConnectivityManager;
    private IntentFilter mFilter;
    private int mNetworkListenerCount;

    public Network(MraidView adView, Context context) {
        super(adView, context);
        this.mConnectivityManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
    }

    public String getNetwork() {
        NetworkInfo ni = null;
        try {
            ni = this.mConnectivityManager.getActiveNetworkInfo();
        } catch (Exception e) {
            e.printStackTrace();
        }
        String networkType = "unknown";
        if (ni == null) {
            networkType = TapjoyConstants.TJC_OFFLINE;
        } else {
            switch (ni.getState()) {
                case UNKNOWN:
                    networkType = "unknown";
                    break;
                case DISCONNECTED:
                    networkType = TapjoyConstants.TJC_OFFLINE;
                    break;
                default:
                    int type = ni.getType();
                    if (type == 0) {
                        networkType = "cell";
                    } else if (type == 1) {
                        networkType = TapjoyConstants.TJC_CONNECTION_TYPE_WIFI;
                    }
                    break;
            }
        }
        TapjoyLog.d(TAG, "getNetwork: " + networkType);
        return networkType;
    }

    public void startNetworkListener() {
        if (this.mNetworkListenerCount == 0) {
            this.mBroadCastReceiver = new NetworkBroadcastReceiver(this);
            this.mFilter = new IntentFilter();
            this.mFilter.addAction("android.net.conn.CONNECTIVITY_CHANGE");
        }
        this.mNetworkListenerCount++;
        this.mContext.registerReceiver(this.mBroadCastReceiver, this.mFilter);
    }

    public void stopNetworkListener() {
        this.mNetworkListenerCount--;
        if (this.mNetworkListenerCount == 0) {
            this.mContext.unregisterReceiver(this.mBroadCastReceiver);
            this.mBroadCastReceiver = null;
            this.mFilter = null;
        }
    }

    public void onConnectionChanged() {
        String script = "window.mraidview.fireChangeEvent({ network: '" + getNetwork() + "'});";
        TapjoyLog.d(TAG, script);
        this.mMraidView.injectMraidJavaScript(script);
    }

    @Override
    public void stopAllListeners() {
        this.mNetworkListenerCount = 0;
        try {
            this.mContext.unregisterReceiver(this.mBroadCastReceiver);
        } catch (Exception e) {
        }
    }
}
