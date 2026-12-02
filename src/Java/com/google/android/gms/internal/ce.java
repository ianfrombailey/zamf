package com.google.android.gms.internal;

import android.app.PendingIntent;
import android.content.Context;
import android.location.Location;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Looper;
import android.os.RemoteException;
import android.util.Log;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.location.LocationClient;
import com.google.android.gms.location.LocationListener;
import com.google.android.gms.location.LocationRequest;
import com.google.android.gms.location.LocationStatusCodes;
import java.util.List;

public class ce extends p {
    private final ch<cc> eE;
    private final cd eJ;
    private final String eK;

    static final class a extends p.b<LocationClient.OnAddGeofencesResultListener> {
        final ce eM;

        private final String[] eL;
        private final int p;

        public a(ce eM, LocationClient.OnAddGeofencesResultListener onAddGeofencesResultListener, int i, String[] strArr) {
            super(eM, onAddGeofencesResultListener);
            this.eM = eM;
            this.p = LocationStatusCodes.J(i);
            this.eL = strArr;
        }

        protected void a(LocationClient.OnAddGeofencesResultListener onAddGeofencesResultListener) {
            if (onAddGeofencesResultListener != null) {
                onAddGeofencesResultListener.onAddGeofencesResult(this.p, this.eL);
            }
        }

    }

    static final class b extends cb.a {
        final ce eM;

        private final LocationClient.OnAddGeofencesResultListener eN;
        private final LocationClient.OnRemoveGeofencesResultListener eO;

        public b(ce eM, LocationClient.OnAddGeofencesResultListener onAddGeofencesResultListener) {
            this.eM = eM;
            this.eN = onAddGeofencesResultListener;
            this.eO = null;
        }

        public b(ce eM, LocationClient.OnRemoveGeofencesResultListener onRemoveGeofencesResultListener) {
            this.eM = eM;
            this.eO = onRemoveGeofencesResultListener;
            this.eN = null;
        }

        @Override
        public void onAddGeofencesResult(int statusCode, String[] geofenceRequestIds) throws RemoteException {
            this.eM.a(new ce.a(this.eM, this.eN, statusCode, geofenceRequestIds));
        }

        @Override
        public void onRemoveGeofencesByPendingIntentResult(int statusCode, PendingIntent pendingIntent) {
            this.eM.a(new d(this.eM, 1, this.eO, statusCode, pendingIntent));
        }

        @Override
        public void onRemoveGeofencesByRequestIdsResult(int statusCode, String[] geofenceRequestIds) {
            this.eM.a(new d(this.eM, 2, this.eO, statusCode, geofenceRequestIds));
        }
    }

    static final class c implements ch {
        final ce eM;

        private c(ce eM) {
            this.eM = eM;
        }

        public cc az() {
            return (cc) ce.b(this.eM);
        }

        @Override
        public void n() {
            ce.a(this.eM);
        }

        @Override
        public IInterface o() {
            return az();
        }
    }

    static final class d extends p.b<LocationClient.OnRemoveGeofencesResultListener> {
        final ce eM;

        private final String[] eL;
        private final int eP;
        private final PendingIntent mPendingIntent;
        private final int p;

        public d(ce eM, int i, LocationClient.OnRemoveGeofencesResultListener onRemoveGeofencesResultListener, int i2, PendingIntent pendingIntent) {
            super(eM, onRemoveGeofencesResultListener);
            this.eM = eM;
            n.a(i == 1);
            this.eP = i;
            this.p = LocationStatusCodes.J(i2);
            this.mPendingIntent = pendingIntent;
            this.eL = null;
        }

        public d(ce eM, int i, LocationClient.OnRemoveGeofencesResultListener onRemoveGeofencesResultListener, int i2, String[] strArr) {
            super(eM, onRemoveGeofencesResultListener);
            this.eM = eM;
            n.a(i == 2);
            this.eP = i;
            this.p = LocationStatusCodes.J(i2);
            this.eL = strArr;
            this.mPendingIntent = null;
        }

        protected void a(LocationClient.OnRemoveGeofencesResultListener onRemoveGeofencesResultListener) {
            if (onRemoveGeofencesResultListener != null) {
                switch (this.eP) {
                    case 1:
                        onRemoveGeofencesResultListener.onRemoveGeofencesByPendingIntentResult(this.p, this.mPendingIntent);
                        break;
                    case 2:
                        onRemoveGeofencesResultListener.onRemoveGeofencesByRequestIdsResult(this.p, this.eL);
                        break;
                    default:
                        Log.wtf("LocationClientImpl", "Unsupported action: " + this.eP);
                        break;
                }
            }
        }

    }

