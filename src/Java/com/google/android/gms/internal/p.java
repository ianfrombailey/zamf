package com.google.android.gms.internal;

import android.app.PendingIntent;
import android.content.ComponentName;
import android.content.Context;
import android.content.ServiceConnection;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.IInterface;
import android.os.Looper;
import android.os.Message;
import android.os.RemoteException;
import android.util.Log;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.common.GooglePlayServicesUtil;
import java.util.ArrayList;

public abstract class p<T extends IInterface> implements GooglePlayServicesClient {
    public static final String[] aE = {"service_esmobile", "service_googleme"};
    private p.e aA;
    private T at;
    private ArrayList<GooglePlayServicesClient.OnConnectionFailedListener> ax;
    private final String[] f;
    private final Context mContext;
    final Handler mHandler;
    final ArrayList<GooglePlayServicesClient.ConnectionCallbacks> av = new ArrayList<>();
    private boolean aw = false;
    private boolean ay = false;
    private final ArrayList<p.b<?>> az = new ArrayList<>();
    boolean aB = false;
    boolean aC = false;
    private final Object aD = new Object();
    private ArrayList<GooglePlayServicesClient.ConnectionCallbacks> au = new ArrayList<>();

    static final class a extends Handler {
        final p aF;

        public a(p aF, Looper looper) {
            super(looper);
            this.aF = aF;
        }

        @Override
        public void handleMessage(Message msg) {
            synchronized (p.a(this.aF)) {
                this.aF.aC = false;
            }
            if (msg.what == 3) {
                this.aF.a(new ConnectionResult(((Integer) msg.obj).intValue(), null));
                return;
            }
            if (msg.what == 4) {
                synchronized (p.b(this.aF)) {
                    if (this.aF.aB && this.aF.isConnected() && p.b(this.aF).contains(msg.obj)) {
                        ((GooglePlayServicesClient.ConnectionCallbacks) msg.obj).onConnected(this.aF.l());
                    }
                }
                return;
            }
            if (msg.what != 2 || this.aF.isConnected()) {
                if (msg.what == 2 || msg.what == 1) {
                    ((b) msg.obj).p();
                }
            }
        }
    }

    public static abstract class b<TListener> {
        final p aF;

        private TListener mListener;

        public b(p aF, TListener tlistener) {
            this.aF = aF;
            this.mListener = tlistener;
            synchronized (p.c(this.aF)) {
                p.c(this.aF).add(this);
            }
        }

        protected abstract void a(TListener tlistener);

        public void p() {
            TListener tlistener;
            synchronized (this) {
                tlistener = this.mListener;
            }
            a(tlistener);
        }

        public void q() {
            synchronized (this) {
                this.mListener = null;
            }
        }
    }

    public static abstract class c<TListener> extends p.b<TListener> {
        final p aF;

        protected final k O;

        public c(p aF, TListener tlistener, k kVar) {
            super(aF, tlistener);
            this.aF = aF;
            this.O = kVar;
        }

        @Override
        protected abstract void a(TListener tlistener);

        @Override
        public void p() {
            super.p();
        }

        @Override
        public void q() {
            super.q();
        }
    }

    public static final class d extends t.a {
        final p aF;

        protected d(p aF) {
            this.aF = aF;
        }

        @Override
        public void a(int i, IBinder iBinder, Bundle bundle) {
            this.aF.mHandler.sendMessage(this.aF.mHandler.obtainMessage(1, new f(this.aF, i, iBinder, bundle)));
        }
    }

    static final class e implements ServiceConnection {
        final p aF;

        e(p aF) {
            this.aF = aF;
        }

        @Override
        public void onServiceConnected(ComponentName component, IBinder binder) {
            this.aF.f(binder);
        }

        @Override
        public void onServiceDisconnected(ComponentName component) {
            p.a(this.aF, (IInterface) null);
            this.aF.m();
        }
    }

    public static final class f extends p.b<Boolean> {
        final p aF;

        public final Bundle aG;
        public final IBinder aH;
        public final int statusCode;

        public f(p aF, int i, IBinder iBinder, Bundle bundle) {
            super(aF, true);
            this.aF = aF;
            this.statusCode = i;
            this.aH = iBinder;
            this.aG = bundle;
        }

