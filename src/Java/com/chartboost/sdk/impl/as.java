package com.chartboost.sdk.impl;

import java.io.Serializable;
import java.util.Date;

public class as implements Serializable, Comparable {
    static final boolean a = Boolean.getBoolean("DEBUG.DBTIMESTAMP");
    final int b;
    final Date c;

    // assigned here so javac keeps the field reads (an initializer would make b a constant)
    public as() {
        this.b = 0;
        this.c = null;
    }

    @Override
    public int compareTo(Object obj) {
        return a((as) obj);
    }

    public int a() {
        if (this.c == null) {
            return 0;
        }
        return (int) (this.c.getTime() / 1000);
    }

    public int b() {
        return this.b;
    }

    public String toString() {
        return "TS time:" + this.c + " inc:" + this.b;
    }

    public int a(as asVar) {
        return a() != asVar.a() ? a() - asVar.a() : b() - asVar.b();
    }

    public int hashCode() {
        return ((this.b + 31) * 31) + a();
    }

    public boolean equals(Object obj) {
        if (obj == this) {
            return true;
        }
        if (!(obj instanceof as)) {
            return false;
        }
        as asVar = (as) obj;
        return a() == asVar.a() && b() == asVar.b();
    }
}
