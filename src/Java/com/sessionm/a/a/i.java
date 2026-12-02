package com.sessionm.a.a;

import java.net.URI;
import java.util.Collections;
import java.util.Date;
import java.util.Set;
import java.util.TreeSet;
import java.util.concurrent.TimeUnit;

public final class i {
    public static final String bB = "X-Android-Sent-Millis";
    public static final String bC = "X-Android-Received-Millis";
    private Date bD;
    private Date bE;
    private Date bF;
    private long bG;
    private long bH;
    private boolean bI;
    private boolean bK;
    private boolean bL;
    private String bM;
    private int bN;
    private Set<String> bO;
    private String bP;
    private String bQ;
    private String bR;
    private final URI bi;
    private final e bj;
    private boolean bk;
    private int bq;
    private String br;
    private String bu;
    private int bl = -1;
    private int bJ = -1;

    static int a(i iVar, int i) {
        iVar.bl = i;
        return i;
    }

    static boolean a(i iVar, boolean z) {
        iVar.bk = z;
        return z;
    }

    static int b(i iVar, int i) {
        iVar.bJ = i;
        return i;
    }

    static boolean b(i iVar, boolean z) {
        iVar.bI = z;
        return z;
    }

    static boolean c(i iVar, boolean z) {
        iVar.bK = z;
        return z;
    }

    static boolean d(i iVar, boolean z) {
        iVar.bL = z;
        return z;
    }

    public i(URI uri, e eVar) {
        this.bN = -1;
        this.bO = Collections.emptySet();
        this.bq = -1;
        this.bi = uri;
        this.bj = eVar;
        c.a aVar = new i$1(this);
        for (int i = 0; i < eVar.length(); i++) {
            String strC = eVar.c(i);
            String value = eVar.getValue(i);
            if ("Cache-Control".equalsIgnoreCase(strC)) {
                c.a(value, aVar);
            } else if ("Date".equalsIgnoreCase(strC)) {
                this.bD = d.parse(value);
            } else if ("Expires".equalsIgnoreCase(strC)) {
                this.bF = d.parse(value);
            } else if ("Last-Modified".equalsIgnoreCase(strC)) {
                this.bE = d.parse(value);
            } else if ("ETag".equalsIgnoreCase(strC)) {
                this.bM = value;
            } else if ("Pragma".equalsIgnoreCase(strC)) {
                if (value.equalsIgnoreCase("no-cache")) {
                    this.bk = true;
                }
            } else if ("Age".equalsIgnoreCase(strC)) {
                this.bN = c.p(value);
            } else if ("Vary".equalsIgnoreCase(strC)) {
                if (this.bO.isEmpty()) {
                    this.bO = new TreeSet(String.CASE_INSENSITIVE_ORDER);
                }
                for (String str : value.split(",")) {
                    this.bO.add(str.trim());
                }
            } else if ("Content-Encoding".equalsIgnoreCase(strC)) {
                this.bP = value;
            } else if ("Transfer-Encoding".equalsIgnoreCase(strC)) {
                this.br = value;
            } else if ("Content-Length".equalsIgnoreCase(strC)) {
                try {
                    this.bq = Integer.parseInt(value);
                } catch (NumberFormatException e) {
                }
            } else if ("Connection".equalsIgnoreCase(strC)) {
                this.bu = value;
            } else if ("Proxy-Authenticate".equalsIgnoreCase(strC)) {
                this.bQ = value;
            } else if ("WWW-Authenticate".equalsIgnoreCase(strC)) {
                this.bR = value;
            } else if ("X-Android-Sent-Millis".equalsIgnoreCase(strC)) {
                this.bG = Long.parseLong(value);
            } else if ("X-Android-Received-Millis".equalsIgnoreCase(strC)) {
                this.bH = Long.parseLong(value);
            }
        }
    }

    public boolean af() {
        return "gzip".equalsIgnoreCase(this.bP);
    }

    public void ag() {
        this.bP = null;
        this.bj.s("Content-Encoding");
    }

    public boolean isChunked() {
        return "chunked".equalsIgnoreCase(this.br);
    }

    public boolean N() {
        return "close".equalsIgnoreCase(this.bu);
    }

    public URI O() {
        return this.bi;
    }

    public e P() {
        return this.bj;
    }

    public Date ah() {
        return this.bD;
    }

    public Date ai() {
        return this.bE;
    }

    public Date aj() {
        return this.bF;
    }

    public boolean Q() {
        return this.bk;
    }

    public boolean ak() {
        return this.bI;
    }

    public int R() {
        return this.bl;
    }

    public int al() {
        return this.bJ;
    }

    public boolean am() {
        return this.bK;
    }

