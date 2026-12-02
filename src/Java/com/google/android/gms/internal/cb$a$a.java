package com.google.android.gms.internal;
import android.app.PendingIntent;
import android.os.Binder;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Parcel;
import android.os.RemoteException;

class cb$a$a implements cb {
    private IBinder a;

    cb$a$a(IBinder iBinder) {
        this.a = iBinder;
    }

    @Override
    public IBinder asBinder() {
        return this.a;
    }

    @Override
    public void onAddGeofencesResult(int statusCode, String[] geofenceRequestIds) throws RemoteException {
        Parcel parcelObtain = Parcel.obtain();
        Parcel parcelObtain2 = Parcel.obtain();
        try {
            parcelObtain.writeInterfaceToken("com.google.android.gms.location.internal.IGeofencerCallbacks");
            parcelObtain.writeInt(statusCode);
            parcelObtain.writeStringArray(geofenceRequestIds);
            this.a.transact(1, parcelObtain, parcelObtain2, 0);
            parcelObtain2.readException();
        } finally {
            parcelObtain2.recycle();
            parcelObtain.recycle();
        }
    }

    @Override
    public void onRemoveGeofencesByPendingIntentResult(int statusCode, PendingIntent pendingIntent) throws RemoteException {
        Parcel parcelObtain = Parcel.obtain();
        Parcel parcelObtain2 = Parcel.obtain();
        try {
            parcelObtain.writeInterfaceToken("com.google.android.gms.location.internal.IGeofencerCallbacks");
            parcelObtain.writeInt(statusCode);
            if (pendingIntent != null) {
                parcelObtain.writeInt(1);
                pendingIntent.writeToParcel(parcelObtain, 0);
            } else {
                parcelObtain.writeInt(0);
            }
            this.a.transact(3, parcelObtain, parcelObtain2, 0);
            parcelObtain2.readException();
        } finally {
            parcelObtain2.recycle();
            parcelObtain.recycle();
        }
    }

    @Override
    public void onRemoveGeofencesByRequestIdsResult(int statusCode, String[] geofenceRequestIds) throws RemoteException {
        Parcel parcelObtain = Parcel.obtain();
        Parcel parcelObtain2 = Parcel.obtain();
        try {
            parcelObtain.writeInterfaceToken("com.google.android.gms.location.internal.IGeofencerCallbacks");
            parcelObtain.writeInt(statusCode);
            parcelObtain.writeStringArray(geofenceRequestIds);
            this.a.transact(2, parcelObtain, parcelObtain2, 0);
            parcelObtain2.readException();
        } finally {
            parcelObtain2.recycle();
            parcelObtain.recycle();
        }
    }
}
