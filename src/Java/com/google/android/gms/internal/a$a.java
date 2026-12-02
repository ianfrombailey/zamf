package com.google.android.gms.internal;

import android.os.Binder;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;

// the binder stub of interface a, top-level: java can't nest a class a inside a
public abstract class a$a extends Binder implements a {
    public static a a(IBinder iBinder) {
        if (iBinder == null) {
            return null;
        }
        IInterface iInterfaceQueryLocalInterface = iBinder.queryLocalInterface("com.google.android.auth.IAuthManagerService");
        return (iInterfaceQueryLocalInterface == null || !(iInterfaceQueryLocalInterface instanceof a)) ? new a$a$a(iBinder) : (a) iInterfaceQueryLocalInterface;
    }

    @Override
    public boolean onTransact(int code, Parcel data, Parcel reply, int flags) throws RemoteException {
        switch (code) {
            case 1:
                data.enforceInterface("com.google.android.auth.IAuthManagerService");
                Bundle bundleA = a(data.readString(), data.readString(), data.readInt() != 0 ? (Bundle) Bundle.CREATOR.createFromParcel(data) : null);
                reply.writeNoException();
                if (bundleA != null) {
                    reply.writeInt(1);
                    bundleA.writeToParcel(reply, 1);
                } else {
                    reply.writeInt(0);
                }
                return true;
            case 1598968902:
                reply.writeString("com.google.android.auth.IAuthManagerService");
                return true;
            default:
                return super.onTransact(code, data, reply, flags);
        }
    }
}
