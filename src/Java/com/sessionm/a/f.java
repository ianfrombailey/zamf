package com.sessionm.a;

import android.net.Uri;
import android.util.Base64;
import android.util.Log;
import com.sessionm.core.Config;
import com.sessionm.core.Session;
import com.sessionm.core.StatsCollector;
import com.sessionm.json.JSONObject;
import java.io.Serializable;
import java.net.URI;
import java.net.URISyntaxException;
import java.net.URLEncoder;
import java.security.InvalidKeyException;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.UUID;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;
import org.json.JSONArray;

public class f extends com.sessionm.a.c implements Serializable {
    private static final String TAG = "SessionM.Request";
    private static final long serialVersionUID = 5724977901695201545L;
    private String A;
    private Map<String, List<String>> B;
    JSONObject C;
    private String achievementId;
    private String apiKey;
    private final d h;
    private final Object i;
    private final String j;
    private String k;
    private b l;
    private g m;
    private com.sessionm.a.a.h o;
    private Map<String, List<String>> p;
    private Throwable q;
    private int r;
    private com.sessionm.a.b s;
    private boolean t;
    private long u;
    private long v;
    private c x;
    private String y;
    private long z;
    private static final List<g> n = Collections.synchronizedList(new ArrayList());
    private static final long w = System.currentTimeMillis();
    private static final char[] D = {'g', 'R', 157, 'l', 180, 'w', 252, 239, 26, ')', 11, 170, 207, 196, 222, 193, ']', 153, 134, 'z', 172, 'Q', 206, 159, 194, 172, 27, 29, 'E', 'G', 193, 240, '=', '6', 185, 205, 'N', 'm', 22, '8', 163, 5, 1, 208, '2', 149, '=', '!', 146, 179, 128, 195, 177, 246, 's', 242, '[', 167, 19, ',', '#', 'k', 'n', 166, 'D', 218, 238, 153, 16, 21, 'k', 'O', 16, 233, 180, 238, 185, 230, 154, 135, 154, '\\', 'e', 25, 'D', 201, 227, 204, 233, 'j', 242, 127, 254, '[', 'u', 'd', '8', '{', 'V', 166, 'u', 11, 162, '*', 6, '6', 'o', 163, '4', 214, 216, 'B', 30, '\t', ')', 'z', '\r', '5', 'W', '+', '=', 206, 236, 217, 239, 'R', 138, 178, 'K', 16, 221, 230, 133, 163, 214, 'a', '5', '\'', 147, '-', 170, 221, 209, 248, 162, 20, 221, 203, 128, ';', 224, 'O', 197, 192, 203, '=', 175, 134, 253, 'l', '%', 'R', 21, '~', 'x', 191, 197, 21, 196, 192, 186, 205, 'T', '(', 223, 'Z', 186, 'L', '}', '|', '?', 'c', 234, 24, 17, 'v', 151, 155, 4, 139, 176, 198, 27, 214, 147, 177, 206, ']', 184, 191, 211, 158, 153, 251, 247, '\r', 'n', '6', '-', 163, 'g', 'F', 165, ')', 'F', '3', 141, 19, 184, 0, 141, 186, 'g', 230, '-', 224, '\t', 239, 157, 'O', 223, 143, 31, 158, 'w', ')', 154, ':', 't', 'N', 130, 213, 225, '7', '_', 212, 'v', '?', 132, '<', 150, 2, 179, '%', 215, 210, 210, 'g', 'Y', 17, 205, 129, 'X', 202, 201, 'g', '9', 144, 29, 'P', '\b', ')', '}', 182, 167, 147, 254, 252, '!', 166, 130, '!', 25, 146, 240, 'Z', 25, 141, 'j', 143, 146, 203, 't', 205, 231, 203, 197, 'X', 193, 'm', 158, 188, 216, '%', 211, '\f', 199, 239, 'B', 'E', 'I', 208, 'e', '\r', 4, 0, 23, 132, 222, '\n', '\\', 138, 172, 11, '&', 'h', 214, 226, 'E', '2', 184, 'k', 160, 187, 229, 177, 184, 198, 127, 170, 138, 'Y', 193, 132, '\b', 174, 'F', 214, 'U', 'v', '@', 226, 147, '7', '>', 140, 'r', 236, 17, 212, 'L', 22, 'L', 'g', 204, 204, 166, 204, 127, 220, '\b', 'A', 11, 'd', 193, 155, '<', 130, 206, 'K', 164, 'm', 141, 207, '+', 129, '3', 222, 239, 255, 5, 'X', 221, 132, 225, 248, 244, 171, 'H', 209, 'm', 'w', 182, 154, 139, 'Z', 'g', 151, 231, 135, 231, 28, '3', 236, 195, 195, 139, 190, '$', 249, ':', '{', 164, '*', 'F', 164, 148, 7, 16, 221, '/', 244, 249, '\t', 7, 11, '<', '_', 173, 225, 183, 149, 18, 152, 158, 181, 'L', 174, 'x', 244, 'b', 'R', 217, 187, 190, 213, 244, 'u', 'e', 'u', '|', '8', 161, 17, '`', '#', 229, 'S', 133, 162, 252, 5, 31, 'l', 'G', '<', 254, 'V', 168, 2, 127, 3, 138, '1', 213, 'K', 212, 'x', 136, 144, 178, 160, '\'', '{', '-', 182, 219, '<', 236, ',', 'f', 166, 19, 'k', 229, '`', 17, 'G', 23, '.', 20, 18};

