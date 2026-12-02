package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import java.util.List;

@GwtCompatible
public abstract class ForwardingListMultimap<K, V> extends ForwardingMultimap<K, V> implements ListMultimap<K, V> {
    @Override
    protected abstract ListMultimap<K, V> delegate();

    protected ForwardingListMultimap() {
    }

    @Override
    public List<V> get(K key) {
        return delegate().get(key);
    }

    @Override
    public List<V> removeAll(Object key) {
        return delegate().removeAll(key);
    }

    @Override
    public List<V> replaceValues(K key, Iterable<? extends V> values) {
        return delegate().replaceValues(key, (Iterable) values);
    }
}
