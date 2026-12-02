package com.chartboost.sdk.impl;

import java.util.Iterator;
import java.util.List;
import java.util.Map;

public class bd<T> {
    private final Map<Class<?>, T> a = bf.c();
    private final Map<Class<?>, T> b = be.a((bg) new a(this));

    static Map a(bd bdVar) {
        return bdVar.a;
    }

    public static <T> List<Class<?>> a(Class<T> cls) {
        return bc.a(cls);
    }

    private static final class a<T> implements bg<Class<?>, T> {
        final bd<T> a;

        private a(bd<T> a) {
            this.a = a;
        }

        public T a(Class<?> cls) {
            Iterator<Class<?>> it = bd.a((Class) cls).iterator();
            while (it.hasNext()) {
                T t = (T) bd.a(this.a).get(it.next());
                if (t != null) {
                    return t;
                }
            }
            return null;
        }
    }

    public T a(Object obj) {
        return this.b.get(obj);
    }

    public T a(Class<?> cls, T t) {
        try {
            return this.a.put(cls, t);
        } finally {
            this.b.clear();
        }
    }

    public int a() {
        return this.a.size();
    }
}
