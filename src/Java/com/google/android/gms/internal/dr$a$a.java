package com.google.android.gms.internal;
import android.net.Uri;
import android.os.Binder;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;

class dr$a$a implements dr {
    private IBinder a;

    dr$a$a(IBinder iBinder) {
        this.a = iBinder;
    }

    @Override
    public void a(dq dqVar, Uri uri, Bundle bundle, boolean z) throws RemoteException {
        Parcel parcelObtain = Parcel.obtain();
        try {
            parcelObtain.writeInterfaceToken("com.google.android.gms.panorama.internal.IPanoramaService");
            parcelObtain.writeStrongBinder(dqVar != null ? dqVar.asBinder() : null);
            if (uri != null) {
                parcelObtain.writeInt(1);
                uri.writeToParcel(parcelObtain, 0);
            } else {
                parcelObtain.writeInt(0);
            }
            if (bundle != null) {
                parcelObtain.writeInt(1);
                bundle.writeToParcel(parcelObtain, 0);
            } else {
                parcelObtain.writeInt(0);
            }
            parcelObtain.writeInt(z ? 1 : 0);
            this.a.transact(1, parcelObtain, null, 1);
        } finally {
            parcelObtain.recycle();
        }
    }

    @Override
    public IBinder asBinder() {
        return this.a;
    }
}