    public enum b {
        POST,
        GET,
        DELETE,
        PUT,
        GENERIC;

        // proguard renamed valueOf / values; javac still makes its own pair.
        public static b k(String str) {
            return (b) Enum.valueOf(b.class, str);
        }

        public static b[] u() {
            return values();
        }
    }

    public enum c {
        LOW,
        NORMAL,
        HIGH;

        // proguard renamed valueOf / values; javac still makes its own pair.
        public static c l(String str) {
            return (c) Enum.valueOf(c.class, str);
        }

        public static c[] v() {
            return values();
        }
    }

    public enum d {
        SESSION_START("/v%s/apps/%s/session.json", b.POST, 30000),
        ACTION("/v%s/events.json", b.POST),
        SESSION_END("/v%s/session.json", b.POST, 5000),
        CONTENT("", b.GET),
        ERROR("/v%s/apps/%s/errors.json", b.POST),
        DELIVERED("/v%s/apps/%s/bugs/delivered.json", b.GET),
        CLAIM("/v%s/apps/%s/awards/%s/ads", b.GET),
        GENERIC("", b.GENERIC),
        OPT_IN_OUT("/optout.json", b.PUT),
        CPI("/transactions", b.POST);

        // proguard renamed valueOf / values; javac still makes its own pair.
        public static d m(String str) {
            return (d) Enum.valueOf(d.class, str);
        }

        public static d[] w() {
            return values();
        }

        private final String ad;
        private final int ae;
        private final b l;

        static b a(d dVar) {
            return dVar.l;
        }

        d(String str, b bVar) {
            this.ad = str;
            this.l = bVar;
            this.ae = -1;
        }

        d(String str, b bVar, int i) {
            this.ad = str;
            this.l = bVar;
            this.ae = i;
        }

        b k() {
            return this.l;
        }

        String getUrl() {
            return this.ad;
        }

        int getTimeout() {
            return this.ae;
        }
    }

    public enum a {
        CACHE_CONTROL("Cache-Control"),
        USER_AGENT("User-Agent"),
        SET_COOKIE("Set-Cookie");

        // proguard renamed valueOf / values; javac still makes its own pair.
        public static a j(String str) {
            return (a) Enum.valueOf(a.class, str);
        }

        public static a[] t() {
            return values();
        }

        private final String key;

        a(String str) {
            this.key = str;
        }

        public String getKey() {
            return this.key;
        }
    }

    public f(d dVar) {
        this(dVar, (Object[]) null);
    }

    public f(d dVar, Object... objArr) {
        this.x = c.NORMAL;
        this.B = new HashMap();
        if (dVar == null) {
            throw new NullPointerException("Request type is null");
        }
        this.h = dVar;
        if (this.h.equals(d.CLAIM)) {
            this.apiKey = (String) objArr[0];
            this.achievementId = (String) objArr[1];
            this.i = null;
        } else if (this.h.equals(d.SESSION_START) || this.h.equals(d.DELIVERED) || this.h.equals(d.ERROR)) {
            this.i = objArr[0];
            this.apiKey = (String) objArr[1];
        } else if (objArr != null && objArr.length > 0) {
            this.i = objArr[0];
        } else {
            this.i = null;
        }
        this.j = UUID.randomUUID().toString();
    }

