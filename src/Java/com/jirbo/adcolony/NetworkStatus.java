package com.jirbo.adcolony;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;

class NetworkStatus {
    public static String url_encoding_map = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx  x          xxxxxxx                          xxxx x                          xxxxx";

    NetworkStatus() {
    }

    static boolean usingWiFiNetwork() {
        ConnectivityManager manager = (ConnectivityManager) AdColony.activity().getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo info = manager.getActiveNetworkInfo();
        if (info == null) {
            return false;
        }
        return info.getType() == 1;
    }

    static boolean usingMobileNetwork() {
        ConnectivityManager manager = (ConnectivityManager) AdColony.activity().getSystemService(Context.CONNECTIVITY_SERVICE);
        NetworkInfo info = manager.getActiveNetworkInfo();
        if (info == null) {
            return false;
        }
        int type = info.getType();
        return type == 0 || type >= 2;
    }

    static boolean isConnected() {
        return usingWiFiNetwork() || usingMobileNetwork();
    }

    public static String status() {
        if (usingWiFiNetwork()) {
            return "wifi";
        }
        return usingMobileNetwork() ? "cell" : "offline";
    }

    public static String url_encoded(String url) {
        StringBuilder buffer = new StringBuilder();
        int count = url.length();
        for (int i = 0; i < count; i++) {
            char ch = url.charAt(i);
            if (ch < 128 && url_encoding_map.charAt(ch) == ' ') {
                buffer.append(ch);
            } else {
                buffer.append('%');
                int left = (ch >> 4) & 15;
                int right = ch & 15;
                if (left < 10) {
                    buffer.append((char) (left + 48));
                } else {
                    buffer.append((char) ((left + 65) - 10));
                }
                if (right < 10) {
                    buffer.append((char) (right + 48));
                } else {
                    buffer.append((char) ((right + 65) - 10));
                }
            }
        }
        return buffer.toString();
    }
}
