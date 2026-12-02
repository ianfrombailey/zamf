package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import com.google.common.base.Preconditions;
import java.io.Serializable;
import java.util.Collection;
import java.util.Map;

@GwtCompatible(emulated = true, serializable = true)
class RegularImmutableBiMap<K, V> extends ImmutableBiMap<K, V> {
    static final double MAX_LOAD_FACTOR = 1.2d;
    private final transient BiMapEntry<K, V>[] entries;
    private final transient int hashCode;
    private transient ImmutableBiMap<V, K> inverse;
    private final transient BiMapEntry<K, V>[] kToVTable;
    private final transient int mask;
    private final transient BiMapEntry<K, V>[] vToKTable;

    private static class BiMapEntry<K, V> extends ImmutableEntry<K, V> {
        BiMapEntry(K key, V value) {
            super(key, value);
        }
        
        BiMapEntry<K, V> getNextInKToVBucket() {
            return null;
        }
        
        BiMapEntry<K, V> getNextInVToKBucket() {
            return null;
        }
    }

    private static class NonTerminalBiMapEntry<K, V> extends BiMapEntry<K, V> {
        
        private final BiMapEntry<K, V> nextInKToVBucket;
        
        private final BiMapEntry<K, V> nextInVToKBucket;

        NonTerminalBiMapEntry(K key, V value, BiMapEntry<K, V> nextInKToVBucket, BiMapEntry<K, V> nextInVToKBucket) {
            super(key, value);
            this.nextInKToVBucket = nextInKToVBucket;
            this.nextInVToKBucket = nextInVToKBucket;
        }

        @Override
        
        BiMapEntry<K, V> getNextInKToVBucket() {
            return this.nextInKToVBucket;
        }

        @Override
        
        BiMapEntry<K, V> getNextInVToKBucket() {
            return this.nextInVToKBucket;
        }
    }

    RegularImmutableBiMap(Collection<? extends Map.Entry<? extends K, ? extends V>> entriesToAdd) {
        int n = entriesToAdd.size();
        int tableSize = Hashing.closedTableSize(n, MAX_LOAD_FACTOR);
        this.mask = tableSize - 1;
        BiMapEntry<K, V>[] kToVTable = createEntryArray(tableSize);
        BiMapEntry<K, V>[] vToKTable = createEntryArray(tableSize);
        BiMapEntry<K, V>[] entries = createEntryArray(n);
        int i = 0;
        int hashCode = 0;
        for (Map.Entry<? extends K, ? extends V> entry : entriesToAdd) {
            K objCheckNotNull = (K) Preconditions.checkNotNull(entry.getKey());
            V objCheckNotNull2 = (V) Preconditions.checkNotNull(entry.getValue());
            int keyHash = objCheckNotNull.hashCode();
            int valueHash = objCheckNotNull2.hashCode();
            int keyBucket = Hashing.smear(keyHash) & this.mask;
            int valueBucket = Hashing.smear(valueHash) & this.mask;
            BiMapEntry<K, V> nextInKToVBucket = kToVTable[keyBucket];
            for (BiMapEntry<K, V> kToVEntry = nextInKToVBucket; kToVEntry != null; kToVEntry = kToVEntry.getNextInKToVBucket()) {
                if (objCheckNotNull.equals(kToVEntry.getKey())) {
                    throw new IllegalArgumentException("Multiple entries with same key: " + entry + " and " + kToVEntry);
                }
            }
            BiMapEntry<K, V> nextInVToKBucket = vToKTable[valueBucket];
            for (BiMapEntry<K, V> vToKEntry = nextInVToKBucket; vToKEntry != null; vToKEntry = vToKEntry.getNextInVToKBucket()) {
                if (objCheckNotNull2.equals(vToKEntry.getValue())) {
                    throw new IllegalArgumentException("Multiple entries with same value: " + entry + " and " + vToKEntry);
                }
            }
            BiMapEntry<K, V> newEntry = (nextInKToVBucket == null && nextInVToKBucket == null) ? new BiMapEntry<K, V>(objCheckNotNull, objCheckNotNull2) : new NonTerminalBiMapEntry<K, V>(objCheckNotNull, objCheckNotNull2, nextInKToVBucket, nextInVToKBucket);
            kToVTable[keyBucket] = newEntry;
            vToKTable[valueBucket] = newEntry;
            entries[i] = newEntry;
            hashCode += keyHash ^ valueHash;
            i++;
        }
        this.kToVTable = kToVTable;
        this.vToKTable = vToKTable;
        this.entries = entries;
        this.hashCode = hashCode;
    }

