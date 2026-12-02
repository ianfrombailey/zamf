package com.playhaven.src.publishersdk.content;

import android.net.Uri;
import java.util.Hashtable;

public class PHRequestRouter {
    private static Uri mCurUrl;
    Hashtable<String, Runnable> mRoutes = new Hashtable<>();

    public static void clearCurrentURL() {
        mCurUrl = null;
    }

    public static String getCurrentQueryVar(String str) {
        synchronized (PHRequestRouter.class) {
            if (mCurUrl == null) {
                return null;
            }
            String queryParameter = mCurUrl.getQueryParameter(str);
            if (queryParameter == null || queryParameter.equals(PHContentView.BROADCAST_EVENT)) {
                return null;
            }
            return queryParameter;
        }
    }

    public static String getCurrentURL() {
        String string;
        synchronized (PHRequestRouter.class) {
            string = mCurUrl != null ? mCurUrl.toString() : null;
        }
        return string;
    }

    private String stripQuery(String str) {
        return str.substring(0, str.indexOf("?") > 0 ? str.indexOf("?") : str.length());
    }

    public void addRoute(String str, Runnable runnable) {
        this.mRoutes.put(str, runnable);
    }

    public void clearRoutes() {
        this.mRoutes.clear();
    }

    public boolean hasRoute(String str) {
        return this.mRoutes.containsKey(stripQuery(str));
    }

    public void route(String str) {
        synchronized (this) {
            mCurUrl = Uri.parse(str);
            if (mCurUrl == null) {
                return;
            }
            Runnable runnable = this.mRoutes.get(stripQuery(str));
            if (runnable != null) {
                runnable.run();
            }
        }
    }
}
