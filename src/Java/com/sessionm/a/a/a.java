package com.sessionm.a.a;

import android.content.Context;
import android.os.Build;
import android.util.Log;
import com.sessionm.core.Config;
import com.sessionm.core.Session;
import com.sessionm.cpi.CPIHelper;
import com.sessionm.jakewharton.DiskLruCache;
import com.sessionm.jakewharton.Streams;
import java.io.BufferedInputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URI;
import java.net.URLConnection;
import java.util.List;
import java.util.Map;

public class a {
    public static final String TAG = "SessionM.Cache";
    private static final int am = 201105;
    private static final int an = 0;
    private static final int ao = 1;
    private static final int ap = 2;
    public static final String aq = "GET";
    public static final String ar = "HEAD";
    public static final String as = "POST";
    public static final String at = "PUT";
    public static final String au = "DELETE";
    private DiskLruCache av;
    private a$a al = a$a.NO_CACHE;
    private boolean enabled = true;

    // inner class with its outer field written out (proguard renamed this$0 to aB).
    public static class b extends h {
        private DiskLruCache.Snapshot aA;
        final a aB;

        public b(a aVar, DiskLruCache.Snapshot snapshot) {
            super(null);
            this.aB = aVar;
            this.aA = snapshot;
        }

        @Override
        public String B() {
            try {
                return this.aA.getString(1);
            } catch (IOException e) {
                if (!Log.isLoggable("SessionM.Cache", 3)) {
                    return null;
                }
                Log.d("SessionM.Cache", "Error retreiving cached content." + e);
                return null;
            }
        }
    }

    public void a(Context context) {
        if (this.enabled) {
            try {
                if (Class.forName("android.net.http.HttpResponseCache").getMethod("getInstalled", new Class[0]).invoke(null, new Object[0]) != null) {
                    this.al = a$a.ANDROID_CACHE;
                } else {
                    b(context);
                }
            } catch (Exception e) {
                if (Log.isLoggable("SessionM.Cache", 3)) {
                    Log.d("SessionM.Cache", "Error setting up/checking for existing cache.", e);
                }
                b(context);
            }
        }
    }

    void b(Context context) {
        try {
            this.av = DiskLruCache.open(new File(Config.getInstance().getRequestCachePath(context)), 201105, 2, 10485760L);
            this.al = a$a.CUSTOM_CACHE;
        } catch (IOException e) {
            if (Log.isLoggable("SessionM.Cache", 6)) {
                Log.e("SessionM.Cache", "Error setting up custom cache.", e);
            }
            this.al = a$a.NO_CACHE;
        }
    }

    public b a(URI uri, String str, Map<String, List<String>> map) {
        b bVar = null;
        if (uri != null && this.al.equals(a$a.CUSTOM_CACHE)) {
            g gVar = new g(uri, e.a(map));
            if (!gVar.Q()) {
                try {
                    DiskLruCache.Snapshot snapshot = this.av.get(CPIHelper.hashedString(uri.toASCIIString(), "MD5"));
                    if (snapshot == null) {
                        if (Log.isLoggable("SessionM.Cache", 3)) {
                            Log.d("SessionM.Cache", "Uri not found in cache: " + uri.toASCIIString());
                        }
                    } else {
                        c cVar = new c(new BufferedInputStream(snapshot.getInputStream(0)));
                        j jVarA = new i(uri, c.a(cVar)).a(System.currentTimeMillis(), gVar);
                        if (!cVar.a(uri, str) || jVarA.equals(j.NETWORK) || jVarA.equals(j.CONDITIONAL_CACHE)) {
                            if (Log.isLoggable("SessionM.Cache", 3)) {
                                Log.d("SessionM.Cache", "Uri does match cache or is expired: " + uri.toASCIIString());
                            }
                            snapshot.close();
                        } else {
                            bVar = new b(this, snapshot);
                        }
                    }
                } catch (IOException e) {
                }
            }
        }
        return bVar;
    }

