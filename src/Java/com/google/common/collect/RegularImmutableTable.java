package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import com.google.common.annotations.VisibleForTesting;
import com.google.common.base.Objects;
import com.google.common.base.Preconditions;
import java.lang.reflect.Array;
import java.util.Collection;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;

@GwtCompatible
abstract class RegularImmutableTable<R, C, V> extends ImmutableTable<R, C, V> {
    private transient ImmutableSet<Table.Cell<R, C, V>> cellSet;
    private transient ImmutableCollection<V> values;

    abstract ImmutableSet<Table.Cell<R, C, V>> createCellSet();

    abstract ImmutableCollection<V> createValues();

    @Override
    public abstract int size();

    private RegularImmutableTable() {
    }

    @Override
    public final ImmutableCollection<V> values() {
        ImmutableCollection<V> result = this.values;
        if (result != null) {
            return result;
        }
        ImmutableCollection<V> result2 = createValues();
        this.values = result2;
        return result2;
    }

    @Override
    public final boolean containsValue(Object value) {
        return values().contains(value);
    }

    @Override
    public final ImmutableSet<Table.Cell<R, C, V>> cellSet() {
        ImmutableSet<Table.Cell<R, C, V>> result = this.cellSet;
        if (result != null) {
            return result;
        }
        ImmutableSet<Table.Cell<R, C, V>> result2 = createCellSet();
        this.cellSet = result2;
        return result2;
    }

    abstract class CellSet extends ImmutableSet<Table.Cell<R, C, V>> {
        CellSet() {
        }

        @Override
        public int size() {
            return RegularImmutableTable.this.size();
        }

        @Override
        public boolean contains(Object object) {
            if (!(object instanceof Table.Cell)) {
                return false;
            }
            Table.Cell<?, ?, ?> cell = (Table.Cell) object;
            Object value = RegularImmutableTable.this.get(cell.getRowKey(), cell.getColumnKey());
            return value != null && value.equals(cell.getValue());
        }

        @Override
        boolean isPartialView() {
            return false;
        }
    }

    @Override
    public final boolean isEmpty() {
        return false;
    }

    static final <R, C, V> RegularImmutableTable<R, C, V> forCells(List<Table.Cell<R, C, V>> cells, final Comparator<? super R> rowComparator, final Comparator<? super C> columnComparator) {
        Preconditions.checkNotNull(cells);
        if (rowComparator != null || columnComparator != null) {
            Comparator<Table.Cell<R, C, V>> comparator = new Comparator<Table.Cell<R, C, V>>() {
                @Override
                public int compare(Table.Cell<R, C, V> cell1, Table.Cell<R, C, V> cell2) {
                    int rowCompare = rowComparator == null ? 0 : rowComparator.compare(cell1.getRowKey(), cell2.getRowKey());
                    if (rowCompare != 0) {
                        return rowCompare;
                    }
                    return columnComparator != null ? columnComparator.compare(cell1.getColumnKey(), cell2.getColumnKey()) : 0;
                }
            };
            Collections.sort(cells, comparator);
        }
        return forCellsInternal(cells, rowComparator, columnComparator);
    }

    static final <R, C, V> RegularImmutableTable<R, C, V> forCells(Iterable<Table.Cell<R, C, V>> cells) {
        return forCellsInternal(cells, null, null);
    }

    private static final <R, C, V> RegularImmutableTable<R, C, V> forCellsInternal(Iterable<Table.Cell<R, C, V>> cells, Comparator<? super R> rowComparator, Comparator<? super C> columnComparator) {
        ImmutableSet.Builder builder = ImmutableSet.builder();
        ImmutableSet.Builder builder2 = ImmutableSet.builder();
        ImmutableList<Table.Cell<R, C, V>> cellList = ImmutableList.copyOf(cells);
        for (Table.Cell<R, C, V> cell : cellList) {
            builder.add(cell.getRowKey());
            builder2.add(cell.getColumnKey());
        }
        ImmutableSet<R> rowSpace = builder.build();
        if (rowComparator != null) {
            List<R> rowList = Lists.newArrayList(rowSpace);
            Collections.sort(rowList, rowComparator);
            rowSpace = ImmutableSet.copyOf((Collection) rowList);
        }
        ImmutableSet<C> columnSpace = builder2.build();
        if (columnComparator != null) {
            List<C> columnList = Lists.newArrayList(columnSpace);
            Collections.sort(columnList, columnComparator);
            columnSpace = ImmutableSet.copyOf((Collection) columnList);
        }
        return cellList.size() > (rowSpace.size() * columnSpace.size()) / 2 ? new DenseImmutableTable(cellList, rowSpace, columnSpace) : new SparseImmutableTable(cellList, rowSpace, columnSpace);
    }
    @VisibleForTesting
    static final class SparseImmutableTable<R, C, V> extends RegularImmutableTable<R, C, V> {
        private final ImmutableMap<C, Map<R, V>> columnMap;
        private final int[] iterationOrderColumn;
        private final int[] iterationOrderRow;
        private final ImmutableMap<R, Map<C, V>> rowMap;

