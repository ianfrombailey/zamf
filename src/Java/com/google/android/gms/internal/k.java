package com.google.android.gms.internal;

import android.database.CharArrayBuffer;
import android.database.CursorIndexOutOfBoundsException;
import android.database.CursorWindow;
import android.net.Uri;
import android.os.Bundle;
import android.os.Parcel;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;

public final class k implements ae {
    public static final l CREATOR = new l();
    private static final a aa = new a(new String[0], null) {
    };
    int T;
    String[] U;
    Bundle V;
    CursorWindow[] W;
    Bundle X;
    int[] Y;
    int Z;
    boolean mClosed;
    int p;

    public static class a {
        private final String[] U;
        private final ArrayList<HashMap<String, Object>> ab;
        private final String ac;
        private final HashMap<Object, Integer> ad;
        private boolean ae;
        private String af;

        private a(String[] strArr, String str) {
            this.U = (String[]) x.d(strArr);
            this.ab = new ArrayList<>();
            this.ac = str;
            this.ad = new HashMap<>();
            this.ae = false;
            this.af = null;
        }

        static String[] b(a aVar) {
            return aVar.U;
        }

        static ArrayList c(a aVar) {
            return aVar.ab;
        }
    }

    k() {
        this.mClosed = false;
    }

    private k(a aVar, int i, Bundle bundle) {
        this(a.b(aVar), a(aVar), i, bundle);
    }

    public k(String[] strArr, CursorWindow[] cursorWindowArr, int i, Bundle bundle) {
        this.mClosed = false;
        this.T = 1;
        this.U = (String[]) x.d(strArr);
        this.W = (CursorWindow[]) x.d(cursorWindowArr);
        this.p = i;
        this.X = bundle;
        g();
    }

    public static k a(int i, Bundle bundle) {
        return new k(aa, i, bundle);
    }

    private void a(String str, int i) {
        if (this.V == null || !this.V.containsKey(str)) {
            throw new IllegalArgumentException("No such column: " + str);
        }
        if (isClosed()) {
            throw new IllegalArgumentException("Buffer is closed.");
        }
        if (i < 0 || i >= this.Z) {
            throw new CursorIndexOutOfBoundsException(i, this.Z);
        }
    }

    private static CursorWindow[] a(a aVar) {
        if (a.b(aVar).length == 0) {
            return new CursorWindow[0];
        }
        ArrayList arrayListC = a.c(aVar);
        int size = arrayListC.size();
        CursorWindow cursorWindow = new CursorWindow(false);
        CursorWindow[] cursorWindowArr = {cursorWindow};
        cursorWindow.setNumColumns(a.b(aVar).length);
        for (int i = 0; i < size; i++) {
            try {
                if (!cursorWindow.allocRow()) {
                    throw new RuntimeException("Cursor window out of memory");
                }
                Map map = (Map) arrayListC.get(i);
                for (int i2 = 0; i2 < a.b(aVar).length; i2++) {
                    String str = a.b(aVar)[i2];
                    Object obj = map.get(str);
                    if (obj == null) {
                        cursorWindow.putNull(i, i2);
                    } else if (obj instanceof String) {
                        cursorWindow.putString((String) obj, i, i2);
                    } else if (obj instanceof Long) {
                        cursorWindow.putLong(((Long) obj).longValue(), i, i2);
                    } else if (obj instanceof Integer) {
                        cursorWindow.putLong(((Integer) obj).intValue(), i, i2);
                    } else if (obj instanceof Boolean) {
                        cursorWindow.putLong(((Boolean) obj).booleanValue() ? 1L : 0L, i, i2);
                    } else {
                        if (!(obj instanceof byte[])) {
                            throw new IllegalArgumentException("Unsupported object for column " + str + ": " + obj);
                        }
                        cursorWindow.putBlob((byte[]) obj, i, i2);
                    }
                }
            } catch (RuntimeException e) {
                cursorWindow.close();
                throw e;
            }
        }
        return cursorWindowArr;
    }

    public static k e(int i) {
        return a(i, (Bundle) null);
    }

    public long a(String str, int i, int i2) {
        a(str, i);
        return this.W[i2].getLong(i - this.Y[i2], this.V.getInt(str));
    }

    public void a(String str, int i, int i2, CharArrayBuffer charArrayBuffer) {
        a(str, i);
        this.W[i2].copyStringToBuffer(i - this.Y[i2], this.V.getInt(str), charArrayBuffer);
    }

    public int b(String str, int i, int i2) {
        a(str, i);
        return this.W[i2].getInt(i - this.Y[i2], this.V.getInt(str));
    }

    public String c(String str, int i, int i2) {
        a(str, i);
        return this.W[i2].getString(i - this.Y[i2], this.V.getInt(str));
    }

    public void close() {
        synchronized (this) {
            if (!this.mClosed) {
                this.mClosed = true;
                for (int i = 0; i < this.W.length; i++) {
                    this.W[i].close();
                }
            }
        }
    }

    public int d(int i) {
        int i2 = 0;
        x.a(i >= 0 && i < this.Z);
        while (i2 < this.Y.length) {
            if (i < this.Y[i2]) {
                i2--;
                break;
            }
            i2++;
        }
        return i2 == this.Y.length ? i2 - 1 : i2;
    }

    public boolean d(String str, int i, int i2) {
        a(str, i);
        return Long.valueOf(this.W[i2].getLong(i - this.Y[i2], this.V.getInt(str))).longValue() == 1;
    }

    @Override
    public int describeContents() {
        l lVar = CREATOR;
        return 0;
    }

    public byte[] e(String str, int i, int i2) {
        a(str, i);
        return this.W[i2].getBlob(i - this.Y[i2], this.V.getInt(str));
    }

    public Uri f(String str, int i, int i2) {
        String strC = c(str, i, i2);
        if (strC == null) {
            return null;
        }
        return Uri.parse(strC);
    }

    public void g() {
        this.V = new Bundle();
        for (int i = 0; i < this.U.length; i++) {
            this.V.putInt(this.U[i], i);
        }
        this.Y = new int[this.W.length];
        int numRows = 0;
        for (int i2 = 0; i2 < this.W.length; i2++) {
            this.Y[i2] = numRows;
            numRows += this.W[i2].getNumRows();
        }
        this.Z = numRows;
    }

    public boolean g(String str, int i, int i2) {
        a(str, i);
        return this.W[i2].isNull(i - this.Y[i2], this.V.getInt(str));
    }

    public int getCount() {
        return this.Z;
    }

    public int getStatusCode() {
        return this.p;
    }

    public Bundle h() {
        return this.X;
    }

    public boolean isClosed() {
        boolean z;
        synchronized (this) {
            z = this.mClosed;
        }
        return z;
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        l lVar = CREATOR;
        l.a(this, dest, flags);
    }
}
