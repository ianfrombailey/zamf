package com.chartboost.sdk.impl;

public class z {
    final Object a;
    final String b;

    // proguard removed the original constructor (nothing made these); java needs the final fields assigned
    z() {
        this.a = null;
        this.b = null;
    }

    public String toString() {
        return "{ \"$ref\" : \"" + this.b + "\", \"$id\" : \"" + this.a + "\" }";
    }

    public Object a() {
        return this.a;
    }

    public String b() {
        return this.b;
    }

    public boolean equals(Object o) {
        if (this == o) {
            return true;
        }
        if (o == null || getClass() != o.getClass()) {
            return false;
        }
        z zVar = (z) o;
        if (this.a == null ? zVar.a != null : !this.a.equals(zVar.a)) {
            return false;
        }
        if (this.b != null) {
            if (this.b.equals(zVar.b)) {
                return true;
            }
        } else if (zVar.b == null) {
            return true;
        }
        return false;
    }

    public int hashCode() {
        return ((this.a != null ? this.a.hashCode() : 0) * 31) + (this.b != null ? this.b.hashCode() : 0);
    }
}
