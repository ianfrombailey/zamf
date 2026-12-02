package com.flurry.android;

import java.nio.ByteBuffer;
import java.security.MessageDigest;
import java.util.zip.CRC32;

public class CrcMessageDigest extends MessageDigest {
    private CRC32 crc;

    public CrcMessageDigest() {
        super("CRC");
        this.crc = new CRC32();
    }

    @Override
    protected void engineReset() {
        this.crc.reset();
    }

    @Override
    protected void engineUpdate(byte b) {
        this.crc.update(b);
    }

    @Override
    protected void engineUpdate(byte[] bArr, int i, int i2) {
        this.crc.update(bArr, i, i2);
    }

    @Override
    protected byte[] engineDigest() {
        long value = this.crc.getValue();
        return new byte[]{(byte) (((-16777216) & value) >> 24), (byte) ((16711680 & value) >> 16), (byte) ((65280 & value) >> 8), (byte) (value & 255)};
    }

    public byte[] getDigest() {
        return engineDigest();
    }

    public int getChecksum() {
        return ByteBuffer.wrap(engineDigest()).getInt();
    }
}
