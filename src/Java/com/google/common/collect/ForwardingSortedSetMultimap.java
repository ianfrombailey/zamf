package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import java.util.Comparator;
import java.util.SortedSet;

@GwtCompatible
public abstract class ForwardingSortedSetMultimap<K, V> extends ForwardingSetMultimap<K, V> implements SortedSetMultimap<K, V> {
    @Override
    protected abstract SortedSetMultimap<K, V> delegate();

    protected ForwardingSortedSetMultimap() {
    }

    @Override
    public SortedSet<V> get(K key) {
        return delegate().get(key);
    }

    @Override
    public SortedSet<V> removeAll(Object key) {
        return delegate().removeAll(key);
    }

    @Override
    public SortedSet<V> replaceValues(K key, Iterable<? extends V> values) {
        return delegate().replaceValues(key, (Iterable) values);
    }

    @Override
    public Comparator<? super V> valueComparator() {
        return delegate().valueComparator();
    }
}
