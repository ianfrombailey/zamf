package com.flurry.org.codehaus.jackson.map.ser;

import com.flurry.org.codehaus.jackson.map.annotate.JacksonStdImpl;

/**
 * @deprecated Since 1.9 use {@link com.flurry.org.codehaus.jackson.map.ser.std.ToStringSerializer}
 */
@Deprecated
@JacksonStdImpl
public final class ToStringSerializer
    extends com.flurry.org.codehaus.jackson.map.ser.std.ToStringSerializer
{
    public final static ToStringSerializer instance = new ToStringSerializer();
}
