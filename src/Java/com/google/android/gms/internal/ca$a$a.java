package com.google.android.gms.internal;
import android.location.Location;
import android.os.Binder;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;

class ca$a$a implements ca {
    private IBinder a;

    ca$a$a(IBinder iBinder) {
        this.a = iBinder;
    }

    @Override
    public IBinder asBinder() {
        return this.a;
    }

    @Override
    public void onLocationChanged(Location location) throws RemoteException {
        Parcel parcelObtain = Parcel.obtain();
        try {
            parcelObtain.writeInterfaceToken("com.google.android.gms.location.ILocationListener");
            if (location != null) {
                parcelObtain.writeInt(1);
                location.writeToParcel(parcelObtain, 0);
            } else {
                parcelObtain.writeInt(0);
            }
            this.a.transact(1, parcelObtain, null, 1);
        } finally {
            parcelObtain.recycle();
        }
    }
}
