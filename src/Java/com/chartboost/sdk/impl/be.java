package com.chartboost.sdk.impl;

import java.util.Collection;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentMap;

final class be<K, V> implements bg<K, V>, Map<K, V> {
    private final ConcurrentMap<K, V> a;
    private final bg<K, V> b;

    public static <K, V> Map<K, V> a(bg<K, V> bgVar) {
        return new be(bf.c(), bgVar);
    }

    be(ConcurrentMap<K, V> concurrentMap, bg<K, V> bgVar) {
        this.a = (ConcurrentMap) bb.a("map", concurrentMap);
        this.b = (bg) bb.a("function", bgVar);
    }

    @Override
    public V get(Object key) {
        while (true) {
            V v = this.a.get(key);
            if (v == null) {
                V vA = this.b.a((K) key);
                if (vA == null) {
                    return null;
                }
                this.a.putIfAbsent((K) key, vA);
            } else {
                return v;
            }
        }
    }

    @Override
    public V a(K k) {
        return get(k);
    }

    @Override
    public int size() {
        return this.a.size();
    }

    @Override
    public boolean isEmpty() {
        return this.a.isEmpty();
    }

    @Override
    public boolean containsKey(Object key) {
        return this.a.containsKey(key);
    }

    @Override
    public boolean containsValue(Object value) {
        return this.a.containsValue(value);
    }

    @Override
    public V put(K key, V value) {
        return this.a.put(key, value);
    }

    @Override
    public V remove(Object key) {
        return this.a.remove(key);
    }

    @Override
    public void putAll(Map<? extends K, ? extends V> m) {
        this.a.putAll(m);
    }

    @Override
    public void clear() {
        this.a.clear();
    }

    @Override
    public Set<K> keySet() {
        return this.a.keySet();
    }

    @Override
    public Collection<V> values() {
        return this.a.values();
    }

    @Override
    public Set<Map.Entry<K, V>> entrySet() {
        return this.a.entrySet();
    }

    @Override
    public boolean equals(Object o) {
        return this.a.equals(o);
    }

    @Override
    public int hashCode() {
        return this.a.hashCode();
    }
}