        protected void a(Boolean bool) {
            if (bool == null) {
                return;
            }
            switch (this.statusCode) {
                case 0:
                    try {
                        if (this.aF.c().equals(this.aH.getInterfaceDescriptor())) {
                            p.a(this.aF, this.aF.c(this.aH));
                            if (p.d(this.aF) != null) {
                                this.aF.k();
                                return;
                            }
                        }
                    } catch (RemoteException e) {
                    }
                    q.e(p.f(this.aF)).b(this.aF.b(), p.e(this.aF));
                    p.a(this.aF, (e) null);
                    p.a(this.aF, (IInterface) null);
                    this.aF.a(new ConnectionResult(8, null));
                    return;
                case 10:
                    throw new IllegalStateException("A fatal developer error has occurred. Check the logs for further information.");
                default:
                    this.aF.a(new ConnectionResult(this.statusCode, this.aG != null ? (PendingIntent) this.aG.getParcelable("pendingIntent") : null));
                    return;
            }
        }

    }

    protected p(Context context, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener, String... strArr) {
        this.mContext = (Context) x.d(context);
        this.au.add((GooglePlayServicesClient.ConnectionCallbacks) x.d(connectionCallbacks));
        this.ax = new ArrayList<>();
        this.ax.add((GooglePlayServicesClient.OnConnectionFailedListener) x.d(onConnectionFailedListener));
        this.mHandler = new a(this, context.getMainLooper());
        a(strArr);
        this.f = strArr;
    }

    static IInterface a(p pVar, IInterface iInterface) {
        pVar.at = iInterface;
        return iInterface;
    }

    static e a(p pVar, e eVar) {
        pVar.aA = eVar;
        return eVar;
    }

    static Object a(p pVar) {
        return pVar.aD;
    }

    static ArrayList b(p pVar) {
        return pVar.au;
    }

    static ArrayList c(p pVar) {
        return pVar.az;
    }

    static IInterface d(p pVar) {
        return pVar.at;
    }

    static e e(p pVar) {
        return pVar.aA;
    }

    static Context f(p pVar) {
        return pVar.mContext;
    }

    protected void a(ConnectionResult connectionResult) {
        this.mHandler.removeMessages(4);
        synchronized (this.ax) {
            this.ay = true;
            ArrayList<GooglePlayServicesClient.OnConnectionFailedListener> arrayList = this.ax;
            int size = arrayList.size();
            for (int i = 0; i < size; i++) {
                if (!this.aB) {
                    return;
                }
                if (this.ax.contains(arrayList.get(i))) {
                    arrayList.get(i).onConnectionFailed(connectionResult);
                }
            }
            this.ay = false;
        }
    }

    public final void a(p.b<?> bVar) {
        this.mHandler.sendMessage(this.mHandler.obtainMessage(2, bVar));
    }

    protected abstract void a(u uVar, p.d dVar) throws RemoteException;

    protected void a(String... strArr) {
    }

    protected abstract String b();

    protected abstract T c(IBinder iBinder);

    protected abstract String c();

    @Override
    public void connect() {
        this.aB = true;
        synchronized (this.aD) {
            this.aC = true;
        }
        int iIsGooglePlayServicesAvailable = GooglePlayServicesUtil.isGooglePlayServicesAvailable(this.mContext);
        if (iIsGooglePlayServicesAvailable != 0) {
            this.mHandler.sendMessage(this.mHandler.obtainMessage(3, Integer.valueOf(iIsGooglePlayServicesAvailable)));
            return;
        }
        if (this.aA != null) {
            Log.e("GmsClient", "Calling connect() while still connected, missing disconnect().");
            this.at = null;
            q.e(this.mContext).b(b(), this.aA);
        }
        this.aA = new e(this);
        if (q.e(this.mContext).a(b(), this.aA)) {
            return;
        }
        Log.e("GmsClient", "unable to connect to service: " + b());
        this.mHandler.sendMessage(this.mHandler.obtainMessage(3, 9));
    }

    @Override
    public void disconnect() {
        this.aB = false;
        synchronized (this.aD) {
            this.aC = false;
        }
        synchronized (this.az) {
            int size = this.az.size();
            for (int i = 0; i < size; i++) {
                this.az.get(i).q();
            }
            this.az.clear();
        }
        this.at = null;
        if (this.aA != null) {
            q.e(this.mContext).b(b(), this.aA);
            this.aA = null;
        }
    }