        SparseImmutableTable(ImmutableList<Table.Cell<R, C, V>> cellList, ImmutableSet<R> rowSpace, ImmutableSet<C> columnSpace) {
            super();
            Map<R, Integer> mapNewHashMap = Maps.newHashMap();
            Map<R, Map<C, V>> linkedHashMapNewLinkedHashMap = Maps.newLinkedHashMap();
            for (R obj : rowSpace) {
                mapNewHashMap.put(obj, Integer.valueOf(linkedHashMapNewLinkedHashMap.size()));
                linkedHashMapNewLinkedHashMap.put(obj, new LinkedHashMap<C, V>());
            }
            Map<C, Map<R, V>> linkedHashMapNewLinkedHashMap2 = Maps.newLinkedHashMap();
            for (C col : columnSpace) {
                linkedHashMapNewLinkedHashMap2.put(col, new LinkedHashMap<R, V>());
            }
            int[] iterationOrderRow = new int[cellList.size()];
            int[] iterationOrderColumn = new int[cellList.size()];
            for (int i = 0; i < cellList.size(); i++) {
                Table.Cell<R, C, V> cell = cellList.get(i);
                R rowKey = cell.getRowKey();
                C columnKey = cell.getColumnKey();
                V value = cell.getValue();
                iterationOrderRow[i] = mapNewHashMap.get(rowKey).intValue();
                Map<C, V> thisRow = linkedHashMapNewLinkedHashMap.get(rowKey);
                iterationOrderColumn[i] = thisRow.size();
                V oldValue = thisRow.put(columnKey, value);
                if (oldValue != null) {
                    throw new IllegalArgumentException("Duplicate value for row=" + rowKey + ", column=" + columnKey + ": " + value + ", " + oldValue);
                }
                linkedHashMapNewLinkedHashMap2.get(columnKey).put(rowKey, value);
            }
            this.iterationOrderRow = iterationOrderRow;
            this.iterationOrderColumn = iterationOrderColumn;
            ImmutableMap.Builder builder = ImmutableMap.builder();
            for (Map.Entry<R, Map<C, V>> row : linkedHashMapNewLinkedHashMap.entrySet()) {
                builder.put(row.getKey(), ImmutableMap.copyOf((Map) row.getValue()));
            }
            this.rowMap = builder.build();
            ImmutableMap.Builder builder2 = ImmutableMap.builder();
            for (Map.Entry<C, Map<R, V>> col : linkedHashMapNewLinkedHashMap2.entrySet()) {
                builder2.put(col.getKey(), ImmutableMap.copyOf((Map) col.getValue()));
            }
            this.columnMap = builder2.build();
        }

        @Override
        public ImmutableMap<R, V> column(C columnKey) {
            Preconditions.checkNotNull(columnKey);
            return (ImmutableMap) Objects.firstNonNull((ImmutableMap) this.columnMap.get(columnKey), ImmutableMap.of());
        }

        @Override
        public ImmutableSet<C> columnKeySet() {
            return this.columnMap.keySet();
        }

        @Override
        public ImmutableMap<C, Map<R, V>> columnMap() {
            return this.columnMap;
        }

        @Override
        public ImmutableMap<C, V> row(R rowKey) {
            Preconditions.checkNotNull(rowKey);
            return (ImmutableMap) Objects.firstNonNull((ImmutableMap) this.rowMap.get(rowKey), ImmutableMap.of());
        }

        @Override
        public ImmutableSet<R> rowKeySet() {
            return this.rowMap.keySet();
        }

        @Override
        public ImmutableMap<R, Map<C, V>> rowMap() {
            return this.rowMap;
        }

        @Override
        public boolean contains(Object rowKey, Object columnKey) {
            Map<C, V> row = this.rowMap.get(rowKey);
            return row != null && row.containsKey(columnKey);
        }

        @Override
        public boolean containsColumn(Object columnKey) {
            return this.columnMap.containsKey(columnKey);
        }

