package com.google.android.gms.internal;

import android.app.PendingIntent;
import android.content.Context;
import android.net.Uri;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.ParcelFileDescriptor;
import android.os.RemoteException;
import android.util.Log;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.plus.PlusClient;
import com.google.android.gms.plus.model.moments.Moment;
import com.google.android.gms.plus.model.moments.MomentBuffer;
import com.google.android.gms.plus.model.people.Person;
import com.google.android.gms.plus.model.people.PersonBuffer;
import java.io.IOException;

public class dy extends p {
    private final String g;
    private final String[] gN;
    private final String ha;
    private final String hb;
    private Person hc;
    private final String[] hd;

    static final class a extends dv {
        final dy hf;

        private final PlusClient.OnMomentsLoadedListener he;

        public a(dy hf, PlusClient.OnMomentsLoadedListener onMomentsLoadedListener) {
            this.hf = hf;
            this.he = onMomentsLoadedListener;
        }

        @Override
        public void a(com.google.android.gms.internal.k kVar, String str, String str2) {
            if (kVar.h() != null) {
                kVar.h().getParcelable("pendingIntent");
            }
            this.hf.a(new b(this.hf, this.he, new ConnectionResult(kVar.getStatusCode(), null), kVar, str, str2));
        }
    }

    static final class b extends p.c<PlusClient.OnMomentsLoadedListener> {
        final dy hf;

        private final ConnectionResult hg;
        private final String hh;
        private final String hi;

        public b(dy hf, PlusClient.OnMomentsLoadedListener onMomentsLoadedListener, ConnectionResult connectionResult, com.google.android.gms.internal.k kVar, String str, String str2) {
            super(hf, onMomentsLoadedListener, kVar);
            this.hf = hf;
            this.hg = connectionResult;
            this.hh = str;
            this.hi = str2;
        }

        protected void a(PlusClient.OnMomentsLoadedListener onMomentsLoadedListener) {
            if (onMomentsLoadedListener != null) {
                onMomentsLoadedListener.onMomentsLoaded(this.hg, new MomentBuffer(this.O), this.hh, this.hi);
            }
        }

    }

    static final class c extends dv {
        final dy hf;

        private final PlusClient.a hj;

        public c(dy hf, PlusClient.a aVar) {
            this.hf = hf;
            this.hj = aVar;
        }

        @Override
        public void a(int i, Bundle bundle, ParcelFileDescriptor parcelFileDescriptor) {
            this.hf.a(new d(this.hf, this.hj, new ConnectionResult(i, bundle != null ? (PendingIntent) bundle.getParcelable("pendingIntent") : null), parcelFileDescriptor));
        }
    }

    static final class d extends p.b<PlusClient.a> {
        final dy hf;

        private final ConnectionResult hg;
        private final ParcelFileDescriptor hk;

        public d(dy hf, PlusClient.a aVar, ConnectionResult connectionResult, ParcelFileDescriptor parcelFileDescriptor) {
            super(hf, aVar);
            this.hf = hf;
            this.hg = connectionResult;
            this.hk = parcelFileDescriptor;
        }

        public void a(PlusClient.a aVar) {
            if (aVar != null) {
                aVar.a(this.hg, this.hk);
                return;
            }
            try {
                this.hk.close();
            } catch (IOException e) {
                Log.e("PlusClientImpl", "failed close", e);
            }
        }

        @Override
        public void q() {
            super.q();
        }
    }

    static final class e extends dv {
        final dy hf;

        private final PlusClient.OnPeopleLoadedListener hl;

        public e(dy hf, PlusClient.OnPeopleLoadedListener onPeopleLoadedListener) {
            this.hf = hf;
            this.hl = onPeopleLoadedListener;
        }

        @Override
        public void a(com.google.android.gms.internal.k kVar, String str) {
            if (kVar.h() != null) {
                kVar.h().getParcelable("pendingIntent");
            }
            this.hf.a(new f(this.hf, this.hl, new ConnectionResult(kVar.getStatusCode(), null), kVar, str));
        }
    }

    static final class f extends p.c<PlusClient.OnPeopleLoadedListener> {
        final dy hf;

        private final ConnectionResult hg;
        private final String hh;

        public f(dy hf, PlusClient.OnPeopleLoadedListener onPeopleLoadedListener, ConnectionResult connectionResult, com.google.android.gms.internal.k kVar, String str) {
            super(hf, onPeopleLoadedListener, kVar);
            this.hf = hf;
            this.hg = connectionResult;
            this.hh = str;
        }

