package com.sessionm.a.a;

import android.os.Build;
import android.util.Log;
import android.webkit.CookieManager;
import com.sessionm.core.Config;
import com.sessionm.core.Util;
import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.IOException;
import java.net.HttpURLConnection;
import java.net.SocketTimeoutException;
import java.net.URI;
import java.net.URL;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import javax.net.ssl.HttpsURLConnection;
import org.apache.http.client.CookieStore;
import org.apache.http.conn.ssl.AllowAllHostnameVerifier;
import org.apache.http.cookie.Cookie;

public class f implements Runnable {
    static final String TAG = "SessionM.Request";
    static final String aU = "SessionM.Cookies";
    public static final int aV = 30000;
    private CookieStore aI;
    private a aK;
    private com.sessionm.a.c aW;
    private String aX;
    private String aY;
    private Map<String, List<String>> aZ;
    private Map<String, List<String>> ba;
    private h bb;
    private int bc;
    private long bd;
    private long be;
    private long bf;
    private long bg = 30000;
    private boolean bh;
    private String method;
    private int priority;
    private Throwable q;
    private int statusCode;
    private boolean t;

    public void t(String str) {
        this.aX = str;
    }

    public void setMethod(String str) {
        this.method = str;
    }

    public void u(String str) {
        this.aY = str;
    }

    public void a(com.sessionm.a.c cVar) {
        this.aW = cVar;
    }

    protected com.sessionm.a.c K() {
        return this.aW;
    }

    void b(long j) {
        this.bd = j;
    }

    public int getPriority() {
        return this.priority;
    }

    public void d(int i) {
        this.priority = i;
    }

    public void a(boolean z) {
        this.t = z;
    }

    public Map<String, List<String>> L() {
        return this.ba;
    }

    public void b(Map<String, List<String>> map) {
        this.ba = map;
    }

    public void setTimeout(long j) {
        if (j < 0) {
            this.bg = 30000L;
        } else {
            this.bg = j;
        }
    }

    @Override
    // the request; any failure is kept in q with the status code when there is one, and the listener hears
    // either way
    public void run() {
        URL url;
        if (Log.isLoggable("SessionM.Request", 3)) {
            Log.d("SessionM.Request", "Start request, URL: " + this.aX + ", POST params: " + this.aY + ", timeout: " + this.bg);
        }
        this.be = System.currentTimeMillis();
        HttpURLConnection httpURLConnection = null;
        try {
            URL url2 = new URL(this.aX);
            if (Build.VERSION.SDK_INT >= 15 || !Config.getInstance().getServerType().equals(Config.ServerType.CUSTOM)) {
                url = url2;
            } else {
                URI uri = new URI(this.aX);
                url = new URL(url2.getProtocol(), uri.getHost(), uri.getPort(), url2.getFile());
            }
            httpURLConnection = (HttpURLConnection) url.openConnection();
            httpURLConnection.setInstanceFollowRedirects(true);
            if (httpURLConnection instanceof HttpsURLConnection) {
                ((HttpsURLConnection) httpURLConnection).setHostnameVerifier(new AllowAllHostnameVerifier());
            }
            long jCurrentTimeMillis = this.bg;
            long jCurrentTimeMillis2 = System.currentTimeMillis();
            httpURLConnection.setConnectTimeout((int) jCurrentTimeMillis);
            if (Build.VERSION.SDK_INT < 15) {
                httpURLConnection.addRequestProperty("X-Android-Sent-Millis", "" + jCurrentTimeMillis2);
            }
            if (jCurrentTimeMillis > 0) {
                jCurrentTimeMillis -= System.currentTimeMillis() - jCurrentTimeMillis2;
                if (jCurrentTimeMillis <= 0) {
                    throw new SocketTimeoutException("Connect timeout");
                }
            }
            httpURLConnection.setReadTimeout((int) jCurrentTimeMillis);
            if (this.ba != null) {
                for (String str : this.ba.keySet()) {
                    Iterator<String> it = this.ba.get(str).iterator();
                    while (it.hasNext()) {
                        httpURLConnection.addRequestProperty(str, it.next());
                    }
                }
            }
            httpURLConnection.setRequestMethod(this.method.toString());
            if (this.aW != null) {
                this.aW.c();
            }
            StringBuilder sb = new StringBuilder();
            synchronized (CookieManager.class) {
                List<Cookie> cookies = this.aI.getCookies();
                for (int i = 0; i < cookies.size(); i++) {
                    Cookie cookie = cookies.get(i);
                    sb.append(cookie.getName());
                    sb.append("=");
                    sb.append(cookie.getValue());
                    if (Log.isLoggable("SessionM.Cookies", 3)) {
                        Log.d("SessionM.Cookies", String.format("Setting cookie for on api request: %s=%s", cookie.getName(), cookie.getValue()));
                    }
                    if (i < cookies.size() - 1) {
                        sb.append("; ");
                    }
                }
            }
            if (Log.isLoggable("SessionM.Cookies", 3)) {
                Log.d("SessionM.Cookies", String.format("Full cookie for api request: %s", sb.toString()));
            }
            httpURLConnection.setRequestProperty("Cookie", sb.toString());
            if (this.t) {
                httpURLConnection.addRequestProperty(com.sessionm.a.f.a.CACHE_CONTROL.getKey(), "only-if-cached");
            }
            Map<String, List<String>> requestProperties = httpURLConnection.getRequestProperties();
            URI uri2 = null;
            if (this.aK != null) {
                uri2 = url.toURI();
                this.bb = this.aK.a(uri2, this.method, requestProperties);
                if (this.bb != null) {
                    this.bh = true;
                }
            }
            if (this.bb == null && !this.t) {
                this.bb = a(httpURLConnection);
            }
            if (this.bb != null && this.aK != null && !this.bh && uri2 != null) {
                this.aK.a(uri2, httpURLConnection, this.bb.B(), requestProperties);
            }
        } catch (Throwable th) {
            try {
                this.statusCode = httpURLConnection.getResponseCode();
            } catch (IOException e) {
                if (Log.isLoggable("SessionM.Request", 3)) {
                    Log.d("SessionM.Request", "Status code unavailable.", e);
                }
            }
            if (th instanceof SocketTimeoutException) {
                if (Log.isLoggable("SessionM.Request", 3)) {
                    Log.d("SessionM.Request", "Request timeout");
                }
            } else if (Log.isLoggable("SessionM.Request", 3)) {
                Log.d("SessionM.Request", "Uncaught exception during request processing", th);
            }
            this.q = th;
        } finally {
            if (httpURLConnection != null) {
                httpURLConnection.disconnect();
            }
        }
        this.bf = System.currentTimeMillis();
        if (Log.isLoggable("SessionM.Request", 3)) {
            Log.d("SessionM.Request", "Finish request, " + String.format(Locale.US, "URL: %s, code: %d, error: %s, start delta: %d, finish delta: %d, processing time: %d, response size: %d", this.aX, Integer.valueOf(this.statusCode), this.q, Long.valueOf(this.be - this.bd), Long.valueOf(this.bf - this.bd), Long.valueOf(this.bf - this.be), Integer.valueOf(this.bc)));
        }
        if (this.aW != null) {
            this.aW.a(this.bb, this.q, this.statusCode, this.aZ);
        }
    }

