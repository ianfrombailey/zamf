package com.google.android.gms.internal;

import android.content.Context;
import android.os.IBinder;
import android.os.IInterface;
import android.os.RemoteException;
import android.util.Log;
import com.google.android.gms.appstate.AppState;
import com.google.android.gms.appstate.AppStateBuffer;
import com.google.android.gms.appstate.OnSignOutCompleteListener;
import com.google.android.gms.appstate.OnStateDeletedListener;
import com.google.android.gms.appstate.OnStateListLoadedListener;
import com.google.android.gms.appstate.OnStateLoadedListener;
import com.google.android.gms.common.GooglePlayServicesClient;

public final class e extends p {
    private final String g;

    static final class a extends com.google.android.gms.internal.d {
        final com.google.android.gms.internal.e o;

        private final OnStateDeletedListener n;

        public a(com.google.android.gms.internal.e o, OnStateDeletedListener onStateDeletedListener) {
            this.o = o;
            this.n = (OnStateDeletedListener) x.b(onStateDeletedListener, "Listener must not be null");
        }

        @Override
        public void onStateDeleted(int statusCode, int stateKey) {
            this.o.a(new b(this.o, this.n, statusCode, stateKey));
        }
    }

    static final class b extends p.b<OnStateDeletedListener> {
        final com.google.android.gms.internal.e o;

        private final int p;
        private final int q;

        public b(com.google.android.gms.internal.e o, OnStateDeletedListener onStateDeletedListener, int i, int i2) {
            super(o, onStateDeletedListener);
            this.o = o;
            this.p = i;
            this.q = i2;
        }

        public void a(OnStateDeletedListener onStateDeletedListener) {
            onStateDeletedListener.onStateDeleted(this.p, this.q);
        }

    }

    static final class c extends com.google.android.gms.internal.d {
        final com.google.android.gms.internal.e o;

        private final OnStateListLoadedListener r;

        public c(com.google.android.gms.internal.e o, OnStateListLoadedListener onStateListLoadedListener) {
            this.o = o;
            this.r = (OnStateListLoadedListener) x.b(onStateListLoadedListener, "Listener must not be null");
        }

        @Override
        public void a(k kVar) {
            this.o.a(new d(this.o, this.r, kVar));
        }
    }

    static final class d extends p.c<OnStateListLoadedListener> {
        final com.google.android.gms.internal.e o;

        public d(com.google.android.gms.internal.e o, OnStateListLoadedListener onStateListLoadedListener, k kVar) {
            super(o, onStateListLoadedListener, kVar);
            this.o = o;
        }

        public void a(OnStateListLoadedListener onStateListLoadedListener) {
            onStateListLoadedListener.onStateListLoaded(this.O.getStatusCode(), new AppStateBuffer(this.O));
        }

    }

    static final class f extends p.c<OnStateLoadedListener> {
        final com.google.android.gms.internal.e o;

        private final int q;

        public f(com.google.android.gms.internal.e o, OnStateLoadedListener onStateLoadedListener, int i, k kVar) {
            super(o, onStateLoadedListener, kVar);
            this.o = o;
            this.q = i;
        }

        public void a(OnStateLoadedListener onStateLoadedListener) {
            byte[] localData;
            String conflictVersion;
            byte[] conflictData = null;
            AppStateBuffer appStateBuffer = new AppStateBuffer(this.O);
            try {
                if (appStateBuffer.getCount() > 0) {
                    AppState appState = appStateBuffer.get(0);
                    conflictVersion = appState.getConflictVersion();
                    localData = appState.getLocalData();
                    conflictData = appState.getConflictData();
                } else {
                    localData = null;
                    conflictVersion = null;
                }
            } finally {
                appStateBuffer.close();
            }
            int statusCode = this.O.getStatusCode();
            if (statusCode == 2000) {
                onStateLoadedListener.onStateConflict(this.q, conflictVersion, localData, conflictData);
            } else {
                onStateLoadedListener.onStateLoaded(statusCode, this.q, localData);
            }
        }

    }