        protected void a(PlusClient.OnPeopleLoadedListener onPeopleLoadedListener) {
            if (onPeopleLoadedListener != null) {
                onPeopleLoadedListener.onPeopleLoaded(this.hg, new PersonBuffer(this.O), this.hh);
            }
        }

    }

    static final class g extends dv {
        final dy hf;

        private final PlusClient.OnPersonLoadedListener hm;

        public g(dy hf, PlusClient.OnPersonLoadedListener onPersonLoadedListener) {
            this.hf = hf;
            this.hm = onPersonLoadedListener;
        }

        @Override
        public void a(int i, Bundle bundle, at atVar) {
            ConnectionResult connectionResult = new ConnectionResult(i, bundle != null ? (PendingIntent) bundle.getParcelable("pendingIntent") : null);
            if (atVar == null) {
                this.hf.a(new h(this.hf, this.hm, connectionResult, null));
            } else {
                this.hf.a(new h(this.hf, this.hm, connectionResult, (eq) atVar.a(eq.CREATOR)));
            }
        }
    }

    static final class h extends p.b<PlusClient.OnPersonLoadedListener> {
        final dy hf;

        private final ConnectionResult hg;
        private final Person hn;

        public h(dy hf, PlusClient.OnPersonLoadedListener onPersonLoadedListener, ConnectionResult connectionResult, Person person) {
            super(hf, onPersonLoadedListener);
            this.hf = hf;
            this.hg = connectionResult;
            this.hn = person;
        }

        protected void a(PlusClient.OnPersonLoadedListener onPersonLoadedListener) {
            if (onPersonLoadedListener != null) {
                onPersonLoadedListener.onPersonLoaded(this.hg, this.hn);
            }
        }

    }

    public static final class i extends t.a {
        final dy hf;

        private p.d cL;

        public i(dy hf, p.d dVar) {
            this.hf = hf;
            this.cL = dVar;
        }

        @Override
        public void a(int i, IBinder iBinder, Bundle bundle) {
            if (i == 0 && bundle != null && bundle.containsKey("loaded_person")) {
                dy.a(this.hf, eq.d(bundle.getByteArray("loaded_person")));
            }
            this.cL.a(i, iBinder, bundle);
        }
    }

    static final class j extends dv {
        final dy hf;

        private final PlusClient.b ho;

        public j(dy hf, PlusClient.b bVar) {
            this.hf = hf;
            this.ho = bVar;
        }

        @Override
        public void a(int i, Bundle bundle, Bundle bundle2) {
            this.hf.a(new k(this.hf, this.ho, new ConnectionResult(i, bundle != null ? (PendingIntent) bundle.getParcelable("pendingIntent") : null), bundle2 != null ? new du(bundle2) : null));
        }
    }

    static final class k extends p.b<PlusClient.b> {
        final dy hf;

        public final ConnectionResult gD;
        public final du hp;

        public k(dy hf, PlusClient.b bVar, ConnectionResult connectionResult, du duVar) {
            super(hf, bVar);
            this.hf = hf;
            this.gD = connectionResult;
            this.hp = duVar;
        }

        protected void a(PlusClient.b bVar) {
            if (bVar != null) {
                bVar.a(this.gD, this.hp);
            }
        }

    }

    static final class l extends dv {
        final dy hf;

        private final PlusClient.OnAccessRevokedListener hq;

        public l(dy hf, PlusClient.OnAccessRevokedListener onAccessRevokedListener) {
            this.hf = hf;
            this.hq = onAccessRevokedListener;
        }

        @Override
        public void b(int i, Bundle bundle) {
            this.hf.a(new m(this.hf, this.hq, new ConnectionResult(i, bundle != null ? (PendingIntent) bundle.getParcelable("pendingIntent") : null)));
        }
    }

    static final class m extends p.b<PlusClient.OnAccessRevokedListener> {
        final dy hf;

        private final ConnectionResult hg;

        public m(dy hf, PlusClient.OnAccessRevokedListener onAccessRevokedListener, ConnectionResult connectionResult) {
            super(hf, onAccessRevokedListener);
            this.hf = hf;
            this.hg = connectionResult;
        }

        protected void a(PlusClient.OnAccessRevokedListener onAccessRevokedListener) {
            this.hf.disconnect();
            if (onAccessRevokedListener != null) {
                onAccessRevokedListener.onAccessRevoked(this.hg);
            }
        }

    }

