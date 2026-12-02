package com.sessionm.a.a;

import android.content.Context;
import android.os.Build;
import android.util.Log;
import android.webkit.CookieManager;
import com.sessionm.core.Config;
import java.util.Comparator;
import java.util.List;
import java.util.Map;
import java.util.concurrent.PriorityBlockingQueue;
import java.util.concurrent.ThreadFactory;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import org.apache.http.client.CookieStore;
import org.apache.http.cookie.Cookie;
import org.apache.http.impl.client.BasicCookieStore;
import org.apache.http.impl.cookie.BasicClientCookie;

public class b implements com.sessionm.a.b {
    private static final int aF = 1;
    private static final int aG = 10;
    private static final int aH = 30;
    private static Class<? extends f> aL;
    private static int aM = 1;
    private static int requestCount;
    private CookieStore aI = new BasicCookieStore();
    private int aJ = -1;
    private a aK = new a();
    private ThreadPoolExecutor executorService = new ThreadPoolExecutor(1, 1, 30, TimeUnit.SECONDS, new PriorityBlockingQueue(10, new b$1(this)));

    static int E() {
        int i = aM;
        aM = i + 1;
        return i;
    }

    public static void a(Class<? extends f> cls) {
        aL = cls;
    }

    public static Class<? extends f> C() {
        return aL;
    }

    public b() {
        if (Build.VERSION.SDK_INT >= 9) {
            try {
                this.executorService.getClass().getMethod("allowCoreThreadTimeOut", Boolean.TYPE).invoke(this.executorService, true);
            } catch (Exception e) {
            }
        }
        this.executorService.setThreadFactory(new b$2(this));
        this.executorService.prestartAllCoreThreads();
    }

    @Override
    public void a(int i) {
        this.aJ = i;
    }

    @Override
    public CookieStore getCookieStore() {
        return this.aI;
    }

    @Override
    public void setCookieStore(CookieStore cookieStore) {
        this.aI = cookieStore;
    }

    @Override
    public void a(String str, String str2, String str3, com.sessionm.a.c cVar, boolean z, int i, Map<String, List<String>> map, int i2) {
        f fVarNewInstance;
        if (aL != null) {
            try {
                fVarNewInstance = aL.newInstance();
            } catch (Throwable th) {
                th.printStackTrace();
                fVarNewInstance = null;
            }
        } else {
            fVarNewInstance = new f();
        }
        fVarNewInstance.t(str);
        fVarNewInstance.setMethod(str2);
        fVarNewInstance.u(str3);
        fVarNewInstance.a(cVar);
        fVarNewInstance.a(z);
        fVarNewInstance.setCookieStore(this.aI);
        fVarNewInstance.d(i);
        fVarNewInstance.b(System.currentTimeMillis());
        fVarNewInstance.a(this.aK);
        if (i2 == -1) {
            i2 = this.aJ;
        }
        fVarNewInstance.setTimeout(i2);
        fVarNewInstance.b(map);
        if (Log.isLoggable("SessionM.Request", 3)) {
            Log.d("SessionM.Request", "Enqueue request, URL: " + str + ", max pool size: " + this.executorService.getMaximumPoolSize() + ", cur pool size: " + this.executorService.getPoolSize() + ", active threads: " + this.executorService.getActiveCount());
        }
        this.executorService.execute(fVarNewInstance);
        requestCount++;
    }

    @Override
    public void a() {
        synchronized (CookieManager.class) {
            if (Log.isLoggable("SessionM.Cookies", 3)) {
                Log.d("SessionM.Cookies", "synching cookies from the sessionm store to the shared webview store.");
            }
            CookieManager cookieManager = CookieManager.getInstance();
            cookieManager.setAcceptCookie(true);
            String value = Config.getInstance().getValue("api.server.url");
            String strO = o(value);
            for (Cookie cookie : getCookieStore().getCookies()) {
                String str = cookie.getName() + "=" + cookie.getValue();
                String domain = cookie.getDomain();
                if (domain == null || domain.length() <= 0) {
                    domain = strO;
                }
                String str2 = str + "; domain=" + domain;
                if (Log.isLoggable("SessionM.Cookies", 3)) {
                    Log.d("SessionM.Cookies", String.format("Setting cookie in webview store for url: %s cookie: %s", value, str2));
                }
                cookieManager.setCookie(value, str2);
            }
        }
    }

    @Override
    public void b() {
        synchronized (CookieManager.class) {
            if (Log.isLoggable("SessionM.Cookies", 3)) {
                Log.d("SessionM.Cookies", "storing cookies from the webview store to the sessionm store.");
            }
            CookieManager cookieManager = CookieManager.getInstance();
            String value = Config.getInstance().getValue("api.server.url");
            String strO = o(value);
            String cookie = cookieManager.getCookie(value);
            if (cookie == null) {
                if (Log.isLoggable("SessionM.Cookies", 3)) {
                    Log.d("SessionM.Cookies", String.format("No cookie found in webview for url %s", value));
                }
                return;
            }
            String[] strArrSplit = cookie.split("; ");
            CookieStore cookieStore = getCookieStore();
            for (String str : strArrSplit) {
                int iIndexOf = str.indexOf(61);
                BasicClientCookie basicClientCookie = new BasicClientCookie(str.substring(0, iIndexOf), str.substring(iIndexOf + 1));
                basicClientCookie.setDomain(strO);
                if (Log.isLoggable("SessionM.Cookies", 3)) {
                    Log.d("SessionM.Cookies", String.format("Adding cookie to sessionm store for domain: %s cookie: %s=%s", strO, basicClientCookie.getName(), basicClientCookie.getValue()));
                }
                cookieStore.addCookie(basicClientCookie);
            }
        }
    }

    private String o(String str) {
        int iIndexOf = str.indexOf(46);
        int iLastIndexOf = str.lastIndexOf(58);
        return iLastIndexOf < iIndexOf ? str.substring(iIndexOf) : str.substring(iIndexOf, iLastIndexOf);
    }

    public void f(Context context) {
        this.aK.a(context);
    }

    public a D() {
        return this.aK;
    }

    public int getRequestCount() {
        return requestCount;
    }
}
