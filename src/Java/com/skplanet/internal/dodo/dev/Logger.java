package com.skplanet.internal.dodo.dev;

import android.util.Log;

public class Logger {
    public static final boolean DEBUG = true;
    public static final String TAG = "IapPlugin";

    public static void v(Object message) {
        Log.v("IapPlugin", o2string(message));
    }

    public static void v(Object message, Throwable t) {
        Log.d("IapPlugin", o2string(message), t);
    }

    public static void d(Object message) {
        Log.d("IapPlugin", o2string(message));
    }

    public static void d(Object message, Throwable t) {
        Log.d("IapPlugin", o2string(message), t);
    }

    public static void w(Object message, Throwable t) {
        Log.w("IapPlugin", o2string(message), t);
    }

    public static void w(Object message) {
        Log.w("IapPlugin", o2string(message));
    }

    public static void e(Object message) {
        Log.e("IapPlugin", o2string(message));
    }

    public static void e(Object message, Throwable e) {
        Log.e("IapPlugin", o2string(message), e);
    }

    private static String o2string(Object o) {
        return o2string(o, null);
    }

    private static String o2string(Object o, Throwable t) {
        String m = o == null ? "null" : o.toString();
        return t == null ? m : m + ":" + t.getMessage();
    }
}
