package com.google.common.collect;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;
import java.util.Comparator;
import java.util.Iterator;
import java.util.Map;
import java.util.NoSuchElementException;
import java.util.SortedMap;

@GwtCompatible
public abstract class ForwardingSortedMap<K, V> extends ForwardingMap<K, V> implements SortedMap<K, V> {
    @Override
    protected abstract SortedMap<K, V> delegate();

    protected ForwardingSortedMap() {
    }

    @Override
    public Comparator<? super K> comparator() {
        return delegate().comparator();
    }

    @Override
    public K firstKey() {
        return delegate().firstKey();
    }

    @Override
    public SortedMap<K, V> headMap(K toKey) {
        return delegate().headMap(toKey);
    }

    @Override
    public K lastKey() {
        return delegate().lastKey();
    }

    @Override
    public SortedMap<K, V> subMap(K fromKey, K toKey) {
        return delegate().subMap(fromKey, toKey);
    }

    @Override
    public SortedMap<K, V> tailMap(K fromKey) {
        return delegate().tailMap(fromKey);
    }

    private int unsafeCompare(Object k1, Object k2) {
        Comparator<? super K> comparator = comparator();
        return comparator == null ? ((Comparable) k1).compareTo(k2) : ((Comparator<Object>) comparator).compare(k1, k2);
    }

    @Override
    @Beta
    protected boolean standardContainsKey(Object obj) {
        try {
            Object ceilingKey = ((SortedMap<Object, V>) this).tailMap(obj).firstKey();
            return unsafeCompare(ceilingKey, obj) == 0;
        } catch (ClassCastException e) {
            return false;
        } catch (NullPointerException e2) {
            return false;
        } catch (NoSuchElementException e3) {
            return false;
        }
    }

    @Override
    @Beta
    protected V standardRemove(Object obj) {
        try {
            Iterator<Map.Entry<Object, V>> entryIterator = ((SortedMap<Object, V>) this).tailMap(obj).entrySet().iterator();
            if (entryIterator.hasNext()) {
                Map.Entry<Object, V> ceilingEntry = entryIterator.next();
                if (unsafeCompare(ceilingEntry.getKey(), obj) == 0) {
                    V value = ceilingEntry.getValue();
                    entryIterator.remove();
                    return value;
                }
            }
            return null;
        } catch (ClassCastException e) {
            return null;
        } catch (NullPointerException e2) {
            return null;
        }
    }

    @Beta
    protected SortedMap<K, V> standardSubMap(K fromKey, K toKey) {
        return tailMap(fromKey).headMap(toKey);
    }
}
