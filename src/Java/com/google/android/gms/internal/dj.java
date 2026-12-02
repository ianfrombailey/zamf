package com.google.android.gms.internal;

import android.graphics.Bitmap;
import android.os.Binder;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;

public interface dj extends IInterface {

    public static abstract class a extends Binder implements dj {

        public static dj J(IBinder iBinder) {
            if (iBinder == null) {
                return null;
            }
            IInterface iInterfaceQueryLocalInterface = iBinder.queryLocalInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
            return (iInterfaceQueryLocalInterface == null || !(iInterfaceQueryLocalInterface instanceof dj)) ? new dj$a$a(iBinder) : (dj) iInterfaceQueryLocalInterface;
        }

        @Override
        public boolean onTransact(int code, Parcel data, Parcel reply, int flags) throws RemoteException {
            switch (code) {
                case 1:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarN = N(data.readInt());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarN != null ? bcVarN.asBinder() : null);
                    return true;
                case 2:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarX = x(data.readString());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarX != null ? bcVarX.asBinder() : null);
                    return true;
                case 3:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarY = y(data.readString());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarY != null ? bcVarY.asBinder() : null);
                    return true;
                case 4:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarBb = bb();
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarBb != null ? bcVarBb.asBinder() : null);
                    return true;
                case 5:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarC = c(data.readFloat());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarC != null ? bcVarC.asBinder() : null);
                    return true;
                case 6:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarA = a(data.readInt() != 0 ? (Bitmap) Bitmap.CREATOR.createFromParcel(data) : null);
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarA != null ? bcVarA.asBinder() : null);
                    return true;
                case 7:
                    data.enforceInterface("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    bc bcVarZ = z(data.readString());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZ != null ? bcVarZ.asBinder() : null);
                    return true;
                case 1598968902:
                    reply.writeString("com.google.android.gms.maps.model.internal.IBitmapDescriptorFactoryDelegate");
                    return true;
                default:
                    return super.onTransact(code, data, reply, flags);
            }
        }
    }

    bc N(int i) throws RemoteException;

    bc a(Bitmap bitmap) throws RemoteException;

    bc bb() throws RemoteException;

    bc c(float f) throws RemoteException;

    bc x(String str) throws RemoteException;

    bc y(String str) throws RemoteException;

    bc z(String str) throws RemoteException;
}