    static final class g extends com.google.android.gms.internal.d {
        final com.google.android.gms.internal.e o;

        private final OnSignOutCompleteListener t;

        public g(com.google.android.gms.internal.e o, OnSignOutCompleteListener onSignOutCompleteListener) {
            this.o = o;
            this.t = (OnSignOutCompleteListener) x.b(onSignOutCompleteListener, "Listener must not be null");
        }

        @Override
        public void onSignOutComplete() {
            this.o.a(new h(this.o, this.t));
        }
    }

    static final class h extends p.b<OnSignOutCompleteListener> {
        final com.google.android.gms.internal.e o;

        public h(com.google.android.gms.internal.e o, OnSignOutCompleteListener onSignOutCompleteListener) {
            super(o, onSignOutCompleteListener);
            this.o = o;
        }

        public void a(OnSignOutCompleteListener onSignOutCompleteListener) {
            onSignOutCompleteListener.onSignOutComplete();
        }

    }

    public e(Context context, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener, String str, String[] strArr) {
        super(context, connectionCallbacks, onConnectionFailedListener, strArr);
        this.g = (String) x.d(str);
    }

    public void a(OnStateLoadedListener onStateLoadedListener, int i, byte[] bArr) {
        e$e binderC0037e;
        try {
            if (onStateLoadedListener == null) {
                binderC0037e = null;
            } else {
                binderC0037e = new e$e(this, onStateLoadedListener);
            }
            ((com.google.android.gms.internal.g) o()).a(binderC0037e, i, bArr);
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
            return;
        }
    }

    @Override
    protected void a(u uVar, p.d dVar) throws RemoteException {
        uVar.a(dVar, 3136100, getContext().getPackageName(), this.g, j());
    }

    @Override
    protected void a(String... strArr) {
        boolean z = false;
        for (String str : strArr) {
            if (str.equals("https://www.googleapis.com/auth/appstate")) {
                z = true;
            }
        }
        x.a(z, String.format("AppStateClient requires %s to function.", "https://www.googleapis.com/auth/appstate"));
    }

    protected com.google.android.gms.internal.g b(IBinder iBinder) {
        return com.google.android.gms.internal.g.a.e(iBinder);
    }

    @Override
    protected String b() {
        return "com.google.android.gms.appstate.service.START";
    }

    @Override
    protected IInterface c(IBinder iBinder) {
        return b(iBinder);
    }

    @Override
    protected String c() {
        return "com.google.android.gms.appstate.internal.IAppStateService";
    }

    public void deleteState(OnStateDeletedListener listener, int stateKey) {
        try {
            ((com.google.android.gms.internal.g) o()).b(new a(this, listener), stateKey);
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
        }
    }

    public int getMaxNumKeys() {
        try {
            return ((com.google.android.gms.internal.g) o()).getMaxNumKeys();
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
            return 2;
        }
    }

    public int getMaxStateSize() {
        try {
            return ((com.google.android.gms.internal.g) o()).getMaxStateSize();
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
            return 2;
        }
    }

    public void listStates(OnStateListLoadedListener listener) {
        try {
            ((com.google.android.gms.internal.g) o()).a(new c(this, listener));
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
        }
    }

    public void loadState(OnStateLoadedListener listener, int stateKey) {
        try {
            ((com.google.android.gms.internal.g) o()).a(new e$e(this, listener), stateKey);
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
        }
    }

    public void resolveState(OnStateLoadedListener listener, int stateKey, String resolvedVersion, byte[] resolvedData) {
        try {
            ((com.google.android.gms.internal.g) o()).a(new e$e(this, listener), stateKey, resolvedVersion, resolvedData);
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
        }
    }

    public void signOut(OnSignOutCompleteListener listener) {
        g gVar;
        try {
            if (listener == null) {
                gVar = null;
            } else {
                gVar = new g(this, listener);
            }
            ((com.google.android.gms.internal.g) o()).b(gVar);
        } catch (RemoteException e) {
            Log.w("AppStateClient", "service died");
            return;
        }
    }
}
