package com.skplanet.dodo;

import java.io.IOException;
import java.io.InputStream;

public interface IapResponse {
    InputStream getContent() throws IOException;

    String getContentEncoding();

    long getContentLength();

    String getContentToString();
}