    public f(String str, d dVar, Object... objArr) {
        this(dVar, objArr);
        if (str == null && dVar != d.CONTENT) {
            throw new NullPointerException("Request URL is null for non-content request");
        }
        this.k = str;
    }

    public f(String str, String str2, Object... objArr) {
        this(d.GENERIC, objArr);
        this.k = str;
        if (str2.equalsIgnoreCase("GET")) {
            this.l = b.GET;
            return;
        }
        if (str2.equalsIgnoreCase("POST")) {
            this.l = b.POST;
        } else if (str2.equalsIgnoreCase("PUT")) {
            this.l = b.PUT;
        } else if (str2.equalsIgnoreCase("DELETE")) {
            this.l = b.DELETE;
        }
    }

    public c e() {
        return this.x;
    }

    public void a(c cVar) {
        this.x = cVar;
    }

    public void a(boolean z) {
        this.t = z;
    }

    public boolean f() {
        return this.t;
    }

    public void a(com.sessionm.a.b bVar) {
        this.s = bVar;
    }

    public void a(g gVar) {
        this.m = gVar;
    }

    public String getID() {
        return this.j;
    }

    public d g() {
        return this.h;
    }

    public Throwable h() {
        return this.q;
    }

    public String getUrl() {
        return this.k;
    }

    public boolean i() {
        return this.r >= 200 && this.r < 300;
    }

    private void reset() {
        this.o = null;
        this.p = null;
        this.q = null;
        this.r = 0;
        this.v = 0L;
    }

    public void send() {
        String strA;
        String str;
        reset();
        Config config = Config.getInstance();
        String value = config.getValue("api.server.url");
        if (this.k == null) {
            if (this.h.equals(d.CPI)) {
                value = config.getValue("ads.server.url");
            }
            this.k = String.format("%s%s", value, r());
        }
        b bVarA = d.a(this.h).equals(b.GENERIC) ? this.l : d.a(this.h);
        if (this.i == null) {
            strA = "";
        } else {
            try {
                strA = a(this.i);
            } catch (Exception e) {
                Log.e("SessionM.Request", "Error parsing request parameters. Bailing out of request.");
                a((com.sessionm.a.a.h) null, e, 0, null);
                return;
            }
        }
        if (this.h == d.CONTENT || !g(this.k)) {
            str = strA;
        } else {
            if (bVarA == b.GET || bVarA == b.DELETE) {
                try {
                    URI uri = new URI(this.k);
                    if (uri.getQuery() != null) {
                        if (strA.equals("")) {
                            strA = uri.getQuery();
                        } else {
                            strA = strA + "&" + uri.getQuery();
                        }
                    }
                } catch (URISyntaxException e2) {
                    Log.e("SessionM.Request", "Invalid URL", e2);
                    a((com.sessionm.a.a.h) null, e2, 0, null);
                    return;
                }
            }
            strA = e(strA);
            if (!this.h.equals(d.CPI) && !this.h.equals(d.CONTENT)) {
                strA = f(strA);
            }
            String strA2 = a(this.k, bVarA, strA);
            if (strA2 != null) {
                str = strA + "&sig=" + strA2;
            } else {
                str = strA;
            }
        }
        if (this.h != d.CONTENT && (bVarA == b.GET || bVarA == b.DELETE)) {
            this.k = String.format("%s?%s", this.k, str);
        }
        if (this.s == null) {
            this.s = Session.getSession().getHttpClient();
        }
        this.u = System.currentTimeMillis();
        a(a.USER_AGENT.getKey(), String.format("%s SessionM Android SDK", System.getProperties().getProperty("http.agent")));
        this.s.a(this.k, bVarA.toString(), str, this, this.t, this.x.ordinal(), this.B, this.h.getTimeout());
    }

    private static byte[] a(char[] cArr) {
        byte[] bArr = new byte[cArr.length];
        for (int i = 0; i < bArr.length; i++) {
            bArr[i] = (byte) cArr[i];
        }
        return bArr;
    }

    private String c(String str) throws NoSuchAlgorithmException, InvalidKeyException {
        if (str == null) {
            return null;
        }
        SecretKeySpec secretKeySpec = new SecretKeySpec(a(D), "HmacSHA256");
        byte[] bytes = str.getBytes();
        Mac mac = Mac.getInstance("HmacSHA256");
        mac.init(secretKeySpec);
        return Base64.encodeToString(mac.doFinal(bytes), 10);
    }

