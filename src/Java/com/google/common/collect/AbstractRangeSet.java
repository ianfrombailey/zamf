package com.google.common.collect;

import com.google.common.base.Preconditions;
import java.lang.Comparable;

abstract class AbstractRangeSet<C extends Comparable> implements RangeSet<C> {
    AbstractRangeSet() {
    }

    @Override
    public boolean contains(C value) {
        return rangeContaining(value) != null;
    }

    @Override
    public Range<C> rangeContaining(C value) {
        Preconditions.checkNotNull(value);
        for (Range<C> range : asRanges()) {
            if (range.contains(value)) {
                return range;
            }
        }
        return null;
    }

    @Override
    public boolean isEmpty() {
        return asRanges().isEmpty();
    }

    @Override
    public void add(Range<C> range) {
        throw new UnsupportedOperationException();
    }

    @Override
    public void remove(Range<C> range) {
        throw new UnsupportedOperationException();
    }

    @Override
    public void clear() {
        remove(Range.all());
    }

    @Override
    public boolean enclosesAll(RangeSet<C> other) {
        for (Range<C> range : other.asRanges()) {
            if (!encloses(range)) {
                return false;
            }
        }
        return true;
    }

    @Override
    public void addAll(RangeSet<C> other) {
        for (Range<C> range : other.asRanges()) {
            add(range);
        }
    }

    @Override
    public void removeAll(RangeSet<C> other) {
        for (Range<C> range : other.asRanges()) {
            remove(range);
        }
    }

    @Override
    public boolean encloses(Range<C> otherRange) {
        for (Range<C> range : asRanges()) {
            if (range.encloses(otherRange)) {
                return true;
            }
        }
        return false;
    }

    @Override
    public boolean equals(Object obj) {
        if (!(obj instanceof RangeSet)) {
            return false;
        }
        RangeSet<?> other = (RangeSet) obj;
        return asRanges().equals(other.asRanges());
    }

    @Override
    public final int hashCode() {
        return asRanges().hashCode();
    }

    @Override
    public final String toString() {
        StringBuilder builder = new StringBuilder();
        builder.append('{');
        for (Range<C> range : asRanges()) {
            builder.append(range);
        }
        builder.append('}');
        return builder.toString();
    }
}
