package com.skplanet.internal.dodo;

import com.skplanet.dodo.IapResponse;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.UnsupportedEncodingException;

public class dodo043 implements IapResponse {
    private byte[] mData;
    private String mEncoding;

    public dodo043(byte[] data, String encoding) {
        this.mData = data;
        this.mEncoding = encoding;
    }

    public dodo043(String data) {
        this(data, "utf-8");
    }

    public dodo043(String data, String encoding) {
        try {
            this.mData = data.getBytes(encoding);
        } catch (UnsupportedEncodingException e) {
            this.mData = data.getBytes();
        }
        this.mEncoding = encoding;
    }

    @Override
    public long getContentLength() {
        return this.mData.length;
    }

    @Override
    public InputStream getContent() throws IOException {
        return new ByteArrayInputStream(this.mData);
    }

    @Override
    public String getContentToString() {
        try {
            return new String(this.mData, this.mEncoding);
        } catch (UnsupportedEncodingException e) {
            return new String(this.mData);
        }
    }

    @Override
    public String getContentEncoding() {
        return this.mEncoding;
    }
}
