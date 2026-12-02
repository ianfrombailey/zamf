package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import java.util.Collection;
import java.util.Collections;
import java.util.Comparator;
import java.util.Map;
import java.util.SortedSet;

@GwtCompatible
abstract class AbstractSortedSetMultimap<K, V> extends AbstractSetMultimap<K, V> implements SortedSetMultimap<K, V> {
    private static final long serialVersionUID = 430848587173315748L;

    @Override
    abstract SortedSet<V> createCollection();

    protected AbstractSortedSetMultimap(Map<K, Collection<V>> map) {
        super(map);
    }

    @Override
    SortedSet<V> createUnmodifiableEmptyCollection() {
        Comparator<? super V> comparator = valueComparator();
        return comparator == null ? Collections.unmodifiableSortedSet(createCollection()) : ImmutableSortedSet.emptySet(valueComparator());
    }

    @Override
    public SortedSet<V> get(K key) {
        return (SortedSet) super.get(key);
    }

    @Override
    public SortedSet<V> removeAll(Object key) {
        return (SortedSet) super.removeAll(key);
    }

    @Override
    public SortedSet<V> replaceValues(K key, Iterable<? extends V> values) {
        return (SortedSet) super.replaceValues(key, (Iterable) values);
    }

    @Override
    public Map<K, Collection<V>> asMap() {
        return super.asMap();
    }

    @Override
    public Collection<V> values() {
        return super.values();
    }
}
