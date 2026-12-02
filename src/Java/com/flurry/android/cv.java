package com.flurry.android;

import java.io.IOException;
import java.net.Socket;
import java.security.KeyManagementException;
import java.security.KeyStore;
import java.security.KeyStoreException;
import java.security.NoSuchAlgorithmException;
import java.security.UnrecoverableKeyException;
import javax.net.ssl.SSLContext;
import javax.net.ssl.TrustManager;
import org.apache.http.conn.ssl.SSLSocketFactory;

final class cv extends SSLSocketFactory {
    private SSLContext eV;

    public cv(KeyStore keyStore) throws NoSuchAlgorithmException, UnrecoverableKeyException, KeyManagementException, KeyStoreException {
        super(keyStore);
        this.eV = SSLContext.getInstance("TLS");
        this.eV.init(null, new TrustManager[]{new n()}, null);
    }

    @Override
    public final Socket createSocket(Socket socket, String str, int i, boolean z) throws IOException {
        return this.eV.getSocketFactory().createSocket(socket, str, i, z);
    }

    @Override
    public final Socket createSocket() throws IOException {
        return this.eV.getSocketFactory().createSocket();
    }
}
