package com.chartboost.sdk.impl;

import java.io.Serializable;
import java.lang.management.ManagementFactory;
import java.net.NetworkInterface;
import java.nio.ByteBuffer;
import java.util.Enumeration;
import java.util.Random;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.logging.Level;
import java.util.logging.Logger;

public class ay implements Serializable, Comparable {
    static final Logger a = Logger.getLogger("org.bson.ObjectId");
    private static AtomicInteger f = new AtomicInteger(new Random().nextInt());
    private static final int g;
    final int b;
    final int c;
    final int d;
    boolean e;

    @Override
    public int compareTo(Object obj) {
        return a((ay) obj);
    }

    static {
        int iNextInt;
        int iHashCode;
        try {
            try {
                StringBuilder sb = new StringBuilder();
                Enumeration<NetworkInterface> networkInterfaces = NetworkInterface.getNetworkInterfaces();
                while (networkInterfaces.hasMoreElements()) {
                    sb.append(networkInterfaces.nextElement().toString());
                }
                iNextInt = sb.toString().hashCode() << 16;
            } catch (Exception e) {
                throw new RuntimeException(e);
            }
        } catch (Throwable th) {
            a.log(Level.WARNING, th.getMessage(), th);
            iNextInt = new Random().nextInt() << 16;
        }
        a.fine("machine piece post: " + Integer.toHexString(iNextInt));
        int iNextInt2 = new Random().nextInt();
        try {
            iHashCode = ManagementFactory.getRuntimeMXBean().getName().hashCode();
        } catch (Throwable th2) {
            iHashCode = iNextInt2;
        }
        ClassLoader classLoader = ay.class.getClassLoader();
        int iHashCode2 = (Integer.toHexString(iHashCode) + Integer.toHexString(classLoader != null ? System.identityHashCode(classLoader) : 0)).hashCode() & 65535;
        a.fine(new StringBuilder().append("process piece: ").append(Integer.toHexString(iHashCode2)).toString());
        g = iHashCode2 | iNextInt;
        a.fine(new StringBuilder().append("machine : ").append(Integer.toHexString(g)).toString());
    }

    public static boolean a(String str) {
        int length;
        if (str == null || (length = str.length()) != 24) {
            return false;
        }
        for (int i = 0; i < length; i++) {
            char cCharAt = str.charAt(i);
            if ((cCharAt < '0' || cCharAt > '9') && ((cCharAt < 'a' || cCharAt > 'f') && (cCharAt < 'A' || cCharAt > 'F'))) {
                return false;
            }
        }
        return true;
    }

    public static ay a(Object obj) {
        if (obj == null) {
            return null;
        }
        if (obj instanceof ay) {
            return (ay) obj;
        }
        if (obj instanceof String) {
            String string = obj.toString();
            if (a(string)) {
                return new ay(string);
            }
        }
        return null;
    }

    public ay(String str) {
        this(str, false);
    }

    public ay(String str, boolean z) {
        if (!a(str)) {
            throw new IllegalArgumentException("invalid ObjectId [" + str + "]");
        }
        str = z ? b(str) : str;
        byte[] bArr = new byte[12];
        for (int i = 0; i < bArr.length; i++) {
            bArr[i] = (byte) Integer.parseInt(str.substring(i * 2, (i * 2) + 2), 16);
        }
        ByteBuffer byteBufferWrap = ByteBuffer.wrap(bArr);
        this.b = byteBufferWrap.getInt();
        this.c = byteBufferWrap.getInt();
        this.d = byteBufferWrap.getInt();
        this.e = false;
    }

    public ay(int i, int i2, int i3) {
        this.b = i;
        this.c = i2;
        this.d = i3;
        this.e = false;
    }

    public ay() {
        this.b = (int) (System.currentTimeMillis() / 1000);
        this.c = g;
        this.d = f.getAndIncrement();
        this.e = true;
    }

    public int hashCode() {
        return this.b + (this.c * 111) + (this.d * 17);
    }

    public boolean equals(Object o) {
        if (this == o) {
            return true;
        }
        ay ayVarA = a(o);
        if (ayVarA == null) {
            return false;
        }
        return this.b == ayVarA.b && this.c == ayVarA.c && this.d == ayVarA.d;
    }

    public String a() {
        byte[] bArrB = b();
        StringBuilder sb = new StringBuilder(24);
        for (byte b : bArrB) {
            String hexString = Integer.toHexString(b & 255);
            if (hexString.length() == 1) {
                sb.append("0");
            }
            sb.append(hexString);
        }
        return sb.toString();
    }

    public byte[] b() {
        byte[] bArr = new byte[12];
        ByteBuffer byteBufferWrap = ByteBuffer.wrap(bArr);
        byteBufferWrap.putInt(this.b);
        byteBufferWrap.putInt(this.c);
        byteBufferWrap.putInt(this.d);
        return bArr;
    }

    static String a(String str, int i) {
        return str.substring(i * 2, (i * 2) + 2);
    }

    public static String b(String str) {
        if (!a(str)) {
            throw new IllegalArgumentException("invalid object id: " + str);
        }
        StringBuilder sb = new StringBuilder(24);
        for (int i = 7; i >= 0; i--) {
            sb.append(a(str, i));
        }
        for (int i2 = 11; i2 >= 8; i2--) {
            sb.append(a(str, i2));
        }
        return sb.toString();
    }

    public String toString() {
        return a();
    }

    int a(int i, int i2) {
        long j = (((long) i) & 4294967295L) - (((long) i2) & 4294967295L);
        if (j < -2147483648L) {
            return Integer.MIN_VALUE;
        }
        if (j > 2147483647L) {
            return Integer.MAX_VALUE;
        }
        return (int) j;
    }

    public int a(ay ayVar) {
        if (ayVar == null) {
            return -1;
        }
        int iA = a(this.b, ayVar.b);
        if (iA == 0) {
            int iA2 = a(this.c, ayVar.c);
            return iA2 == 0 ? a(this.d, ayVar.d) : iA2;
        }
        return iA;
    }

    public int c() {
        return this.b;
    }

    public int d() {
        return this.c;
    }

    public int e() {
        return this.d;
    }
}