    public dy(Context context, String str, String str2, String str3, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener, String[] strArr, String[] strArr2, String[] strArr3) {
        super(context, connectionCallbacks, onConnectionFailedListener, strArr3);
        this.ha = str;
        this.hb = str2;
        this.g = str3;
        this.hd = strArr;
        this.gN = strArr2;
    }

    static Person a(dy dyVar, Person person) {
        dyVar.hc = person;
        return person;
    }

    protected dx W(IBinder iBinder) {
        return dx.a.V(iBinder);
    }

    @Override
    protected void a(u uVar, p.d dVar) throws RemoteException {
        Bundle bundle = new Bundle();
        bundle.putBoolean("skip_oob", false);
        bundle.putStringArray("request_visible_actions", this.hd);
        if (this.gN != null) {
            bundle.putStringArray("required_features", this.gN);
        }
        uVar.a(new i(this, dVar), 3136100, this.ha, this.hb, j(), this.g, bundle);
    }

    public void a(PlusClient.a aVar, Uri uri, int i2) {
        n();
        Bundle bundle = new Bundle();
        bundle.putInt("bounding_box", i2);
        c cVar = new c(this, aVar);
        try {
            ((dx) o()).a(cVar, uri, bundle);
        } catch (RemoteException e2) {
            cVar.a(8, (Bundle) null, (ParcelFileDescriptor) null);
        }
    }

    public void a(PlusClient.b bVar, String str) {
        n();
        j jVar = new j(this, bVar);
        try {
            ((dx) o()).a(jVar, str);
        } catch (RemoteException e2) {
            jVar.a(8, (Bundle) null, (Bundle) null);
        }
    }

    @Override
    protected String b() {
        return "com.google.android.gms.plus.service.START";
    }

    @Override
    protected IInterface c(IBinder iBinder) {
        return W(iBinder);
    }

    @Override
    protected String c() {
        return "com.google.android.gms.plus.internal.IPlusService";
    }

    public void clearDefaultAccount() {
        n();
        try {
            this.hc = null;
            ((dx) o()).clearDefaultAccount();
        } catch (RemoteException e2) {
            throw new IllegalStateException(e2);
        }
    }

    public String getAccountName() {
        n();
        try {
            return ((dx) o()).getAccountName();
        } catch (RemoteException e2) {
            throw new IllegalStateException(e2);
        }
    }

    public Person getCurrentPerson() {
        n();
        return this.hc;
    }

    public void loadMoments(PlusClient.OnMomentsLoadedListener listener, int maxResults, String pageToken, Uri targetUrl, String type, String userId) {
        n();
        a aVar = new a(this, listener);
        try {
            ((dx) o()).a(aVar, maxResults, pageToken, targetUrl, type, userId);
        } catch (RemoteException e2) {
            aVar.a(com.google.android.gms.internal.k.e(8), (String) null, (String) null);
        }
    }

    public void loadPeople(PlusClient.OnPeopleLoadedListener listener, int collection, int orderBy, int maxResults, String pageToken) {
        n();
        e eVar = new e(this, listener);
        try {
            ((dx) o()).a(eVar, collection, orderBy, maxResults, pageToken);
        } catch (RemoteException e2) {
            eVar.a(com.google.android.gms.internal.k.e(8), null);
        }
    }

    public void loadPerson(PlusClient.OnPersonLoadedListener listener, String userId) {
        n();
        g gVar = new g(this, listener);
        try {
            ((dx) o()).e(gVar, userId);
        } catch (RemoteException e2) {
            gVar.a(8, (Bundle) null, (at) null);
        }
    }

    public void removeMoment(String momentId) {
        n();
        try {
            ((dx) o()).removeMoment(momentId);
        } catch (RemoteException e2) {
            throw new IllegalStateException(e2);
        }
    }

    public void revokeAccessAndDisconnect(PlusClient.OnAccessRevokedListener listener) {
        n();
        clearDefaultAccount();
        try {
            ((dx) o()).c(new l(this, listener));
        } catch (RemoteException e2) {
            throw new IllegalStateException(e2);
        }
    }

    public void writeMoment(Moment moment) {
        n();
        try {
            ((dx) o()).a(at.a((ef) moment));
        } catch (RemoteException e2) {
            throw new IllegalStateException(e2);
        }
    }
}
