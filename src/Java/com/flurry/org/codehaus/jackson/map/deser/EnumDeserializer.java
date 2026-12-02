package com.flurry.org.codehaus.jackson.map.deser;

import com.flurry.org.codehaus.jackson.map.util.EnumResolver;

/**
 * @deprecated Since 1.9, use {@link com.flurry.org.codehaus.jackson.map.deser.std.EnumDeserializer} instead.
 */
@Deprecated
public class EnumDeserializer
    extends com.flurry.org.codehaus.jackson.map.deser.std.EnumDeserializer
{
    public EnumDeserializer(EnumResolver<?> res) {
        super(res);
    }
}