    public boolean an() {
        return this.bL;
    }

    public String ao() {
        return this.bM;
    }

    public Set<String> ap() {
        return this.bO;
    }

    public String getContentEncoding() {
        return this.bP;
    }

    public int getContentLength() {
        return this.bq;
    }

    public String Y() {
        return this.bu;
    }

    public String aq() {
        return this.bQ;
    }

    public String ar() {
        return this.bR;
    }

    public void a(long j, long j2) {
        this.bG = j;
        this.bj.c("X-Android-Sent-Millis", Long.toString(j));
        this.bH = j2;
        this.bj.c("X-Android-Received-Millis", Long.toString(j2));
    }

    private long c(long j) {
        long jMax = this.bD != null ? Math.max(0L, this.bH - this.bD.getTime()) : 0L;
        if (this.bN != -1) {
            jMax = Math.max(jMax, TimeUnit.SECONDS.toMillis(this.bN));
        }
        return jMax + (this.bH - this.bG) + (j - this.bH);
    }

    private long as() {
        if (this.bl != -1) {
            return TimeUnit.SECONDS.toMillis(this.bl);
        }
        if (this.bF != null) {
            long time = this.bF.getTime() - (this.bD != null ? this.bD.getTime() : this.bH);
            if (time <= 0) {
                time = 0;
            }
            return time;
        }
        if (this.bE == null || this.bi.getRawQuery() != null) {
            return 0L;
        }
        long time2 = (this.bD != null ? this.bD.getTime() : this.bG) - this.bE.getTime();
        if (time2 > 0) {
            return time2 / 10;
        }
        return 0L;
    }

    public boolean a(g gVar) {
        int responseCode = this.bj.getResponseCode();
        if (responseCode == 200 || responseCode == 203 || responseCode == 300 || responseCode == 301 || responseCode == 410) {
            return (!gVar.V() || this.bK || this.bL || this.bJ != -1) && !this.bI;
        }
        return false;
    }

    public boolean at() {
        return this.bO.contains("*");
    }

    public j a(long j, g gVar) {
        long millis = 0;
        if (!a(gVar)) {
            return com.sessionm.a.a.j.NETWORK;
        }
        if (gVar.Q() || gVar.ae()) {
            return com.sessionm.a.a.j.NETWORK;
        }
        long jC = c(j);
        long jAs = as();
        if (gVar.R() != -1) {
            jAs = Math.min(jAs, TimeUnit.SECONDS.toMillis(gVar.R()));
        }
        long millis2 = gVar.T() != -1 ? TimeUnit.SECONDS.toMillis(gVar.T()) : 0L;
        if (!this.bL && gVar.S() != -1) {
            millis = TimeUnit.SECONDS.toMillis(gVar.S());
        }
        if (!this.bk && millis2 + jC < jAs + millis) {
            return com.sessionm.a.a.j.CACHE;
        }
        if (this.bE != null) {
            gVar.a(this.bE);
        } else if (this.bD != null) {
            gVar.a(this.bD);
        }
        if (this.bM != null) {
            gVar.y(this.bM);
        }
        return gVar.ae() ? com.sessionm.a.a.j.CONDITIONAL_CACHE : com.sessionm.a.a.j.NETWORK;
    }

    public boolean a(i iVar) {
        if (iVar.bj.getResponseCode() == 304) {
            return true;
        }
        return (this.bE == null || iVar.bE == null || iVar.bE.getTime() >= this.bE.getTime()) ? false : true;
    }

    public i b(i iVar) {
        e eVar = new e();
        for (int i = 0; i < this.bj.length(); i++) {
            String strC = this.bj.c(i);
            String value = this.bj.getValue(i);
            if ((!strC.equals("Warning") || !value.startsWith("1")) && (!z(strC) || iVar.bj.get(strC) == null)) {
                eVar.c(strC, value);
            }
        }
        for (int i2 = 0; i2 < iVar.bj.length(); i2++) {
            String strC2 = iVar.bj.c(i2);
            if (z(strC2)) {
                eVar.c(strC2, iVar.bj.getValue(i2));
            }
        }
        return new i(this.bi, eVar);
    }

    private static boolean z(String str) {
        return (str.equalsIgnoreCase("Connection") || str.equalsIgnoreCase("Keep-Alive") || str.equalsIgnoreCase("Proxy-Authenticate") || str.equalsIgnoreCase("Proxy-Authorization") || str.equalsIgnoreCase("TE") || str.equalsIgnoreCase("Trailers") || str.equalsIgnoreCase("Transfer-Encoding") || str.equalsIgnoreCase("Upgrade")) ? false : true;
    }
}
