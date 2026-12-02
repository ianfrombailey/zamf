package com.google.common.primitives;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;
import com.google.common.annotations.GwtIncompatible;
import com.google.common.base.Preconditions;
import java.math.BigInteger;

@GwtCompatible(emulated = true)
public final class UnsignedInteger extends Number implements Comparable<UnsignedInteger> {
    private final int value;
    public static final UnsignedInteger ZERO = asUnsigned(0);
    public static final UnsignedInteger ONE = asUnsigned(1);
    public static final UnsignedInteger MAX_VALUE = asUnsigned(-1);

    private UnsignedInteger(int value) {
        this.value = value & (-1);
    }

    @Beta
    @Deprecated
    public static UnsignedInteger asUnsigned(int value) {
        return fromIntBits(value);
    }

    public static UnsignedInteger fromIntBits(int bits) {
        return new UnsignedInteger(bits);
    }

    public static UnsignedInteger valueOf(long value) {
        Preconditions.checkArgument((4294967295L & value) == value, "value (%s) is outside the range for an unsigned integer value", Long.valueOf(value));
        return fromIntBits((int) value);
    }

    public static UnsignedInteger valueOf(BigInteger value) {
        Preconditions.checkNotNull(value);
        Preconditions.checkArgument(value.signum() >= 0 && value.bitLength() <= 32, "value (%s) is outside the range for an unsigned integer value", value);
        return fromIntBits(value.intValue());
    }

    public static UnsignedInteger valueOf(String string) {
        return valueOf(string, 10);
    }

    public static UnsignedInteger valueOf(String string, int radix) {
        return fromIntBits(UnsignedInts.parseUnsignedInt(string, radix));
    }

    @Beta
    @Deprecated
    public UnsignedInteger add(UnsignedInteger val) {
        return plus(val);
    }
    
    public UnsignedInteger plus(UnsignedInteger val) {
        return fromIntBits(((UnsignedInteger) Preconditions.checkNotNull(val)).value + this.value);
    }

    @Beta
    @Deprecated
    public UnsignedInteger subtract(UnsignedInteger val) {
        return minus(val);
    }
    
    public UnsignedInteger minus(UnsignedInteger val) {
        return fromIntBits(this.value - ((UnsignedInteger) Preconditions.checkNotNull(val)).value);
    }

    @Beta
    @GwtIncompatible("Does not truncate correctly")
    @Deprecated
    public UnsignedInteger multiply(UnsignedInteger val) {
        return times(val);
    }

    @GwtIncompatible("Does not truncate correctly")
    
    public UnsignedInteger times(UnsignedInteger val) {
        return fromIntBits(((UnsignedInteger) Preconditions.checkNotNull(val)).value * this.value);
    }

    @Beta
    @Deprecated
    public UnsignedInteger divide(UnsignedInteger val) {
        return dividedBy(val);
    }
    
    public UnsignedInteger dividedBy(UnsignedInteger val) {
        return fromIntBits(UnsignedInts.divide(this.value, ((UnsignedInteger) Preconditions.checkNotNull(val)).value));
    }

    @Beta
    @Deprecated
    public UnsignedInteger remainder(UnsignedInteger val) {
        return mod(val);
    }
    
    public UnsignedInteger mod(UnsignedInteger val) {
        return fromIntBits(UnsignedInts.remainder(this.value, ((UnsignedInteger) Preconditions.checkNotNull(val)).value));
    }

    @Override
    public int intValue() {
        return this.value;
    }

    @Override
    public long longValue() {
        return UnsignedInts.toLong(this.value);
    }

    @Override
    public float floatValue() {
        return longValue();
    }

    @Override
    public double doubleValue() {
        return longValue();
    }

    public BigInteger bigIntegerValue() {
        return BigInteger.valueOf(longValue());
    }

    @Override
    public int compareTo(UnsignedInteger other) {
        Preconditions.checkNotNull(other);
        return UnsignedInts.compare(this.value, other.value);
    }

    public int hashCode() {
        return this.value;
    }

    public boolean equals(Object obj) {
        if (!(obj instanceof UnsignedInteger)) {
            return false;
        }
        UnsignedInteger other = (UnsignedInteger) obj;
        return this.value == other.value;
    }

    public String toString() {
        return toString(10);
    }

    public String toString(int radix) {
        return UnsignedInts.toString(this.value, radix);
    }
}