    public ce(Context context, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener, String str) {
        super(context, connectionCallbacks, onConnectionFailedListener, new String[0]);
        this.eE = new c(this);
        this.eJ = new cd(context, this.eE);
        this.eK = str;
    }

    static void a(ce ceVar) {
        ceVar.n();
    }

    static IInterface b(ce ceVar) {
        return ceVar.o();
    }

    @Override
    protected void a(u uVar, p.d dVar) throws RemoteException {
        Bundle bundle = new Bundle();
        bundle.putString("client_name", this.eK);
        uVar.e(dVar, 3136100, getContext().getPackageName(), bundle);
    }

    public void addGeofences(List<cf> geofences, PendingIntent pendingIntent, LocationClient.OnAddGeofencesResultListener listener) {
        b bVar;
        n();
        x.b(geofences != null && geofences.size() > 0, "At least one geofence must be specified.");
        x.b(pendingIntent, "PendingIntent must be specified.");
        x.b(listener, "OnAddGeofencesResultListener not provided.");
        try {
            if (listener == null) {
                bVar = null;
            } else {
                bVar = new b(this, listener);
            }
            ((cc) o()).a(geofences, pendingIntent, bVar, getContext().getPackageName());
        } catch (RemoteException e) {
            throw new IllegalStateException(e);
        }
    }

    @Override
    protected String b() {
        return "com.google.android.location.internal.GoogleLocationManagerService.START";
    }

    @Override
    protected IInterface c(IBinder iBinder) {
        return q(iBinder);
    }

    @Override
    protected String c() {
        return "com.google.android.gms.location.internal.IGoogleLocationManagerService";
    }

    @Override
    public void disconnect() {
        synchronized (this.eJ) {
            if (isConnected()) {
                this.eJ.removeAllListeners();
            }
            super.disconnect();
        }
    }

    public Location getLastLocation() {
        return this.eJ.getLastLocation();
    }

    protected cc q(IBinder iBinder) {
        return cc.a.p(iBinder);
    }

    public void removeActivityUpdates(PendingIntent callbackIntent) {
        n();
        x.d(callbackIntent);
        try {
            ((cc) o()).removeActivityUpdates(callbackIntent);
        } catch (RemoteException e) {
            throw new IllegalStateException(e);
        }
    }

    public void removeGeofences(PendingIntent pendingIntent, LocationClient.OnRemoveGeofencesResultListener listener) {
        b bVar;
        n();
        x.b(pendingIntent, "PendingIntent must be specified.");
        x.b(listener, "OnRemoveGeofencesResultListener not provided.");
        try {
            if (listener == null) {
                bVar = null;
            } else {
                bVar = new b(this, listener);
            }
            ((cc) o()).a(pendingIntent, bVar, getContext().getPackageName());
        } catch (RemoteException e) {
            throw new IllegalStateException(e);
        }
    }

    public void removeGeofences(List<String> geofenceRequestIds, LocationClient.OnRemoveGeofencesResultListener listener) {
        b bVar;
        n();
        x.b(geofenceRequestIds != null && geofenceRequestIds.size() > 0, "geofenceRequestIds can't be null nor empty.");
        x.b(listener, "OnRemoveGeofencesResultListener not provided.");
        String[] strArr = (String[]) geofenceRequestIds.toArray(new String[0]);
        try {
            if (listener == null) {
                bVar = null;
            } else {
                bVar = new b(this, listener);
            }
            ((cc) o()).a(strArr, bVar, getContext().getPackageName());
        } catch (RemoteException e) {
            throw new IllegalStateException(e);
        }
    }

    public void removeLocationUpdates(PendingIntent callbackIntent) {
        this.eJ.removeLocationUpdates(callbackIntent);
    }

    public void removeLocationUpdates(LocationListener listener) {
        this.eJ.removeLocationUpdates(listener);
    }

    public void requestActivityUpdates(long detectionIntervalMillis, PendingIntent callbackIntent) {
        n();
        x.d(callbackIntent);
        x.b(detectionIntervalMillis >= 0, "detectionIntervalMillis must be >= 0");
        try {
            ((cc) o()).a(detectionIntervalMillis, true, callbackIntent);
        } catch (RemoteException e) {
            throw new IllegalStateException(e);
        }
    }

    public void requestLocationUpdates(LocationRequest request, PendingIntent callbackIntent) {
        this.eJ.requestLocationUpdates(request, callbackIntent);
    }

    public void requestLocationUpdates(LocationRequest request, LocationListener listener) {
        requestLocationUpdates(request, listener, null);
    }

    public void requestLocationUpdates(LocationRequest request, LocationListener listener, Looper looper) {
        synchronized (this.eJ) {
            this.eJ.requestLocationUpdates(request, listener, looper);
        }
    }
}
