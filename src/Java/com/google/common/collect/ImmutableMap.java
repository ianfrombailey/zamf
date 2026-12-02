package com.google.common.collect;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;
import com.google.common.base.Preconditions;
import java.io.Serializable;
import java.util.ArrayList;
import java.util.Collection;
import java.util.EnumMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Set;

@GwtCompatible(emulated = true, serializable = true)
public abstract class ImmutableMap<K, V> implements Map<K, V>, Serializable {
    private transient ImmutableSet<Map.Entry<K, V>> entrySet;
    private transient ImmutableSet<K> keySet;
    private transient ImmutableSetMultimap<K, V> multimapView;
    private transient ImmutableCollection<V> values;

    abstract ImmutableSet<Map.Entry<K, V>> createEntrySet();

    @Override
    public abstract V get(Object obj);

    abstract boolean isPartialView();

    public static <K, V> ImmutableMap<K, V> of() {
        return ImmutableBiMap.of();
    }

    public static <K, V> ImmutableMap<K, V> of(K k1, V v1) {
        return ImmutableBiMap.of(k1, v1);
    }

    public static <K, V> ImmutableMap<K, V> of(K k1, V v1, K k2, V v2) {
        return new RegularImmutableMap(entryOf(k1, v1), entryOf(k2, v2));
    }

    public static <K, V> ImmutableMap<K, V> of(K k1, V v1, K k2, V v2, K k3, V v3) {
        return new RegularImmutableMap(entryOf(k1, v1), entryOf(k2, v2), entryOf(k3, v3));
    }

    public static <K, V> ImmutableMap<K, V> of(K k1, V v1, K k2, V v2, K k3, V v3, K k4, V v4) {
        return new RegularImmutableMap(entryOf(k1, v1), entryOf(k2, v2), entryOf(k3, v3), entryOf(k4, v4));
    }

    public static <K, V> ImmutableMap<K, V> of(K k1, V v1, K k2, V v2, K k3, V v3, K k4, V v4, K k5, V v5) {
        return new RegularImmutableMap(entryOf(k1, v1), entryOf(k2, v2), entryOf(k3, v3), entryOf(k4, v4), entryOf(k5, v5));
    }

    public static <K, V> Builder<K, V> builder() {
        return new Builder<>();
    }

    static <K, V> Map.Entry<K, V> entryOf(K key, V value) {
        Preconditions.checkNotNull(key, "null key in entry: null=%s", value);
        Preconditions.checkNotNull(value, "null value in entry: %s=null", key);
        return Maps.immutableEntry(key, value);
    }

    public static class Builder<K, V> {
        final ArrayList<Map.Entry<K, V>> entries = Lists.newArrayList();

        public Builder<K, V> put(K key, V value) {
            this.entries.add(ImmutableMap.entryOf(key, value));
            return this;
        }

        public Builder<K, V> put(Map.Entry<? extends K, ? extends V> entry) {
            K key = entry.getKey();
            V value = entry.getValue();
            if (entry instanceof ImmutableEntry) {
                Preconditions.checkNotNull(key);
                Preconditions.checkNotNull(value);
                this.entries.add((Map.Entry<K, V>) entry);
            } else {
                this.entries.add(ImmutableMap.entryOf(key, value));
            }
            return this;
        }

        public Builder<K, V> putAll(Map<? extends K, ? extends V> map) {
            this.entries.ensureCapacity(this.entries.size() + map.size());
            for (Map.Entry<? extends K, ? extends V> entry : map.entrySet()) {
                put(entry.getKey(), entry.getValue());
            }
            return this;
        }

        public ImmutableMap<K, V> build() {
            return fromEntryList(this.entries);
        }

        private static <K, V> ImmutableMap<K, V> fromEntryList(List<Map.Entry<K, V>> entries) {
            int size = entries.size();
            switch (size) {
                case 0:
                    return ImmutableMap.of();
                case 1:
                    return new SingletonImmutableBiMap((Map.Entry) Iterables.getOnlyElement(entries));
                default:
                    Map.Entry<?, ?>[] entryArray = (Map.Entry[]) entries.toArray(new Map.Entry[entries.size()]);
                    return new RegularImmutableMap(entryArray);
            }
        }
    }

    public static <K, V> ImmutableMap<K, V> copyOf(Map<? extends K, ? extends V> map) {
        if ((map instanceof ImmutableMap) && !(map instanceof ImmutableSortedMap)) {
            ImmutableMap<K, V> kvMap = (ImmutableMap) map;
            if (!kvMap.isPartialView()) {
                return kvMap;
            }
        } else if (map instanceof EnumMap) {
            EnumMap<?, ?> enumMap = (EnumMap) map;
            for (Map.Entry<?, ?> entry : enumMap.entrySet()) {
                Preconditions.checkNotNull(entry.getKey());
                Preconditions.checkNotNull(entry.getValue());
            }
            ImmutableMap<K, V> result = ImmutableEnumMap.asImmutable(new EnumMap((EnumMap) enumMap));
            return result;
        }
        Map.Entry<K, V>[] entries = (Map.Entry[]) map.entrySet().toArray(new Map.Entry[0]);
        switch (entries.length) {
            case 0:
                ImmutableMap<K, V> kvMap2 = of();
                return kvMap2;
            case 1:
                ImmutableMap<K, V> kvMap3 = new SingletonImmutableBiMap<>(entryOf(entries[0].getKey(), entries[0].getValue()));
                return kvMap3;
            default:
                for (int i = 0; i < entries.length; i++) {
                    K k = entries[i].getKey();
                    V v = entries[i].getValue();
                    entries[i] = entryOf(k, v);
                }
                ImmutableMap<K, V> kvMap4 = new RegularImmutableMap<>(entries);
                return kvMap4;
        }
    }

