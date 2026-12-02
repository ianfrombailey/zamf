package com.google.android.vending.expansion.downloader.impl;

import android.os.Build;

public class CustomNotificationFactory {
    public static DownloadNotification.ICustomNotification createCustomNotification() {
        return Build.VERSION.SDK_INT >= 14 ? new V11CustomNotification() : new V3CustomNotification();
    }
}
