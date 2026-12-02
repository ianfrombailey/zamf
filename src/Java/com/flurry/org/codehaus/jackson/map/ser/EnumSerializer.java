package com.flurry.org.codehaus.jackson.map.ser;

import com.flurry.org.codehaus.jackson.map.annotate.JacksonStdImpl;
import com.flurry.org.codehaus.jackson.map.util.EnumValues;

/**
 * @deprecated Since 1.9 use {@link com.flurry.org.codehaus.jackson.map.ser.std.EnumSerializer}
 */
@Deprecated
@JacksonStdImpl
public class EnumSerializer
    extends com.flurry.org.codehaus.jackson.map.ser.std.EnumSerializer
{
    public EnumSerializer(EnumValues v) {
        super(v);
    }
}
