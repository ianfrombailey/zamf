package com.playhaven.src.common;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;

public class PHConnectionManager {
    static PHConfig.ConnectionType getConnectionType(Context context) {
        PHConfig.ConnectionType connectionType;
        try {
            ConnectivityManager connectivityManager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            if (connectivityManager == null) {
                connectionType = PHConfig.ConnectionType.NO_NETWORK;
            } else {
                NetworkInfo networkInfo = connectivityManager.getNetworkInfo(0);
                NetworkInfo networkInfo2 = connectivityManager.getNetworkInfo(1);
                if (networkInfo == null || networkInfo2 == null) {
                    connectionType = PHConfig.ConnectionType.NO_NETWORK;
                } else {
                    NetworkInfo.State state = networkInfo.getState();
                    NetworkInfo.State state2 = networkInfo2.getState();
                    if (state == NetworkInfo.State.CONNECTED || state == NetworkInfo.State.CONNECTING) {
                        connectionType = PHConfig.ConnectionType.MOBILE;
                    } else {
                        connectionType = (state2 == NetworkInfo.State.CONNECTED || state2 == NetworkInfo.State.CONNECTING) ? PHConfig.ConnectionType.WIFI : PHConfig.ConnectionType.NO_NETWORK;
                    }
                }
            }
            return connectionType;
        } catch (SecurityException e) {
            return PHConfig.ConnectionType.NO_PERMISSION;
        }
    }
}
