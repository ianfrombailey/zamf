package com.flurry.org.codehaus.jackson.map.ser;

/**
 * @deprecated Since 1.9 use {@link com.flurry.org.codehaus.jackson.map.ser.std.StdKeySerializer} instead
 */
@Deprecated
public final class StdKeySerializer
    extends com.flurry.org.codehaus.jackson.map.ser.std.StdKeySerializer
{
    final static StdKeySerializer instace = new StdKeySerializer();
}
