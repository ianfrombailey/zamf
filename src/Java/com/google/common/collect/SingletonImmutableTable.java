package com.google.common.collect;

import com.google.common.annotations.GwtCompatible;
import com.google.common.base.Objects;
import com.google.common.base.Preconditions;
import java.util.Map;

@GwtCompatible
final class SingletonImmutableTable<R, C, V> extends ImmutableTable<R, C, V> {
    private final C singleColumnKey;
    private final R singleRowKey;
    private final V singleValue;

    SingletonImmutableTable(R r, C c, V v) {
        this.singleRowKey = (R) Preconditions.checkNotNull(r);
        this.singleColumnKey = (C) Preconditions.checkNotNull(c);
        this.singleValue = (V) Preconditions.checkNotNull(v);
    }

    SingletonImmutableTable(Table.Cell<R, C, V> cell) {
        this(cell.getRowKey(), cell.getColumnKey(), cell.getValue());
    }

    @Override
    public ImmutableSet<Table.Cell<R, C, V>> cellSet() {
        return ImmutableSet.of(Tables.immutableCell(this.singleRowKey, this.singleColumnKey, this.singleValue));
    }

    @Override
    public ImmutableMap<R, V> column(C columnKey) {
        Preconditions.checkNotNull(columnKey);
        return containsColumn(columnKey) ? ImmutableMap.of(this.singleRowKey, this.singleValue) : ImmutableMap.of();
    }

    @Override
    public ImmutableSet<C> columnKeySet() {
        return ImmutableSet.of(this.singleColumnKey);
    }

    @Override
    public ImmutableMap<C, Map<R, V>> columnMap() {
        return ImmutableMap.of(this.singleColumnKey, ImmutableMap.of(this.singleRowKey, this.singleValue));
    }

    @Override
    public boolean contains(Object rowKey, Object columnKey) {
        return containsRow(rowKey) && containsColumn(columnKey);
    }

    @Override
    public boolean containsColumn(Object columnKey) {
        return Objects.equal(this.singleColumnKey, columnKey);
    }

    @Override
    public boolean containsRow(Object rowKey) {
        return Objects.equal(this.singleRowKey, rowKey);
    }

    @Override
    public boolean containsValue(Object value) {
        return Objects.equal(this.singleValue, value);
    }

    @Override
    public V get(Object rowKey, Object columnKey) {
        if (contains(rowKey, columnKey)) {
            return this.singleValue;
        }
        return null;
    }

    @Override
    public boolean isEmpty() {
        return false;
    }

    @Override
    public ImmutableMap<C, V> row(R rowKey) {
        Preconditions.checkNotNull(rowKey);
        return containsRow(rowKey) ? ImmutableMap.of(this.singleColumnKey, this.singleValue) : ImmutableMap.of();
    }

    @Override
    public ImmutableSet<R> rowKeySet() {
        return ImmutableSet.of(this.singleRowKey);
    }

    @Override
    public ImmutableMap<R, Map<C, V>> rowMap() {
        return ImmutableMap.of(this.singleRowKey, ImmutableMap.of(this.singleColumnKey, this.singleValue));
    }

    @Override
    public int size() {
        return 1;
    }

    @Override
    public ImmutableCollection<V> values() {
        return ImmutableSet.of(this.singleValue);
    }

    @Override
    public boolean equals(Object obj) {
        if (obj == this) {
            return true;
        }
        if (obj instanceof Table) {
            Table<?, ?, ?> that = (Table) obj;
            if (that.size() == 1) {
                Table.Cell<R, C, V> next = (Cell) that.cellSet().iterator().next();
                return Objects.equal(this.singleRowKey, next.getRowKey()) && Objects.equal(this.singleColumnKey, next.getColumnKey()) && Objects.equal(this.singleValue, next.getValue());
            }
        }
        return false;
    }

    @Override
    public int hashCode() {
        return Objects.hashCode(this.singleRowKey, this.singleColumnKey, this.singleValue);
    }

    @Override
    public String toString() {
        return new StringBuilder().append('{').append(this.singleRowKey).append("={").append(this.singleColumnKey).append('=').append(this.singleValue).append("}}").toString();
    }
}
