package com.sessionm.a;

import android.util.Log;
import com.sessionm.core.Session;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

public class h extends g {
    private static final String TAG = "SessionM.RequestQueue";
    private final j ag = new d();
    private final Map<String, List<g>> ah = new ConcurrentHashMap();
    private final List<i> ai = new ArrayList();
    private f aj;
    private f ak;

    public synchronized void c(f fVar) {
        try {
            this.ag.a(fVar);
        } catch (k e) {
            Log.e("SessionM.RequestQueue", "Request store exception", e);
        }
        if (Log.isLoggable("SessionM.RequestQueue", 3)) {
            Log.d("SessionM.RequestQueue", "Enqueued request: " + fVar + ", queue size: " + this.ag.getSize());
        }
        if (this.aj == null) {
            d(fVar);
        }
    }

    private synchronized void d(f fVar) {
        if (Log.isLoggable("SessionM.RequestQueue", 3)) {
            Log.d("SessionM.RequestQueue", "Start request: " + fVar);
        }
        if (this.aj != null) {
            throw new IllegalStateException("Invalid current request state");
        }
        this.aj = fVar;
        fVar.a((g) this);
        fVar.a(Session.getSession().getHttpClient());
        f fVarY = y();
        if (fVarY != null) {
            fVar.a(fVarY.m());
            fVar.i(fVarY.k().toString());
            fVar.h(fVarY.r());
        }
        fVar.send();
    }

    private synchronized void e(f fVar) {
        if (Log.isLoggable("SessionM.RequestQueue", 3)) {
            Log.d("SessionM.RequestQueue", "Finish request: " + fVar);
        }
        if (this.aj != fVar) {
            throw new IllegalStateException("Invalid current request state");
        }
        this.ag.b(fVar);
        this.ah.remove(fVar.getID());
        this.aj = null;
    }

    private synchronized void x() {
        f fVarD;
        try {
            fVarD = this.ag.d();
        } catch (k e) {
            Log.e("SessionM.RequestQueue", "Request store exception", e);
            fVarD = null;
        }
        if (Log.isLoggable("SessionM.RequestQueue", 3)) {
            Log.d("SessionM.RequestQueue", "Next request: " + fVarD + ", queue size: " + this.ag.getSize());
        }
        if (fVarD != null) {
            d(fVarD);
        }
    }

    @Override
    public void onRequestSent(f fVar) {
        synchronized (Session.getSession()) {
            synchronized (this) {
                if (this.ai != null) {
                    Iterator<i> it = this.ai.iterator();
                    while (it.hasNext()) {
                        it.next().onRequestSent(this, fVar);
                    }
                }
                List<g> list = this.ah.get(fVar.getID());
                if (list != null) {
                    Iterator<g> it2 = list.iterator();
                    while (it2.hasNext()) {
                        it2.next().onRequestSent(fVar);
                    }
                }
            }
        }
    }

    @Override
    public void onReplyReceived(f fVar) {
        synchronized (Session.getSession()) {
            synchronized (this) {
                List<g> list = this.ah.get(fVar.getID());
                if (list != null) {
                    Iterator<g> it = list.iterator();
                    while (it.hasNext()) {
                        it.next().onReplyReceived(fVar);
                    }
                }
                if (this.ai != null) {
                    Iterator<i> it2 = this.ai.iterator();
                    while (it2.hasNext()) {
                        it2.next().onReplyReceived(this, fVar);
                    }
                }
                f(fVar);
                e(fVar);
                x();
            }
        }
    }

    public synchronized void a(f fVar, g gVar) {
        List<g> arrayList = this.ah.get(fVar.getID());
        if (arrayList == null) {
            arrayList = new ArrayList<>();
        }
        arrayList.add(gVar);
        this.ah.put(fVar.getID(), arrayList);
    }

    public void a(i iVar) {
        if (!this.ai.contains(iVar)) {
            this.ai.add(iVar);
        }
    }

    public void b(i iVar) {
        this.ai.remove(iVar);
    }

    public f y() {
        return this.ak;
    }

    public void f(f fVar) {
        this.ak = fVar;
    }
}
