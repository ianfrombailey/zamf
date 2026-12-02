package com.sessionm.a.a;

import java.net.URI;
import java.util.Date;
import java.util.List;
import java.util.Map;

public final class g {
    private final URI bi;
    private final e bj;
    private boolean bk;
    private int bl = -1;
    private int bm = -1;
    private int bn = -1;
    private boolean bo;
    private boolean bp;
    private int bq;
    private String br;
    private String bs;
    private String bt;
    private String bu;
    private String bv;
    private String bw;
    private String bx;
    private String by;
    private String bz;

    static int a(g gVar, int i) {
        gVar.bl = i;
        return i;
    }

    static boolean a(g gVar, boolean z) {
        gVar.bk = z;
        return z;
    }

    static int b(g gVar, int i) {
        gVar.bm = i;
        return i;
    }

    static boolean b(g gVar, boolean z) {
        gVar.bo = z;
        return z;
    }

    static int c(g gVar, int i) {
        gVar.bn = i;
        return i;
    }

    public g(URI uri, e eVar) {
        this.bq = -1;
        this.bi = uri;
        this.bj = eVar;
        c.a aVar = new g$1(this);
        for (int i = 0; i < eVar.length(); i++) {
            String strC = eVar.c(i);
            String value = eVar.getValue(i);
            if ("Cache-Control".equalsIgnoreCase(strC)) {
                c.a(value, aVar);
            } else if ("Pragma".equalsIgnoreCase(strC)) {
                if (value.equalsIgnoreCase("no-cache")) {
                    this.bk = true;
                }
            } else if ("If-None-Match".equalsIgnoreCase(strC)) {
                this.by = value;
            } else if ("If-Modified-Since".equalsIgnoreCase(strC)) {
                this.bx = value;
            } else if ("Authorization".equalsIgnoreCase(strC)) {
                this.bp = true;
            } else if ("Content-Length".equalsIgnoreCase(strC)) {
                try {
                    this.bq = Integer.parseInt(value);
                } catch (NumberFormatException e) {
                }
            } else if ("Transfer-Encoding".equalsIgnoreCase(strC)) {
                this.br = value;
            } else if ("User-Agent".equalsIgnoreCase(strC)) {
                this.bs = value;
            } else if ("Host".equalsIgnoreCase(strC)) {
                this.bt = value;
            } else if ("Connection".equalsIgnoreCase(strC)) {
                this.bu = value;
            } else if ("Accept-Encoding".equalsIgnoreCase(strC)) {
                this.bv = value;
            } else if ("Content-Type".equalsIgnoreCase(strC)) {
                this.bw = value;
            } else if ("Proxy-Authorization".equalsIgnoreCase(strC)) {
                this.bz = value;
            }
        }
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

    public boolean Q() {
        return this.bk;
    }

    public int R() {
        return this.bl;
    }

    public int S() {
        return this.bm;
    }

    public int T() {
        return this.bn;
    }

    public boolean U() {
        return this.bo;
    }

    public boolean V() {
        return this.bp;
    }

    public int getContentLength() {
        return this.bq;
    }

    public String W() {
        return this.br;
    }

    public String X() {
        return this.bs;
    }

    public String getHost() {
        return this.bt;
    }

    public String Y() {
        return this.bu;
    }

    public String Z() {
        return this.bv;
    }

    public String getContentType() {
        return this.bw;
    }

    public String aa() {
        return this.bx;
    }

    public String ab() {
        return this.by;
    }

    public String ac() {
        return this.bz;
    }

    public void ad() {
        if (this.br != null) {
            this.bj.s("Transfer-Encoding");
        }
        this.bj.c("Transfer-Encoding", "chunked");
        this.br = "chunked";
    }

    public void e(int i) {
        if (this.bq != -1) {
            this.bj.s("Content-Length");
        }
        this.bj.c("Content-Length", Integer.toString(i));
        this.bq = i;
    }

    public void setUserAgent(String str) {
        if (this.bs != null) {
            this.bj.s("User-Agent");
        }
        this.bj.c("User-Agent", str);
        this.bs = str;
    }

    public void v(String str) {
        if (this.bt != null) {
            this.bj.s("Host");
        }
        this.bj.c("Host", str);
        this.bt = str;
    }

    public void w(String str) {
        if (this.bu != null) {
            this.bj.s("Connection");
        }
        this.bj.c("Connection", str);
        this.bu = str;
    }

    public void x(String str) {
        if (this.bv != null) {
            this.bj.s("Accept-Encoding");
        }
        this.bj.c("Accept-Encoding", str);
        this.bv = str;
    }

    public void setContentType(String str) {
        if (this.bw != null) {
            this.bj.s("Content-Type");
        }
        this.bj.c("Content-Type", str);
        this.bw = str;
    }

    public void a(Date date) {
        if (this.bx != null) {
            this.bj.s("If-Modified-Since");
        }
        String str = d.format(date);
        this.bj.c("If-Modified-Since", str);
        this.bx = str;
    }

    public void y(String str) {
        if (this.by != null) {
            this.bj.s("If-None-Match");
        }
        this.bj.c("If-None-Match", str);
        this.by = str;
    }

    public boolean ae() {
        return (this.bx == null && this.by == null) ? false : true;
    }

    public void c(Map<String, List<String>> map) {
        for (Map.Entry<String, List<String>> entry : map.entrySet()) {
            String key = entry.getKey();
            if ("Cookie".equalsIgnoreCase(key) || "Cookie2".equalsIgnoreCase(key)) {
                this.bj.a(key, entry.getValue());
            }
        }
    }
}