        @Override
        public boolean containsRow(Object rowKey) {
            return this.rowMap.containsKey(rowKey);
        }

        @Override
        public V get(Object rowKey, Object columnKey) {
            Map<C, V> row = this.rowMap.get(rowKey);
            if (row == null) {
                return null;
            }
            return row.get(columnKey);
        }

        @Override
        ImmutableCollection<V> createValues() {
            return new ImmutableList<V>() {
                @Override
                public int size() {
                    return SparseImmutableTable.this.iterationOrderRow.length;
                }

                @Override
                public V get(int i) {
                    ImmutableMap immutableMap = (ImmutableMap) SparseImmutableTable.this.rowMap.values().asList().get(SparseImmutableTable.this.iterationOrderRow[i]);
                    return (V) immutableMap.values().asList().get(SparseImmutableTable.this.iterationOrderColumn[i]);
                }

                @Override
                boolean isPartialView() {
                    return true;
                }
            };
        }

        @Override
        public int size() {
            return this.iterationOrderRow.length;
        }

        @Override
        ImmutableSet<Table.Cell<R, C, V>> createCellSet() {
            return new SparseCellSet();
        }

        class SparseCellSet extends RegularImmutableTable<R, C, V>.CellSet {
            SparseCellSet() {
                super();
            }

            @Override
            public UnmodifiableIterator<Table.Cell<R, C, V>> iterator() {
                return asList().iterator();
            }

            @Override
            ImmutableList<Table.Cell<R, C, V>> createAsList() {
                return new ImmutableAsList<Table.Cell<R, C, V>>() {
                    @Override
                    public Table.Cell<R, C, V> get(int index) {
                        int rowIndex = SparseImmutableTable.this.iterationOrderRow[index];
                        Map.Entry<R, Map<C, V>> rowEntry = (Map.Entry) SparseImmutableTable.this.rowMap.entrySet().asList().get(rowIndex);
                        ImmutableMap<C, V> row = (ImmutableMap) rowEntry.getValue();
                        int columnIndex = SparseImmutableTable.this.iterationOrderColumn[index];
                        Map.Entry<C, V> colEntry = row.entrySet().asList().get(columnIndex);
                        return Tables.immutableCell(rowEntry.getKey(), colEntry.getKey(), colEntry.getValue());
                    }

                    @Override
                    ImmutableCollection<Table.Cell<R, C, V>> delegateCollection() {
                        return SparseCellSet.this;
                    }
                };
            }
        }
    }

    private static abstract class ImmutableArrayMap<K, V> extends ImmutableMap<K, V> {
        private final int size;
        
        abstract V getValue(int i);

        abstract ImmutableMap<K, Integer> keyToIndex();

        ImmutableArrayMap(int size) {
            this.size = size;
        }

        private boolean isFull() {
            return this.size == keyToIndex().size();
        }

        K getKey(int index) {
            return keyToIndex().keySet().asList().get(index);
        }

        @Override
        ImmutableSet<K> createKeySet() {
            return isFull() ? keyToIndex().keySet() : super.createKeySet();
        }

        @Override
        public int size() {
            return this.size;
        }

        @Override
        public V get(Object key) {
            Integer keyIndex = keyToIndex().get(key);
            if (keyIndex == null) {
                return null;
            }
            return getValue(keyIndex.intValue());
        }

        @Override
        ImmutableSet<Map.Entry<K, V>> createEntrySet() {
            return isFull() ? new ImmutableMapEntrySet<K, V>() {
                @Override
                ImmutableMap<K, V> map() {
                    return ImmutableArrayMap.this;
                }

                @Override
                public UnmodifiableIterator<Map.Entry<K, V>> iterator() {
                    return new AbstractIndexedListIterator<Map.Entry<K, V>>(size()) {
                        @Override
                        protected Map.Entry<K, V> get(int index) {
                            return Maps.immutableEntry(ImmutableArrayMap.this.getKey(index), ImmutableArrayMap.this.getValue(index));
                        }
                    };
                }
            } : new ImmutableMapEntrySet<K, V>() {
                @Override
                ImmutableMap<K, V> map() {
                    return ImmutableArrayMap.this;
                }

                @Override
                public UnmodifiableIterator<Map.Entry<K, V>> iterator() {
                    return new AbstractIterator<Map.Entry<K, V>>() {
                        private int index = -1;
                        private final int maxIndex;

                        {
                            this.maxIndex = ImmutableArrayMap.this.keyToIndex().size();
                        }

                        @Override
                        protected Map.Entry<K, V> computeNext() {
                            this.index++;
                            while (this.index < this.maxIndex) {
                                V value = ImmutableArrayMap.this.getValue(this.index);
                                if (value == null) {
                                    this.index++;
                                } else {
                                    return Maps.immutableEntry(ImmutableArrayMap.this.getKey(this.index), value);
                                }
                            }
                            return endOfData();
                        }
                    };
                }
            };
        }
    }
    @VisibleForTesting
    static final class DenseImmutableTable<R, C, V> extends RegularImmutableTable<R, C, V> {
        private final int[] columnCounts;
        private final ImmutableMap<C, Integer> columnKeyToIndex;
        private final ImmutableMap<C, Map<R, V>> columnMap;
        private final int[] iterationOrderColumn;
        private final int[] iterationOrderRow;
        private final int[] rowCounts;
        private final ImmutableMap<R, Integer> rowKeyToIndex;
        private final ImmutableMap<R, Map<C, V>> rowMap;
        private final V[][] values;

