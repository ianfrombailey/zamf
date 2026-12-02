package sun.misc;

import java.lang.reflect.Field;

// compile-only stub: the members of sun.misc.Unsafe that guava calls (android has the class at run time).
public final class Unsafe {
    private Unsafe() {
    }

    public static Unsafe getUnsafe() {
        throw new RuntimeException("stub");
    }

    public native int arrayBaseOffset(Class<?> arrayClass);

    public native int arrayIndexScale(Class<?> arrayClass);

    public native long getLong(Object o, long offset);

    public native long objectFieldOffset(Field f);

    public final native boolean compareAndSwapInt(Object o, long offset, int expected, int x);

    public final native boolean compareAndSwapLong(Object o, long offset, long expected, long x);
}
