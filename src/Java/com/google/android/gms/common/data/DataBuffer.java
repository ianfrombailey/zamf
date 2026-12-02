package com.google.android.gms.common.data;

import com.google.android.gms.internal.i;
import com.google.android.gms.internal.k;
import java.util.Iterator;

public abstract class DataBuffer<T> implements Iterable<T> {
    protected final k O;

    public DataBuffer(k dataHolder) {
        this.O = dataHolder;
    }

    public void close() {
        this.O.close();
    }

    public int describeContents() {
        return 0;
    }

    public abstract T get(int i);

    public int getCount() {
        return this.O.getCount();
    }

    public boolean isClosed() {
        return this.O.isClosed();
    }

    @Override
    public Iterator<T> iterator() {
        return new i(this);
    }
}