    protected final void f(IBinder iBinder) {
        try {
            a(u.a.h(iBinder), new d(this));
        } catch (RemoteException e2) {
            Log.w("GmsClient", "service died");
        }
    }

    public final Context getContext() {
        return this.mContext;
    }

    @Override
    public boolean isConnected() {
        return this.at != null;
    }

    @Override
    public boolean isConnecting() {
        boolean z;
        synchronized (this.aD) {
            z = this.aC;
        }
        return z;
    }

    @Override
    public boolean isConnectionCallbacksRegistered(GooglePlayServicesClient.ConnectionCallbacks listener) {
        boolean zContains;
        x.d(listener);
        synchronized (this.au) {
            zContains = this.au.contains(listener);
        }
        return zContains;
    }

    @Override
    public boolean isConnectionFailedListenerRegistered(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        boolean zContains;
        x.d(listener);
        synchronized (this.ax) {
            zContains = this.ax.contains(listener);
        }
        return zContains;
    }

    public final String[] j() {
        return this.f;
    }

    protected void k() {
        synchronized (this.au) {
            x.a(!this.aw);
            this.mHandler.removeMessages(4);
            this.aw = true;
            x.a(this.av.size() == 0);
            Bundle bundleL = l();
            ArrayList<GooglePlayServicesClient.ConnectionCallbacks> arrayList = this.au;
            int size = arrayList.size();
            for (int i = 0; i < size && this.aB && isConnected(); i++) {
                this.av.size();
                if (!this.av.contains(arrayList.get(i))) {
                    arrayList.get(i).onConnected(bundleL);
                }
            }
            this.av.clear();
            this.aw = false;
        }
    }

    protected Bundle l() {
        return null;
    }

    protected final void m() {
        this.mHandler.removeMessages(4);
        synchronized (this.au) {
            this.aw = true;
            ArrayList<GooglePlayServicesClient.ConnectionCallbacks> arrayList = this.au;
            int size = arrayList.size();
            for (int i = 0; i < size && this.aB; i++) {
                if (this.au.contains(arrayList.get(i))) {
                    arrayList.get(i).onDisconnected();
                }
            }
            this.aw = false;
        }
    }

    protected final void n() {
        if (!isConnected()) {
            throw new IllegalStateException("Not connected. Call connect() and wait for onConnected() to be called.");
        }
    }

    protected final T o() {
        n();
        return this.at;
    }

    @Override
    public void registerConnectionCallbacks(GooglePlayServicesClient.ConnectionCallbacks listener) {
        x.d(listener);
        synchronized (this.au) {
            if (this.au.contains(listener)) {
                Log.w("GmsClient", "registerConnectionCallbacks(): listener " + listener + " is already registered");
            } else {
                if (this.aw) {
                    this.au = new ArrayList<>(this.au);
                }
                this.au.add(listener);
            }
        }
        if (isConnected()) {
            this.mHandler.sendMessage(this.mHandler.obtainMessage(4, listener));
        }
    }

    @Override
    public void registerConnectionFailedListener(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        x.d(listener);
        synchronized (this.ax) {
            if (this.ax.contains(listener)) {
                Log.w("GmsClient", "registerConnectionFailedListener(): listener " + listener + " is already registered");
            } else {
                if (this.ay) {
                    this.ax = new ArrayList<>(this.ax);
                }
                this.ax.add(listener);
            }
        }
    }

    @Override
    public void unregisterConnectionCallbacks(GooglePlayServicesClient.ConnectionCallbacks listener) {
        x.d(listener);
        synchronized (this.au) {
            if (this.au != null) {
                if (this.aw) {
                    this.au = new ArrayList<>(this.au);
                }
                if (!this.au.remove(listener)) {
                    Log.w("GmsClient", "unregisterConnectionCallbacks(): listener " + listener + " not found");
                } else if (this.aw && !this.av.contains(listener)) {
                    this.av.add(listener);
                }
            }
        }
    }

    @Override
    public void unregisterConnectionFailedListener(GooglePlayServicesClient.OnConnectionFailedListener listener) {
        x.d(listener);
        synchronized (this.ax) {
            if (this.ax != null) {
                if (this.ay) {
                    this.ax = new ArrayList<>(this.ax);
                }
                if (!this.ax.remove(listener)) {
                    Log.w("GmsClient", "unregisterConnectionFailedListener(): listener " + listener + " not found");
                }
            }
        }
    }
}
