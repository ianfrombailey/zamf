package com.flurry.android;

import java.security.cert.CertificateException;
import java.security.cert.X509Certificate;
import javax.net.ssl.X509TrustManager;

final class n implements X509TrustManager {
    n() {
    }

    @Override
    public final void checkClientTrusted(X509Certificate[] x509CertificateArr, String str) throws CertificateException {
    }

    @Override
    public final void checkServerTrusted(X509Certificate[] x509CertificateArr, String str) throws CertificateException {
    }

    @Override
    public final X509Certificate[] getAcceptedIssuers() {
        return null;
    }
}