    ImmutableMap() {
    }

    @Override
    @Deprecated
    public final V put(K k, V v) {
        throw new UnsupportedOperationException();
    }

    @Override
    @Deprecated
    public final V remove(Object o) {
        throw new UnsupportedOperationException();
    }

    @Override
    @Deprecated
    public final void putAll(Map<? extends K, ? extends V> map) {
        throw new UnsupportedOperationException();
    }

    @Override
    @Deprecated
    public final void clear() {
        throw new UnsupportedOperationException();
    }

    @Override
    public boolean isEmpty() {
        return size() == 0;
    }

    @Override
    public boolean containsKey(Object key) {
        return get(key) != null;
    }

    @Override
    public boolean containsValue(Object value) {
        return value != null && Maps.containsValueImpl(this, value);
    }

    @Override
    public ImmutableSet<Map.Entry<K, V>> entrySet() {
        ImmutableSet<Map.Entry<K, V>> result = this.entrySet;
        if (result != null) {
            return result;
        }
        ImmutableSet<Map.Entry<K, V>> result2 = createEntrySet();
        this.entrySet = result2;
        return result2;
    }

    @Override
    public ImmutableSet<K> keySet() {
        ImmutableSet<K> result = this.keySet;
        if (result != null) {
            return result;
        }
        ImmutableSet<K> result2 = createKeySet();
        this.keySet = result2;
        return result2;
    }

    ImmutableSet<K> createKeySet() {
        return new ImmutableMapKeySet(this);
    }

    @Override
    public ImmutableCollection<V> values() {
        ImmutableCollection<V> result = this.values;
        if (result != null) {
            return result;
        }
        ImmutableCollection<V> result2 = new ImmutableMapValues<>(this);
        this.values = result2;
        return result2;
    }

    @Beta
    public ImmutableSetMultimap<K, V> asMultimap() {
        ImmutableSetMultimap<K, V> result = this.multimapView;
        if (result != null) {
            return result;
        }
        ImmutableSetMultimap<K, V> result2 = createMultimapView();
        this.multimapView = result2;
        return result2;
    }

    private ImmutableSetMultimap<K, V> createMultimapView() {
        ImmutableMap<K, ImmutableSet<V>> map = viewMapValuesAsSingletonSets();
        return new ImmutableSetMultimap<>(map, map.size(), null);
    }

    private ImmutableMap<K, ImmutableSet<V>> viewMapValuesAsSingletonSets() {
        class MapViewOfValuesAsSingletonSets extends ImmutableMap<K, ImmutableSet<V>> {

            @Override
            public int size() {
                return ImmutableMap.this.size();
            }

            @Override
            public boolean containsKey(Object key) {
                return ImmutableMap.this.containsKey(key);
            }

            @Override
            public ImmutableSet<V> get(Object key) {
                V obj = ImmutableMap.this.get(key);
                if (obj == null) {
                    return null;
                }
                return ImmutableSet.of(obj);
            }

            @Override
            boolean isPartialView() {
                return false;
            }

            @Override
            ImmutableSet<Map.Entry<K, ImmutableSet<V>>> createEntrySet() {
                return new ImmutableMapEntrySet<K, ImmutableSet<V>>() {
                    @Override
                    ImmutableMap<K, ImmutableSet<V>> map() {
                        return MapViewOfValuesAsSingletonSets.this;
                    }

                    @Override
                    public UnmodifiableIterator<Map.Entry<K, ImmutableSet<V>>> iterator() {
                        final Iterator<Map.Entry<K, V>> backingIterator = ImmutableMap.this.entrySet().iterator();
                        return new UnmodifiableIterator<Map.Entry<K, ImmutableSet<V>>>() {
                            @Override
                            public boolean hasNext() {
                                return backingIterator.hasNext();
                            }

                            @Override
                            public Map.Entry<K, ImmutableSet<V>> next() {
                                final Map.Entry<K, V> backingEntry = (Map.Entry) backingIterator.next();
                                return new AbstractMapEntry<K, ImmutableSet<V>>() {
                                    @Override
                                    public K getKey() {
                                        return (K) backingEntry.getKey();
                                    }

                                    @Override
                                    public ImmutableSet<V> getValue() {
                                        return ImmutableSet.of(backingEntry.getValue());
                                    }
                                };
                            }
                        };
                    }
                };
            }
        }
        return new MapViewOfValuesAsSingletonSets();
    }

    @Override
    public boolean equals(Object object) {
        return Maps.equalsImpl(this, object);
    }

    @Override
    public int hashCode() {
        return entrySet().hashCode();
    }

    public String toString() {
        return Maps.toStringImpl(this);
    }

    static class SerializedForm implements Serializable {
        private static final long serialVersionUID = 0;
        private final Object[] keys;
        private final Object[] values;

        SerializedForm(ImmutableMap<?, ?> map) {
            this.keys = new Object[map.size()];
            this.values = new Object[map.size()];
            int i = 0;
            for (Map.Entry<?, ?> entry : map.entrySet()) {
                this.keys[i] = entry.getKey();
                this.values[i] = entry.getValue();
                i++;
            }
        }

        Object readResolve() {
            Builder<Object, Object> builder = new Builder<>();
            return createMap(builder);
        }

        Object createMap(Builder<Object, Object> builder) {
            for (int i = 0; i < this.keys.length; i++) {
                builder.put(this.keys[i], this.values[i]);
            }
            return builder.build();
        }
    }

    Object writeReplace() {
        return new SerializedForm(this);
    }
}
