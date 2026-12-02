package com.google.android.gms.internal;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.RemoteException;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.panorama.PanoramaClient;

public class ds extends p {

    static final class a extends p.b<PanoramaClient.a> {
        final ds gF;

        public final ConnectionResult gD;
        public final Intent gE;
        public final int type;

        public a(ds gF, PanoramaClient.a aVar, ConnectionResult connectionResult, int i, Intent intent) {
            super(gF, aVar);
            this.gF = gF;
            this.gD = connectionResult;
            this.type = i;
            this.gE = intent;
        }

        protected void a(PanoramaClient.a aVar) {
            if (aVar != null) {
                aVar.a(this.gD, this.type, this.gE);
            }
        }

    }

    static final class b extends dq.a {
        final ds gF;

        private final PanoramaClient.a gG = null;
        private final PanoramaClient.OnPanoramaInfoLoadedListener gH;
        private final Uri gI;

        public b(ds gF, PanoramaClient.OnPanoramaInfoLoadedListener onPanoramaInfoLoadedListener, Uri uri) {
            this.gF = gF;
            this.gH = onPanoramaInfoLoadedListener;
            this.gI = uri;
        }

        @Override
        public void a(int i, Bundle bundle, int i2, Intent intent) {
            if (this.gI != null) {
                this.gF.getContext().revokeUriPermission(this.gI, 1);
            }
            ConnectionResult connectionResult = new ConnectionResult(i, bundle != null ? (PendingIntent) bundle.getParcelable("pendingIntent") : null);
            if (this.gG != null) {
                this.gF.a(new ds.a(this.gF, this.gG, connectionResult, i2, intent));
            } else {
                this.gF.a(new c(this.gF, this.gH, connectionResult, intent));
            }
        }
    }

    static final class c extends p.b<PanoramaClient.OnPanoramaInfoLoadedListener> {
        final ds gF;

        private final ConnectionResult gD;
        private final Intent gE;

        public c(ds gF, PanoramaClient.OnPanoramaInfoLoadedListener onPanoramaInfoLoadedListener, ConnectionResult connectionResult, Intent intent) {
            super(gF, onPanoramaInfoLoadedListener);
            this.gF = gF;
            this.gD = connectionResult;
            this.gE = intent;
        }

        protected void a(PanoramaClient.OnPanoramaInfoLoadedListener onPanoramaInfoLoadedListener) {
            if (onPanoramaInfoLoadedListener != null) {
                onPanoramaInfoLoadedListener.onPanoramaInfoLoaded(this.gD, this.gE);
            }
        }

    }

    public ds(Context context, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener) {
        super(context, connectionCallbacks, onConnectionFailedListener, (String[]) null);
    }

    public dr T(IBinder iBinder) {
        return dr.a.S(iBinder);
    }

    public void a(b bVar, Uri uri, Bundle bundle, boolean z) {
        n();
        if (z) {
            getContext().grantUriPermission("com.google.android.gms", uri, 1);
        }
        try {
            ((dr) o()).a(bVar, uri, bundle, z);
        } catch (RemoteException e) {
            bVar.a(8, null, 0, null);
        }
    }

    @Override
    protected void a(u uVar, p.d dVar) throws RemoteException {
        uVar.a(dVar, 3136100, getContext().getPackageName(), new Bundle());
    }

    public void a(PanoramaClient.OnPanoramaInfoLoadedListener onPanoramaInfoLoadedListener, Uri uri, boolean z) {
        a(new b(this, onPanoramaInfoLoadedListener, z ? uri : null), uri, null, z);
    }

    @Override
    protected String b() {
        return "com.google.android.gms.panorama.service.START";
    }

    @Override
    public IInterface c(IBinder iBinder) {
        return T(iBinder);
    }

    @Override
    protected String c() {
        return "com.google.android.gms.panorama.internal.IPanoramaService";
    }
}
