package com.sessionm.cpi;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;

public class PackageReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        Uri data;
        String action = intent.getAction();
        if (action != null && action.equalsIgnoreCase("android.intent.action.PACKAGE_ADDED") && (data = intent.getData()) != null) {
            PackageTrackingList.markPackageInstalled(context, data.getSchemeSpecificPart());
        }
    }
}