    private String a(String str, b bVar, String str2) {
        Uri uri = Uri.parse(str);
        String encodedPath = uri.getEncodedPath() == null ? "" : uri.getEncodedPath();
        Session session = Session.getSession();
        String apiKey = session.getApiKey();
        String sessionId = session.getSessionId();
        if (sessionId == null) {
            sessionId = "";
        }
        String str3 = String.format(Locale.US, "%s%s%s%s%s%s", bVar.toString().toUpperCase(Locale.US), Config.getInstance().getServerURL(), encodedPath, d(str2), apiKey, sessionId);
        if (Log.isLoggable("SessionM.Signing", 3)) {
            Log.d("SessionM.Signing", String.format("Plaintext: %s", str3));
        }
        try {
            return c(str3);
        } catch (Throwable th) {
            Log.e("SessionM.Request", "Exception generating request parameters", th);
            return null;
        }
    }

    private String d(String str) {
        String[] strArrSplit = str.split("&");
        Arrays.sort(strArrSplit, new f$1(this));
        return a("&", strArrSplit);
    }

    private String a(String str, String[] strArr) {
        if (strArr.length == 0) {
            return "";
        }
        StringBuffer stringBuffer = new StringBuffer();
        stringBuffer.append(strArr[0]);
        for (int i = 1; i < strArr.length; i++) {
            stringBuffer.append(str);
            stringBuffer.append(strArr[i]);
        }
        return stringBuffer.toString();
    }

    private String a(Object obj) throws Exception {
        return a(obj, (String) null);
    }

    private String a(Object obj, String str) throws Exception {
        int i = 0;
        if (obj instanceof JSONObject) {
            return a(((JSONObject) obj).toJSONObject(), str);
        }
        if (obj instanceof org.json.JSONObject) {
            org.json.JSONObject jSONObject = (org.json.JSONObject) obj;
            String[] strArr = new String[jSONObject.length()];
            Iterator<String> itKeys = jSONObject.keys();
            while (itKeys.hasNext()) {
                String string = itKeys.next().toString();
                String strEncode = str != null ? str + "[" + URLEncoder.encode(string, "UTF-8") + "]" : URLEncoder.encode(string, "UTF-8");
                Object obj2 = jSONObject.get(string);
                if (jSONObject.isNull(string)) {
                    obj2 = null;
                }
                strArr[i] = a(obj2, strEncode);
                i++;
            }
            return a("&", strArr);
        }
        if (obj instanceof HashMap) {
            HashMap map = (HashMap) obj;
            String[] strArr2 = new String[map.size()];
            Iterator it = map.keySet().iterator();
            while (it.hasNext()) {
                String string2 = it.next().toString();
                strArr2[i] = a(map.get(string2), str != null ? str + "[" + URLEncoder.encode(string2, "UTF-8") + "]" : URLEncoder.encode(string2, "UTF-8"));
                i++;
            }
            return a("&", strArr2);
        }
        if (obj instanceof JSONArray) {
            JSONArray jSONArray = (JSONArray) obj;
            String[] strArr3 = new String[jSONArray.length()];
            while (i < jSONArray.length()) {
                strArr3[i] = a(jSONArray.get(i), str + "[]");
                i++;
            }
            return a("&", strArr3);
        }
        if (obj instanceof Object[]) {
            Object[] objArr = (Object[]) obj;
            String[] strArr4 = new String[objArr.length];
            while (i < objArr.length) {
                strArr4[i] = a(objArr[i], str + "[]");
                i++;
            }
            return a("&", strArr4);
        }
        if (str != null) {
            return obj != null ? str + "=" + URLEncoder.encode(obj.toString(), "UTF-8") : str + "=";
        }
        return obj.toString();
    }

    private String e(String str) {
        long jCurrentTimeMillis = System.currentTimeMillis();
        if (str.equals("")) {
            return "z=" + jCurrentTimeMillis;
        }
        if (str.indexOf("&z=") < 0 && !str.startsWith("z=")) {
            return str + "&z=" + jCurrentTimeMillis;
        }
        return str;
    }

