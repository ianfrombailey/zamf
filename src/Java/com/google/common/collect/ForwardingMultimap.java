package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import java.util.Collection;
import java.util.Map;
import java.util.Set;

@GwtCompatible
public abstract class ForwardingMultimap<K, V> extends ForwardingObject implements Multimap<K, V> {
    @Override
    protected abstract Multimap<K, V> delegate();

    protected ForwardingMultimap() {
    }

    @Override
    public Map<K, Collection<V>> asMap() {
        return delegate().asMap();
    }

    @Override
    public void clear() {
        delegate().clear();
    }

    @Override
    public boolean containsEntry(Object key, Object value) {
        return delegate().containsEntry(key, value);
    }

    @Override
    public boolean containsKey(Object key) {
        return delegate().containsKey(key);
    }

    @Override
    public boolean containsValue(Object value) {
        return delegate().containsValue(value);
    }

    @Override
    public Collection<Map.Entry<K, V>> entries() {
        return delegate().entries();
    }

    public Collection<V> get(K key) {
        return delegate().get(key);
    }

    @Override
    public boolean isEmpty() {
        return delegate().isEmpty();
    }

    @Override
    public Multiset<K> keys() {
        return delegate().keys();
    }

    @Override
    public Set<K> keySet() {
        return delegate().keySet();
    }

    @Override
    public boolean put(K key, V value) {
        return delegate().put(key, value);
    }

    @Override
    public boolean putAll(K key, Iterable<? extends V> values) {
        return delegate().putAll(key, values);
    }

    @Override
    public boolean putAll(Multimap<? extends K, ? extends V> multimap) {
        return delegate().putAll(multimap);
    }

    @Override
    public boolean remove(Object key, Object value) {
        return delegate().remove(key, value);
    }

    public Collection<V> removeAll(Object key) {
        return delegate().removeAll(key);
    }

    public Collection<V> replaceValues(K key, Iterable<? extends V> values) {
        return delegate().replaceValues(key, values);
    }

    @Override
    public int size() {
        return delegate().size();
    }

    @Override
    public Collection<V> values() {
        return delegate().values();
    }

    @Override
    public boolean equals(Object object) {
        return object == this || delegate().equals(object);
    }

    @Override
    public int hashCode() {
        return delegate().hashCode();
    }
}