        private static <E> ImmutableMap<E, Integer> makeIndex(ImmutableSet<E> set) {
            ImmutableMap.Builder builder = ImmutableMap.builder();
            int i = 0;
            Iterator i$ = set.iterator();
            while (i$.hasNext()) {
                builder.put(i$.next(), Integer.valueOf(i));
                i++;
            }
            return builder.build();
        }

        DenseImmutableTable(ImmutableList<Table.Cell<R, C, V>> immutableList, ImmutableSet<R> immutableSet, ImmutableSet<C> immutableSet2) {
            super();
            this.values = (V[][]) new Object[immutableSet.size()][immutableSet2.size()];
            this.rowKeyToIndex = makeIndex(immutableSet);
            this.columnKeyToIndex = makeIndex(immutableSet2);
            this.rowCounts = new int[this.rowKeyToIndex.size()];
            this.columnCounts = new int[this.columnKeyToIndex.size()];
            int[] iArr = new int[immutableList.size()];
            int[] iArr2 = new int[immutableList.size()];
            for (int i = 0; i < immutableList.size(); i++) {
                Table.Cell<R, C, V> cell = immutableList.get(i);
                R rowKey = cell.getRowKey();
                C columnKey = cell.getColumnKey();
                int iIntValue = this.rowKeyToIndex.get(rowKey).intValue();
                int iIntValue2 = this.columnKeyToIndex.get(columnKey).intValue();
                Preconditions.checkArgument(this.values[iIntValue][iIntValue2] == null, "duplicate key: (%s, %s)", rowKey, columnKey);
                this.values[iIntValue][iIntValue2] = cell.getValue();
                int[] iArr3 = this.rowCounts;
                iArr3[iIntValue] = iArr3[iIntValue] + 1;
                int[] iArr4 = this.columnCounts;
                iArr4[iIntValue2] = iArr4[iIntValue2] + 1;
                iArr[i] = iIntValue;
                iArr2[i] = iIntValue2;
            }
            this.iterationOrderRow = iArr;
            this.iterationOrderColumn = iArr2;
            this.rowMap = new RowMap();
            this.columnMap = new ColumnMap();
        }

        private final class Row extends ImmutableArrayMap<C, V> {
            private final int rowIndex;

            Row(int rowIndex) {
                super(DenseImmutableTable.this.rowCounts[rowIndex]);
                this.rowIndex = rowIndex;
            }

            @Override
            ImmutableMap<C, Integer> keyToIndex() {
                return DenseImmutableTable.this.columnKeyToIndex;
            }

            @Override
            V getValue(int i) {
                return (V) DenseImmutableTable.this.values[this.rowIndex][i];
            }

            @Override
            boolean isPartialView() {
                return true;
            }
        }

        private final class Column extends ImmutableArrayMap<R, V> {
            private final int columnIndex;

            Column(int columnIndex) {
                super(DenseImmutableTable.this.columnCounts[columnIndex]);
                this.columnIndex = columnIndex;
            }

            @Override
            ImmutableMap<R, Integer> keyToIndex() {
                return DenseImmutableTable.this.rowKeyToIndex;
            }

            @Override
            V getValue(int i) {
                return (V) DenseImmutableTable.this.values[i][this.columnIndex];
            }

            @Override
            boolean isPartialView() {
                return true;
            }
        }

        private final class RowMap extends ImmutableArrayMap<R, Map<C, V>> {
            private RowMap() {
                super(DenseImmutableTable.this.rowCounts.length);
            }

