package com.flurry.org.codehaus.jackson.map.ser;

/**
 * @deprecated Since 1.9 use {@link  com.flurry.org.codehaus.jackson.map.ser.std.SerializerBase} instead.
 */
@Deprecated
public abstract class ScalarSerializerBase<T>
    extends com.flurry.org.codehaus.jackson.map.ser.std.SerializerBase<T>
{
    protected ScalarSerializerBase(Class<T> t) {
        super(t);
    }

    @SuppressWarnings("unchecked")
    protected ScalarSerializerBase(Class<?> t, boolean dummy) {
        super((Class<T>) t);
    }
}
