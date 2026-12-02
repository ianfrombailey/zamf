package com.flurry.org.codehaus.jackson.map.deser;

/**
 * @deprecated Since 1.9, use {@link com.flurry.org.codehaus.jackson.map.deser.std.FromStringDeserializer} instead.
 */
@Deprecated
public abstract class FromStringDeserializer<T>
    extends com.flurry.org.codehaus.jackson.map.deser.std.FromStringDeserializer<T>
{
    protected FromStringDeserializer(Class<?> vc) {
        super(vc);
    }
}