    private h a(HttpURLConnection httpURLConnection) throws IOException {
        List<String> listA;
        if (this.method.equalsIgnoreCase("POST") || this.method.equalsIgnoreCase("PUT")) {
            httpURLConnection.setRequestProperty("Content-Type", "application/x-www-form-urlencoded");
            httpURLConnection.setDoOutput(true);
            httpURLConnection.setDoInput(true);
            BufferedOutputStream bufferedOutputStream = new BufferedOutputStream(httpURLConnection.getOutputStream());
            bufferedOutputStream.write(this.aY.getBytes());
            bufferedOutputStream.flush();
            bufferedOutputStream.close();
        }
        BufferedInputStream bufferedInputStream = new BufferedInputStream(httpURLConnection.getInputStream(), 8192);
        String stream = Util.readStream(bufferedInputStream);
        bufferedInputStream.close();
        this.statusCode = httpURLConnection.getResponseCode();
        this.aZ = httpURLConnection.getHeaderFields();
        if (this.q == null && this.aZ != null && (listA = a(this.aZ, com.sessionm.a.f.a.SET_COOKIE.getKey())) != null) {
            Iterator<String> it = listA.iterator();
            while (it.hasNext()) {
                // the dex calls com.sessionm.a.a.parse(String): a class with this package's name, which java source
                // here can't name (JLS 7.1), so the call goes through reflection
                List<Cookie> cookies;
                try {
                    cookies = (List<Cookie>) Class.forName("com.sessionm.a.a").getMethod("parse", String.class)
                        .invoke(null, it.next());
                } catch (ReflectiveOperationException e) {
                    throw new RuntimeException(e);
                }
                for (Cookie cookie : cookies) {
                    if (Log.isLoggable("SessionM.Cookies", 3)) {
                        Log.d("SessionM.Cookies", String.format("adding cookie from api request to sessionm store: %s=%s", cookie.getName(), cookie.getValue()));
                    }
                    synchronized (CookieManager.class) {
                        this.aI.addCookie(cookie);
                    }
                }
            }
        }
        return new h(stream);
    }

    public static List<String> a(Map<String, List<String>> map, String str) {
        for (String str2 : map.keySet()) {
            if (str2 != null && str.equalsIgnoreCase(str2)) {
                return map.get(str2);
            }
        }
        return null;
    }

    public void setCookieStore(CookieStore cookieStore) {
        this.aI = cookieStore;
    }

    public a D() {
        return this.aK;
    }

    public void a(a aVar) {
        this.aK = aVar;
    }

    public boolean M() {
        return this.bh;
    }
}