            @Override
            ImmutableMap<R, Integer> keyToIndex() {
                return DenseImmutableTable.this.rowKeyToIndex;
            }

            @Override
            Map<C, V> getValue(int keyIndex) {
                return new Row(keyIndex);
            }

            @Override
            boolean isPartialView() {
                return false;
            }
        }

        private final class ColumnMap extends ImmutableArrayMap<C, Map<R, V>> {
            private ColumnMap() {
                super(DenseImmutableTable.this.columnCounts.length);
            }

            @Override
            ImmutableMap<C, Integer> keyToIndex() {
                return DenseImmutableTable.this.columnKeyToIndex;
            }

            @Override
            Map<R, V> getValue(int keyIndex) {
                return new Column(keyIndex);
            }

            @Override
            boolean isPartialView() {
                return false;
            }
        }

        @Override
        public ImmutableMap<R, V> column(C columnKey) {
            Integer columnIndex = this.columnKeyToIndex.get(Preconditions.checkNotNull(columnKey));
            return columnIndex == null ? ImmutableMap.of() : new Column(columnIndex.intValue());
        }

        @Override
        public ImmutableSet<C> columnKeySet() {
            return this.columnKeyToIndex.keySet();
        }

        @Override
        public ImmutableMap<C, Map<R, V>> columnMap() {
            return this.columnMap;
        }

        @Override
        public boolean contains(Object rowKey, Object columnKey) {
            return get(rowKey, columnKey) != null;
        }

        @Override
        public boolean containsColumn(Object columnKey) {
            return this.columnKeyToIndex.containsKey(columnKey);
        }

        @Override
        public boolean containsRow(Object rowKey) {
            return this.rowKeyToIndex.containsKey(rowKey);
        }

        @Override
        public V get(Object rowKey, Object columnKey) {
            Integer rowIndex = this.rowKeyToIndex.get(rowKey);
            Integer columnIndex = this.columnKeyToIndex.get(columnKey);
            if (rowIndex == null || columnIndex == null) {
                return null;
            }
            return this.values[rowIndex.intValue()][columnIndex.intValue()];
        }

        @Override
        public ImmutableMap<C, V> row(R rowKey) {
            Preconditions.checkNotNull(rowKey);
            Integer rowIndex = this.rowKeyToIndex.get(rowKey);
            return rowIndex == null ? ImmutableMap.of() : new Row(rowIndex.intValue());
        }

        @Override
        public ImmutableSet<R> rowKeySet() {
            return this.rowKeyToIndex.keySet();
        }

        @Override
        public ImmutableMap<R, Map<C, V>> rowMap() {
            return this.rowMap;
        }

        @Override
        ImmutableCollection<V> createValues() {
            return new ImmutableList<V>() {
                @Override
                public int size() {
                    return DenseImmutableTable.this.iterationOrderRow.length;
                }

                @Override
                public V get(int i) {
                    return (V) DenseImmutableTable.this.values[DenseImmutableTable.this.iterationOrderRow[i]][DenseImmutableTable.this.iterationOrderColumn[i]];
                }

                @Override
                boolean isPartialView() {
                    return true;
                }
            };
        }

        @Override
        public int size() {
            return this.iterationOrderRow.length;
        }

        @Override
        ImmutableSet<Table.Cell<R, C, V>> createCellSet() {
            return new DenseCellSet();
        }

        class DenseCellSet extends RegularImmutableTable<R, C, V>.CellSet {
            DenseCellSet() {
                super();
            }

            @Override
            public UnmodifiableIterator<Table.Cell<R, C, V>> iterator() {
                return asList().iterator();
            }

            @Override
            ImmutableList<Table.Cell<R, C, V>> createAsList() {
                return new ImmutableAsList<Table.Cell<R, C, V>>() {
                    @Override
                    public Table.Cell<R, C, V> get(int index) {
                        int rowIndex = DenseImmutableTable.this.iterationOrderRow[index];
                        int columnIndex = DenseImmutableTable.this.iterationOrderColumn[index];
                        R rowKey = DenseImmutableTable.this.rowKeySet().asList().get(rowIndex);
                        C columnKey = DenseImmutableTable.this.columnKeySet().asList().get(columnIndex);
                        return Tables.immutableCell(rowKey, columnKey, DenseImmutableTable.this.values[rowIndex][columnIndex]);
                    }

                    @Override
                    ImmutableCollection<Table.Cell<R, C, V>> delegateCollection() {
                        return DenseCellSet.this;
                    }
                };
            }
        }
    }
}
