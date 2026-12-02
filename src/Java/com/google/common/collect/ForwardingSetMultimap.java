package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import java.util.Map;
import java.util.Set;

@GwtCompatible
public abstract class ForwardingSetMultimap<K, V> extends ForwardingMultimap<K, V> implements SetMultimap<K, V> {
    @Override
    protected abstract SetMultimap<K, V> delegate();

    @Override
    public Set<Map.Entry<K, V>> entries() {
        return delegate().entries();
    }

    @Override
    public Set<V> get(K key) {
        return delegate().get(key);
    }

    @Override
    public Set<V> removeAll(Object key) {
        return delegate().removeAll(key);
    }

    @Override
    public Set<V> replaceValues(K key, Iterable<? extends V> values) {
        return delegate().replaceValues(key, (Iterable) values);
    }
}