    public void a(URI uri, URLConnection uRLConnection, String str, Map<String, List<String>> map) throws Throwable {
        if (this.al == a$a.CUSTOM_CACHE) {
            HttpURLConnection httpURLConnection = (HttpURLConnection) uRLConnection;
            String requestMethod = httpURLConnection.getRequestMethod();
            String strHashedString = CPIHelper.hashedString(uri.toASCIIString(), "MD5");
            if (requestMethod.equals("POST") || requestMethod.equals("PUT") || requestMethod.equals("DELETE")) {
                try {
                    this.av.remove(strHashedString);
                    return;
                } catch (IOException e) {
                    return;
                }
            }
            if (requestMethod.equals("GET")) {
                c cVar = new c(uri, httpURLConnection, str);
                if (!new i(uri, c.a(cVar)).a(new g(uri, e.a(map)))) {
                    if (Log.isLoggable("SessionM.Cache", 3)) {
                        Log.d("SessionM.Cache", "Response is not cacheable for uri: " + uri.toASCIIString());
                        return;
                    }
                    return;
                }
                DiskLruCache.Editor editorEdit = null;
                try {
                    editorEdit = this.av.edit(strHashedString);
                    if (editorEdit == null) {
                        if (Log.isLoggable("SessionM.Cache", 3)) {
                            Log.d("SessionM.Cache", "Editor unavailable for cache");
                        }
                    } else {
                        cVar.a(editorEdit);
                        editorEdit.commit();
                        this.av.flush();
                        if (Log.isLoggable("SessionM.Cache", 3)) {
                            Log.d("SessionM.Cache", "Response is not cacheable for uri:" + uri.toASCIIString());
                        }
                    }
                } catch (IOException e2) {
                    if (Log.isLoggable("SessionM.Cache", 3)) {
                        Log.d("SessionM.Cache", "Error reading/closing inputstream for cached content." + e2);
                    }
                    if (editorEdit != null) {
                        try {
                            editorEdit.abort();
                        } catch (IOException e3) {
                        }
                    }
                }
            }
        }
    }

    private static final class c {
        private final String aC;
        private final String aD;
        private final e aE;
        private String response;

        static e a(c cVar) {
            return cVar.aE;
        }

        public c(InputStream inputStream) throws IOException {
            try {
                this.aC = Streams.readAsciiLine(inputStream);
                this.aD = Streams.readAsciiLine(inputStream);
                this.aE = new e();
                this.aE.q(Streams.readAsciiLine(inputStream));
                int iA = a(inputStream);
                for (int i = 0; i < iA; i++) {
                    this.aE.r(Streams.readAsciiLine(inputStream));
                }
            } finally {
                inputStream.close();
            }
        }

        public c(URI uri, HttpURLConnection httpURLConnection, String str) throws IOException {
            this.aC = uri.toString();
            this.aD = httpURLConnection.getRequestMethod();
            this.aE = e.a(httpURLConnection.getHeaderFields());
            if (Build.VERSION.SDK_INT < 15) {
                this.aE.c("X-Android-Sent-Millis", httpURLConnection.getRequestProperty("X-Android-Sent-Millis"));
                this.aE.q(httpURLConnection.getHeaderField(0));
                this.aE.c("X-Android-Received-Millis", "" + System.currentTimeMillis());
            }
            this.response = str;
        }

        public void a(DiskLruCache.Editor editor) throws Throwable {
            StringBuilder sb = new StringBuilder();
            sb.append(this.aC + '\n');
            sb.append(this.aD + '\n');
            sb.append(this.aE.G() + '\n');
            sb.append(Integer.toString(this.aE.length()) + '\n');
            for (int i = 0; i < this.aE.length(); i++) {
                sb.append(this.aE.c(i) + ": " + this.aE.getValue(i) + '\n');
            }
            editor.set(0, sb.toString());
            editor.set(1, this.response);
        }

        private int a(InputStream inputStream) throws IOException {
            String asciiLine = Streams.readAsciiLine(inputStream);
            try {
                return Integer.parseInt(asciiLine);
            } catch (NumberFormatException e) {
                throw new IOException("expected an int but was \"" + asciiLine + "\"");
            }
        }

        public boolean a(URI uri, String str) {
            return this.aC.equals(uri.toString()) && this.aD.equals(str);
        }
    }

    public a$a z() {
        return this.al;
    }

    public void close() throws IOException {
        if (this.av != null) {
            this.av.close();
        }
    }

    public void delete() {
        try {
            a$a enumC0088aZ = z();
            if (enumC0088aZ.equals(a$a.ANDROID_CACHE)) {
                Object objInvoke = Class.forName("android.net.http.HttpResponseCache").getMethod("getInstalled", new Class[0]).invoke(null, new Object[0]);
                if (objInvoke != null) {
                    objInvoke.getClass().getMethod("delete", new Class[0]).invoke(objInvoke, new Object[0]);
                    objInvoke.getClass().getMethod("close", new Class[0]).invoke(objInvoke, new Object[0]);
                }
            } else if (enumC0088aZ.equals(a$a.CUSTOM_CACHE)) {
                this.av.delete();
            }
        } catch (Exception e) {
            if (Log.isLoggable("SessionM.Cache", 3)) {
                Log.d("SessionM.Cache", "android.net.http.HttpResponseCache not available", e);
            }
        }
        this.al = a$a.NO_CACHE;
    }

    public boolean isEnabled() {
        return this.enabled;
    }

    public void setEnabled(boolean z) {
        this.enabled = z;
        if (!z) {
            delete();
        }
    }

    public static void c(Context context) {
        Session.getSession().getSessionCache().a(context);
    }

    public static void d(Context context) {
        e(context);
        c(context);
    }

    public static void e(Context context) {
        Session.getSession().getSessionCache().delete();
    }
}
