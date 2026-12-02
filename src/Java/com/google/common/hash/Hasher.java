package com.google.common.hash;

import com.google.common.annotations.Beta;
import java.nio.charset.Charset;

@Beta
public interface Hasher extends PrimitiveSink {
    HashCode hash();

    @Override
    Hasher putBoolean(boolean z);

    @Override
    Hasher putByte(byte b);

    @Override
    Hasher putBytes(byte[] bArr);

    @Override
    Hasher putBytes(byte[] bArr, int i, int i2);

    @Override
    Hasher putChar(char c);

    @Override
    Hasher putDouble(double d);

    @Override
    Hasher putFloat(float f);

    @Override
    Hasher putInt(int i);

    @Override
    Hasher putLong(long j);

    <T> Hasher putObject(T t, Funnel<? super T> funnel);

    @Override
    Hasher putShort(short s);

    @Override
    Hasher putString(CharSequence charSequence);

    @Override
    Hasher putString(CharSequence charSequence, Charset charset);
}