    private String f(String str) {
        if (o() != null) {
            String str2 = String.format(Locale.US, "lu=%s&lm=%s&lt=%d&rc=%d", o(), q(), Long.valueOf(p()), Integer.valueOf(Session.getSession().getAndIncrementRequestCount()));
            return (str == null || str.equals("")) ? str2 : String.format("%s&%s", str, str2);
        }
        return str;
    }

    private boolean g(String str) {
        return str.startsWith(Config.getInstance().getServerURL()) || str.startsWith(Config.getInstance().getAdsUrl());
    }

    public com.sessionm.a.a.h j() {
        return this.o;
    }

    @Override
    public void c() {
        if (this.m != null) {
            this.m.onRequestSent(this);
        }
        synchronized (n) {
            Iterator<g> it = n.iterator();
            while (it.hasNext()) {
                it.next().onRequestSent(this);
            }
        }
    }

    @Override
    public void a(com.sessionm.a.a.h hVar, Throwable th, int i, Map<String, List<String>> map) {
        this.o = hVar;
        this.q = th;
        this.r = i;
        this.p = map;
        this.v = System.currentTimeMillis();
        if (th == null && this.h == d.SESSION_START) {
            this.s.a();
        }
        if (this.m != null) {
            this.m.onReplyReceived(this);
        }
        synchronized (n) {
            Iterator<g> it = n.iterator();
            while (it.hasNext()) {
                it.next().onReplyReceived(this);
            }
        }
        StatsCollector.collectStatsForRequest(this);
    }

    public int getStatusCode() {
        return this.r;
    }

    public b k() {
        return this.l != null ? this.l : this.h.k();
    }

    public List<String> a(a aVar) {
        if (this.p == null) {
            return null;
        }
        return com.sessionm.a.a.f.a(this.p, aVar.getKey());
    }

    public String l() {
        if (this.i != null) {
            return this.i.toString();
        }
        return null;
    }

    public long m() {
        if (this.u <= 0 || this.v <= 0) {
            return -1L;
        }
        return this.v - this.u;
    }

    public String toString() {
        return "<Request " + g() + (this.k != null ? ", " + this.k : "") + (this.i != null ? ", " + this.i : "") + ">";
    }

    public static void b(g gVar) {
        n.add(gVar);
    }

    public static void c(g gVar) {
        n.remove(gVar);
    }

    public long n() {
        return w;
    }

    public String o() {
        return this.y;
    }

    public void h(String str) {
        this.y = str;
    }

    public long p() {
        return this.z;
    }

    public void a(long j) {
        this.z = j;
    }

    public String q() {
        return this.A;
    }

    public void i(String str) {
        this.A = str;
    }

    public void a(String str, String str2) {
        if (this.B.get(str) == null) {
            this.B.put(str, new ArrayList());
        }
        this.B.get(str).add(str2);
    }

    public String r() {
        String url = null;
        String value = Config.getInstance().getValue("api.version");
        if (this.h == d.SESSION_START) {
            url = String.format(this.h.getUrl(), value, this.apiKey);
        } else if (this.h == d.DELIVERED) {
            url = String.format(this.h.getUrl(), value, this.apiKey);
        } else if (this.h == d.CLAIM) {
            url = String.format(this.h.getUrl(), value, this.apiKey, this.achievementId);
        } else if (this.h == d.SESSION_END) {
            url = String.format(this.h.getUrl(), value);
        } else if (this.h == d.ACTION) {
            url = String.format(this.h.getUrl(), value);
        } else if (this.h == d.ERROR) {
            url = String.format(this.h.getUrl(), value, this.apiKey);
        } else if (this.h == d.OPT_IN_OUT) {
            url = this.h.getUrl();
        } else if (this.h == d.CPI) {
            url = this.h.getUrl();
        }
        if (url == null) {
            try {
                return new URI(this.k).getPath();
            } catch (URISyntaxException e) {
                if (Log.isLoggable("SessionM.Request", 6)) {
                    Log.e("SessionM.Request", "invalid uri: " + this.k, e);
                    return url;
                }
                return url;
            }
        }
        return url;
    }

    public JSONObject s() {
        if (this.C == null) {
            String strB = j() != null ? j().B() : null;
            if (strB == null || strB.length() == 0) {
                return null;
            }
            this.C = JSONObject.create(strB);
            if (this.C == null && this.q == null && i() && !this.h.equals(d.SESSION_END)) {
                Log.e("SessionM.Request", "Unable to parse JSON response: " + j());
            }
        }
        return this.C;
    }
}
