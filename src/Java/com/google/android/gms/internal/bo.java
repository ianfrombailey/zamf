package com.google.android.gms.internal;

import android.net.LocalSocket;
import android.os.Parcel;
import android.os.ParcelFileDescriptor;
import com.google.android.gms.games.RealTimeSocket;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

final class bo implements RealTimeSocket {
    private final LocalSocket dl;
    private final String dm;
    private ParcelFileDescriptor dn;

    bo(LocalSocket localSocket, String str) {
        this.dl = localSocket;
        this.dm = str;
    }

    @Override
    public void close() throws IOException {
        this.dl.close();
    }

    @Override
    public InputStream getInputStream() throws IOException {
        return this.dl.getInputStream();
    }

    @Override
    public OutputStream getOutputStream() throws IOException {
        return this.dl.getOutputStream();
    }

    @Override
    public ParcelFileDescriptor getParcelFileDescriptor() throws IOException {
        if (this.dn == null && !isClosed()) {
            Parcel parcelObtain = Parcel.obtain();
            parcelObtain.writeFileDescriptor(this.dl.getFileDescriptor());
            parcelObtain.setDataPosition(0);
            this.dn = parcelObtain.readFileDescriptor();
        }
        return this.dn;
    }

    @Override
    public boolean isClosed() {
        return (this.dl.isConnected() || this.dl.isBound()) ? false : true;
    }
}
