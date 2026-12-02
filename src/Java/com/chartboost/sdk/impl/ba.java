package com.chartboost.sdk.impl;

import java.io.Serializable;
import java.util.Collection;
import java.util.Collections;
import java.util.Iterator;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentMap;
import java.util.concurrent.locks.Lock;
import java.util.concurrent.locks.ReentrantLock;

abstract class ba<K, V, M extends Map<K, V>> implements Serializable, ConcurrentMap<K, V> {
    private volatile M a;
    private final transient Lock b = new ReentrantLock();
    private final h<K, V> c;

    abstract <N extends Map<? extends K, ? extends V>> M a(N n);

    static Map a(ba baVar) {
        return baVar.a;
    }

    static Lock b(ba baVar) {
        return baVar.b;
    }

    protected <N extends Map<? extends K, ? extends V>> ba(N n, h.a aVar) {
        this.a = (M) bb.a("delegate", a((Map) bb.a("map", n)));
        this.c = ((h.a) bb.a("viewType", aVar)).a(this);
    }

    @Override
    public final void clear() {
        this.b.lock();
        try {
            b(a(Collections.emptyMap()));
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public final V remove(Object obj) {
        this.b.lock();
        try {
            if (this.a.containsKey(obj)) {
                M mapA = a();
                try {
                    V v = (V) mapA.remove(obj);
                    return v;
                } finally {
                    b(mapA);
                }
            }
            return null;
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public boolean remove(Object key, Object value) {
        Lock lock;
        this.b.lock();
        try {
            if (this.a.containsKey(key) && a(value, this.a.get(key))) {
                M mapA = a();
                mapA.remove(key);
                b(mapA);
                return true;
            }
            return false;
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public boolean replace(K key, V oldValue, V newValue) {
        Lock lock;
        this.b.lock();
        try {
            if (this.a.containsKey(key) && a(oldValue, this.a.get(key))) {
                M mapA = a();
                mapA.put(key, newValue);
                b(mapA);
                return true;
            }
            return false;
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public V replace(K k, V v) {
        this.b.lock();
        try {
            if (this.a.containsKey(k)) {
                M mapA = a();
                try {
                    V v2 = (V) mapA.put(k, v);
                    return v2;
                } finally {
                    b(mapA);
                }
            }
            return null;
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public final V put(K k, V v) {
        this.b.lock();
        try {
            M mapA = a();
            try {
                V v2 = (V) mapA.put(k, v);
                return v2;
            } finally {
                b(mapA);
            }
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public V putIfAbsent(K k, V v) {
        this.b.lock();
        try {
            if (!this.a.containsKey(k)) {
                M mapA = a();
                try {
                    return (V) mapA.put(k, v);
                } finally {
                    b(mapA);
                }
            }
            return (V) this.a.get(k);
        } finally {
            this.b.unlock();
        }
    }

    @Override
    public final void putAll(Map<? extends K, ? extends V> t) {
        this.b.lock();
        try {
            M mapA = a();
            mapA.putAll(t);
            b(mapA);
        } finally {
            this.b.unlock();
        }
    }

    protected M a() {
        this.b.lock();
        try {
            return (M) a(this.a);
        } finally {
            this.b.unlock();
        }
    }

    protected void b(M m) {
        this.a = m;
    }

    @Override
    public final Set<Map.Entry<K, V>> entrySet() {
        return this.c.b();
    }

    @Override
    public final Set<K> keySet() {
        return this.c.a();
    }

    @Override
    public final Collection<V> values() {
        return this.c.c();
    }

    @Override
    public final boolean containsKey(Object key) {
        return this.a.containsKey(key);
    }

    @Override
    public final boolean containsValue(Object value) {
        return this.a.containsValue(value);
    }

    @Override
    public final V get(Object obj) {
        return (V) this.a.get(obj);
    }

    @Override
    public final boolean isEmpty() {
        return this.a.isEmpty();
    }

    @Override
    public final int size() {
        return this.a.size();
    }

    @Override
    public final boolean equals(Object o) {
        return this.a.equals(o);
    }

    @Override
    public final int hashCode() {
        return this.a.hashCode();
    }

    public String toString() {
        return this.a.toString();
    }

    private static class d<K, V, M extends Map<K, V>> extends a<K> implements Set<K> {
        final ba<K, V, M> a;

        private d(ba<K, V, M> a) {
            this.a = a;
        }

        @Override
        Collection<K> a() {
            return ba.a(this.a).keySet();
        }

        @Override
        public void clear() {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                mapA.keySet().clear();
                this.a.b(mapA);
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean remove(Object o) {
            return this.a.remove(o) != null;
        }

        @Override
        public boolean removeAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRemoveAll = mapA.keySet().removeAll(c);
                    return zRemoveAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean retainAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRetainAll = mapA.keySet().retainAll(c);
                    return zRetainAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }
    }

    private static final class g<K, V, M extends Map<K, V>> extends a<V> {
        final ba<K, V, M> a;

        private g(ba<K, V, M> a) {
            this.a = a;
        }

        @Override
        Collection<V> a() {
            return ba.a(this.a).values();
        }

        @Override
        public void clear() {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                mapA.values().clear();
                this.a.b(mapA);
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean remove(Object o) {
            ba.b(this.a).lock();
            try {
                if (contains(o)) {
                    M mapA = this.a.a();
                    try {
                        boolean zRemove = mapA.values().remove(o);
                        return zRemove;
                    } finally {
                        this.a.b(mapA);
                    }
                }
                return false;
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean removeAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRemoveAll = mapA.values().removeAll(c);
                    return zRemoveAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean retainAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRetainAll = mapA.values().retainAll(c);
                    return zRetainAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }
    }

    private static class b<K, V, M extends Map<K, V>> extends a<Map.Entry<K, V>> implements Set<Map.Entry<K, V>> {
        final ba<K, V, M> a;

        private b(ba<K, V, M> a) {
            this.a = a;
        }

        @Override
        Collection<Map.Entry<K, V>> a() {
            return ba.a(this.a).entrySet();
        }

        @Override
        public void clear() {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                mapA.entrySet().clear();
                this.a.b(mapA);
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean remove(Object o) {
            ba.b(this.a).lock();
            try {
                if (contains(o)) {
                    M mapA = this.a.a();
                    try {
                        boolean zRemove = mapA.entrySet().remove(o);
                        return zRemove;
                    } finally {
                        this.a.b(mapA);
                    }
                }
                return false;
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean removeAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRemoveAll = mapA.entrySet().removeAll(c);
                    return zRemoveAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }

        @Override
        public boolean retainAll(Collection<?> c) {
            ba.b(this.a).lock();
            try {
                M mapA = this.a.a();
                try {
                    boolean zRetainAll = mapA.entrySet().retainAll(c);
                    return zRetainAll;
                } finally {
                    this.a.b(mapA);
                }
            } finally {
                ba.b(this.a).unlock();
            }
        }
    }

    private static class f<T> implements Iterator<T> {
        private final Iterator<T> a;

        public f(Iterator<T> it) {
            this.a = it;
        }

        @Override
        public boolean hasNext() {
            return this.a.hasNext();
        }

        @Override
        public T next() {
            return this.a.next();
        }

        @Override
        public void remove() {
            throw new UnsupportedOperationException();
        }
    }

    protected static abstract class a<E> implements Collection<E> {
        abstract Collection<E> a();

        protected a() {
        }

        @Override
        public final boolean contains(Object o) {
            return a().contains(o);
        }

        @Override
        public final boolean containsAll(Collection<?> c) {
            return a().containsAll(c);
        }

        @Override
        public final Iterator<E> iterator() {
            return new f(a().iterator());
        }

        @Override
        public final boolean isEmpty() {
            return a().isEmpty();
        }

        @Override
        public final int size() {
            return a().size();
        }

        @Override
        public final Object[] toArray() {
            return a().toArray();
        }

        @Override
        public final <T> T[] toArray(T[] tArr) {
            return (T[]) a().toArray(tArr);
        }

        @Override
        public int hashCode() {
            return a().hashCode();
        }

        @Override
        public boolean equals(Object obj) {
            return a().equals(obj);
        }

        public String toString() {
            return a().toString();
        }

        @Override
        public final boolean add(E o) {
            throw new UnsupportedOperationException();
        }

        @Override
        public final boolean addAll(Collection<? extends E> c) {
            throw new UnsupportedOperationException();
        }
    }

    private boolean a(Object obj, Object obj2) {
        if (obj == null) {
            return obj2 == null;
        }
        return obj.equals(obj2);
    }

    public static abstract class h<K, V> {
        abstract Set<K> a();

        abstract Set<Map.Entry<K, V>> b();

        abstract Collection<V> c();

        h() {
        }

        public enum a {
            STABLE {
                @Override
                <K, V, M extends Map<K, V>> h<K, V> a(ba<K, V, M> baVar) {
                    baVar.getClass();
                    return new c<K, V, M>(baVar);
                }
            },
            LIVE {
                @Override
                <K, V, M extends Map<K, V>> h<K, V> a(ba<K, V, M> baVar) {
                    baVar.getClass();
                    return new e<K, V, M>(baVar);
                }
            };

            abstract <K, V, M extends Map<K, V>> h<K, V> a(ba<K, V, M> baVar);

        }
    }

    static final class c<K, V, M extends Map<K, V>> extends h<K, V> implements Serializable {
        final ba<K, V, M> a;

        c(ba<K, V, M> a) {
            this.a = a;
        }

        @Override
        public Set<K> a() {
            return Collections.unmodifiableSet(ba.a(this.a).keySet());
        }

        @Override
        public Set<Map.Entry<K, V>> b() {
            return Collections.unmodifiableSet(ba.a(this.a).entrySet());
        }

        @Override
        public Collection<V> c() {
            return Collections.unmodifiableCollection(ba.a(this.a).values());
        }
    }

    static final class e<K, V, M extends Map<K, V>> extends h<K, V> implements Serializable {
        final ba<K, V, M> a;

        private final transient ba.d<K, V, M> b;
        private final transient ba.b<K, V, M> c;
        private final transient ba.g<K, V, M> d;

        e(ba<K, V, M> a) {
            this.a = a;
            this.b = new d<K, V, M>(this.a);
            this.c = new b<K, V, M>(this.a);
            this.d = new g<K, V, M>(this.a);
        }

        @Override
        public Set<K> a() {
            return this.b;
        }

        @Override
        public Set<Map.Entry<K, V>> b() {
            return this.c;
        }

        @Override
        public Collection<V> c() {
            return this.d;
        }
    }
}
