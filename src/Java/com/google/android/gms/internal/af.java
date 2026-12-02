package com.google.android.gms.internal;

import java.util.LinkedHashMap;
import java.util.Map;

public class af<K, V> {
    private final LinkedHashMap<K, V> bb;
    private int bc;
    private int bd;
    private int be;
    private int bf;
    private int bg;
    private int bh;
    private int size;

    public af(int i) {
        if (i <= 0) {
            throw new IllegalArgumentException("maxSize <= 0");
        }
        this.bc = i;
        this.bb = new LinkedHashMap<>(0, 0.75f, true);
    }

    private int c(K k, V v) {
        int iSizeOf = sizeOf(k, v);
        if (iSizeOf < 0) {
            throw new IllegalStateException("Negative size: " + k + "=" + v);
        }
        return iSizeOf;
    }

    protected V create(K key) {
        return null;
    }

    protected void entryRemoved(boolean evicted, K key, V oldValue, V newValue) {
    }

    public final void evictAll() {
        trimToSize(-1);
    }

    public final V get(K k) {
        V vPut;
        if (k == null) {
            throw new NullPointerException("key == null");
        }
        synchronized (this) {
            V v = this.bb.get(k);
            if (v != null) {
                this.bg++;
                return v;
            }
            this.bh++;
            V vCreate = create(k);
            if (vCreate == null) {
                return null;
            }
            synchronized (this) {
                this.be++;
                vPut = this.bb.put(k, vCreate);
                if (vPut != null) {
                    this.bb.put(k, vPut);
                } else {
                    this.size += c(k, vCreate);
                }
            }
            if (vPut != null) {
                entryRemoved(false, k, vCreate, vPut);
                return vPut;
            }
            trimToSize(this.bc);
            return vCreate;
        }
    }

    public final V put(K key, V value) {
        V vPut;
        if (key == null || value == null) {
            throw new NullPointerException("key == null || value == null");
        }
        synchronized (this) {
            this.bd++;
            this.size += c(key, value);
            vPut = this.bb.put(key, value);
            if (vPut != null) {
                this.size -= c(key, vPut);
            }
        }
        if (vPut != null) {
            entryRemoved(false, key, vPut, value);
        }
        trimToSize(this.bc);
        return vPut;
    }

    public final synchronized int size() {
        return this.size;
    }

    protected int sizeOf(K key, V value) {
        return 1;
    }

    public final synchronized String toString() {
        String str;
        synchronized (this) {
            int i = this.bg + this.bh;
            str = String.format("LruCache[maxSize=%d,hits=%d,misses=%d,hitRate=%d%%]", Integer.valueOf(this.bc), Integer.valueOf(this.bg), Integer.valueOf(this.bh), Integer.valueOf(i != 0 ? (this.bg * 100) / i : 0));
        }
        return str;
    }

    public void trimToSize(int maxSize) {
        K key;
        V value;
        while (true) {
            synchronized (this) {
                if (this.size < 0 || (this.bb.isEmpty() && this.size != 0)) {
                    break;
                }
                if (this.size <= maxSize || this.bb.isEmpty()) {
                    return;
                }
                Map.Entry<K, V> next = this.bb.entrySet().iterator().next();
                key = next.getKey();
                value = next.getValue();
                this.bb.remove(key);
                this.size -= c(key, value);
                this.bf++;
            }
            entryRemoved(true, key, value, null);
        }
        throw new IllegalStateException(getClass().getName() + ".sizeOf() is reporting inconsistent results!");
    }
}