    private static <K, V> BiMapEntry<K, V>[] createEntryArray(int length) {
        return new BiMapEntry[length];
    }

    @Override
    
    public V get(Object key) {
        if (key == null) {
            return null;
        }
        int bucket = Hashing.smear(key.hashCode()) & this.mask;
        for (BiMapEntry<K, V> entry = this.kToVTable[bucket]; entry != null; entry = entry.getNextInKToVBucket()) {
            if (key.equals(entry.getKey())) {
                return entry.getValue();
            }
        }
        return null;
    }

    @Override
    ImmutableSet<Map.Entry<K, V>> createEntrySet() {
        return new ImmutableMapEntrySet<K, V>() {
            @Override
            ImmutableMap<K, V> map() {
                return RegularImmutableBiMap.this;
            }

            @Override
            public UnmodifiableIterator<Map.Entry<K, V>> iterator() {
                return asList().iterator();
            }

            @Override
            ImmutableList<Map.Entry<K, V>> createAsList() {
                return new RegularImmutableAsList(this, RegularImmutableBiMap.this.entries);
            }

            @Override
            boolean isHashCodeFast() {
                return true;
            }

            @Override
            public int hashCode() {
                return RegularImmutableBiMap.this.hashCode;
            }
        };
    }

    @Override
    boolean isPartialView() {
        return false;
    }

    @Override
    public int size() {
        return this.entries.length;
    }

    @Override
    public ImmutableBiMap<V, K> inverse() {
        ImmutableBiMap<V, K> result = this.inverse;
        if (result != null) {
            return result;
        }
        Inverse inverse = new Inverse();
        this.inverse = inverse;
        return inverse;
    }

    private final class Inverse extends ImmutableBiMap<V, K> {
        private Inverse() {
        }

        @Override
        public int size() {
            return inverse().size();
        }

        @Override
        public ImmutableBiMap<K, V> inverse() {
            return RegularImmutableBiMap.this;
        }

        @Override
        public K get(Object value) {
            if (value == null) {
                return null;
            }
            int bucket = Hashing.smear(value.hashCode()) & RegularImmutableBiMap.this.mask;
            for (BiMapEntry<K, V> entry = RegularImmutableBiMap.this.vToKTable[bucket]; entry != null; entry = entry.getNextInVToKBucket()) {
                if (value.equals(entry.getValue())) {
                    return entry.getKey();
                }
            }
            return null;
        }

        @Override
        ImmutableSet<Map.Entry<V, K>> createEntrySet() {
            return new InverseEntrySet();
        }

        final class InverseEntrySet extends ImmutableMapEntrySet<V, K> {
            InverseEntrySet() {
            }

            @Override
            ImmutableMap<V, K> map() {
                return Inverse.this;
            }

            @Override
            boolean isHashCodeFast() {
                return true;
            }

            @Override
            public int hashCode() {
                return RegularImmutableBiMap.this.hashCode;
            }

            @Override
            public UnmodifiableIterator<Map.Entry<V, K>> iterator() {
                return asList().iterator();
            }

            @Override
            ImmutableList<Map.Entry<V, K>> createAsList() {
                return new ImmutableAsList<Map.Entry<V, K>>() {
                    @Override
                    public Map.Entry<V, K> get(int index) {
                        Map.Entry<K, V> entry = RegularImmutableBiMap.this.entries[index];
                        return Maps.immutableEntry(entry.getValue(), entry.getKey());
                    }

                    @Override
                    ImmutableCollection<Map.Entry<V, K>> delegateCollection() {
                        return InverseEntrySet.this;
                    }
                };
            }
        }

        @Override
        boolean isPartialView() {
            return false;
        }

        @Override
        Object writeReplace() {
            return new InverseSerializedForm(RegularImmutableBiMap.this);
        }
    }

    private static class InverseSerializedForm<K, V> implements Serializable {
        private static final long serialVersionUID = 1;
        private final ImmutableBiMap<K, V> forward;

        InverseSerializedForm(ImmutableBiMap<K, V> forward) {
            this.forward = forward;
        }

        Object readResolve() {
            return this.forward.inverse();
        }
    }
}
