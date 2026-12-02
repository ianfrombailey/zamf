package com.tapjoy.mraid.util;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import com.tapjoy.mraid.controller.Network;

public class NetworkBroadcastReceiver extends BroadcastReceiver {
    private Network mMraidNetwork;

    public NetworkBroadcastReceiver(Network mraidNetworkController) {
        this.mMraidNetwork = mraidNetworkController;
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        String action = intent.getAction();
        if (action.equals("android.net.conn.CONNECTIVITY_CHANGE")) {
            this.mMraidNetwork.onConnectionChanged();
        }
    }
}
