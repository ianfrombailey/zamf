package com.google.android.gms.maps.internal;

import android.os.Binder;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;
import com.google.android.gms.internal.bc;
import com.google.android.gms.maps.model.CameraPosition;
import com.google.android.gms.maps.model.LatLng;
import com.google.android.gms.maps.model.LatLngBounds;

public interface ICameraUpdateFactoryDelegate extends IInterface {

    public static abstract class a extends Binder implements ICameraUpdateFactoryDelegate {

        public static ICameraUpdateFactoryDelegate r(IBinder iBinder) {
            if (iBinder == null) {
                return null;
            }
            IInterface iInterfaceQueryLocalInterface = iBinder.queryLocalInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
            return (iInterfaceQueryLocalInterface == null || !(iInterfaceQueryLocalInterface instanceof ICameraUpdateFactoryDelegate)) ? new ICameraUpdateFactoryDelegate$a$a(iBinder) : (ICameraUpdateFactoryDelegate) iInterfaceQueryLocalInterface;
        }

        @Override
        public boolean onTransact(int code, Parcel data, Parcel reply, int flags) throws RemoteException {
            switch (code) {
                case 1:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarZoomIn = zoomIn();
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZoomIn != null ? bcVarZoomIn.asBinder() : null);
                    return true;
                case 2:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarZoomOut = zoomOut();
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZoomOut != null ? bcVarZoomOut.asBinder() : null);
                    return true;
                case 3:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarScrollBy = scrollBy(data.readFloat(), data.readFloat());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarScrollBy != null ? bcVarScrollBy.asBinder() : null);
                    return true;
                case 4:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarZoomTo = zoomTo(data.readFloat());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZoomTo != null ? bcVarZoomTo.asBinder() : null);
                    return true;
                case 5:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarZoomBy = zoomBy(data.readFloat());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZoomBy != null ? bcVarZoomBy.asBinder() : null);
                    return true;
                case 6:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarZoomByWithFocus = zoomByWithFocus(data.readFloat(), data.readInt(), data.readInt());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarZoomByWithFocus != null ? bcVarZoomByWithFocus.asBinder() : null);
                    return true;
                case 7:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarNewCameraPosition = newCameraPosition(data.readInt() != 0 ? CameraPosition.CREATOR.createFromParcel(data) : null);
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarNewCameraPosition != null ? bcVarNewCameraPosition.asBinder() : null);
                    return true;
                case 8:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarNewLatLng = newLatLng(data.readInt() != 0 ? LatLng.CREATOR.createFromParcel(data) : null);
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarNewLatLng != null ? bcVarNewLatLng.asBinder() : null);
                    return true;
                case 9:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarNewLatLngZoom = newLatLngZoom(data.readInt() != 0 ? LatLng.CREATOR.createFromParcel(data) : null, data.readFloat());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarNewLatLngZoom != null ? bcVarNewLatLngZoom.asBinder() : null);
                    return true;
                case 10:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarNewLatLngBounds = newLatLngBounds(data.readInt() != 0 ? LatLngBounds.CREATOR.createFromParcel(data) : null, data.readInt());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarNewLatLngBounds != null ? bcVarNewLatLngBounds.asBinder() : null);
                    return true;
                case 11:
                    data.enforceInterface("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    bc bcVarNewLatLngBoundsWithSize = newLatLngBoundsWithSize(data.readInt() != 0 ? LatLngBounds.CREATOR.createFromParcel(data) : null, data.readInt(), data.readInt(), data.readInt());
                    reply.writeNoException();
                    reply.writeStrongBinder(bcVarNewLatLngBoundsWithSize != null ? bcVarNewLatLngBoundsWithSize.asBinder() : null);
                    return true;
                case 1598968902:
                    reply.writeString("com.google.android.gms.maps.internal.ICameraUpdateFactoryDelegate");
                    return true;
                default:
                    return super.onTransact(code, data, reply, flags);
            }
        }
    }

    bc newCameraPosition(CameraPosition cameraPosition) throws RemoteException;

    bc newLatLng(LatLng latLng) throws RemoteException;

    bc newLatLngBounds(LatLngBounds latLngBounds, int i) throws RemoteException;

    bc newLatLngBoundsWithSize(LatLngBounds latLngBounds, int i, int i2, int i3) throws RemoteException;

    bc newLatLngZoom(LatLng latLng, float f) throws RemoteException;

    bc scrollBy(float f, float f2) throws RemoteException;

    bc zoomBy(float f) throws RemoteException;

    bc zoomByWithFocus(float f, int i, int i2) throws RemoteException;

    bc zoomIn() throws RemoteException;

    bc zoomOut() throws RemoteException;

    bc zoomTo(float f) throws RemoteException;
}
