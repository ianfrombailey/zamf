package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.location.Geofence;

public class cf implements ae, Geofence {
    public static final cg CREATOR = new cg();
    private final int T;
    private final long eQ;
    private final String es;
    private final int et;
    private final short ev;
    private final double ew;
    private final double ex;
    private final float ey;

    public cf(int i, String str, int i2, short s, double d, double d2, float f, long j) {
        w(str);
        b(f);
        a(d, d2);
        int iK = K(i2);
        this.T = i;
        this.ev = s;
        this.es = str;
        this.ew = d;
        this.ex = d2;
        this.ey = f;
        this.eQ = j;
        this.et = iK;
    }

    public cf(String str, int i, short s, double d, double d2, float f, long j) {
        this(1, str, i, s, d, d2, f, j);
    }

    private static int K(int i) {
        int i2 = i & 3;
        if (i2 == 0) {
            throw new IllegalArgumentException("No supported transition specified: " + i);
        }
        return i2;
    }

    private static String L(int i) {
        switch (i) {
            case 1:
                return "CIRCLE";
            default:
                return null;
        }
    }

    private static void a(double d, double d2) {
        if (d > 90.0d || d < -90.0d) {
            throw new IllegalArgumentException("invalid latitude: " + d);
        }
        if (d2 > 180.0d || d2 < -180.0d) {
            throw new IllegalArgumentException("invalid longitude: " + d2);
        }
    }

    private static void b(float f) {
        if (f <= 0.0f) {
            throw new IllegalArgumentException("invalid radius: " + f);
        }
    }

    public static cf c(byte[] bArr) {
        Parcel parcelObtain = Parcel.obtain();
        parcelObtain.unmarshall(bArr, 0, bArr.length);
        parcelObtain.setDataPosition(0);
        cf cfVarT = CREATOR.t(parcelObtain);
        parcelObtain.recycle();
        return cfVarT;
    }

    private static void w(String str) {
        if (str == null || str.length() > 100) {
            throw new IllegalArgumentException("requestId is null or too long: " + str);
        }
    }

    public short aA() {
        return this.ev;
    }

    public float aB() {
        return this.ey;
    }

    public int aC() {
        return this.et;
    }

    @Override
    public int describeContents() {
        cg cgVar = CREATOR;
        return 0;
    }

    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj != null && (obj instanceof cf)) {
            cf cfVar = (cf) obj;
            return this.ey == cfVar.ey && this.ew == cfVar.ew && this.ex == cfVar.ex && this.ev == cfVar.ev;
        }
        return false;
    }

    public long getExpirationTime() {
        return this.eQ;
    }

    public double getLatitude() {
        return this.ew;
    }

    public double getLongitude() {
        return this.ex;
    }

    @Override
    public String getRequestId() {
        return this.es;
    }

    public int hashCode() {
        long jDoubleToLongBits = Double.doubleToLongBits(this.ew);
        long jDoubleToLongBits2 = Double.doubleToLongBits(this.ex);
        return ((((((((((int) (jDoubleToLongBits ^ (jDoubleToLongBits >>> 32))) + 31) * 31) + ((int) (jDoubleToLongBits2 ^ (jDoubleToLongBits2 >>> 32)))) * 31) + Float.floatToIntBits(this.ey)) * 31) + this.ev) * 31) + this.et;
    }

    public String toString() {
        return String.format("Geofence[%s id:%s transitions:%d %.6f, %.6f %.0fm, @%d]", L(this.ev), this.es, Integer.valueOf(this.et), Double.valueOf(this.ew), Double.valueOf(this.ex), Float.valueOf(this.ey), Long.valueOf(this.eQ));
    }

    public int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel parcel, int flags) {
        cg cgVar = CREATOR;
        cg.a(this, parcel, flags);
    }
}
