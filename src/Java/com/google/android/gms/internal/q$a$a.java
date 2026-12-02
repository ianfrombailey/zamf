package com.google.android.gms.internal;

import android.content.ComponentName;
import android.content.ServiceConnection;
import android.os.IBinder;
import java.util.Iterator;

// java can't nest a class named a inside a class named a, so the dex's q$a$a is written at top level.
public class q$a$a implements ServiceConnection {
    final q.a aS;

    public q$a$a(q.a aS) {
        this.aS = aS;
    }

    @Override
    public void onServiceConnected(ComponentName component, IBinder binder) {
        synchronized (q.a(this.aS.aR)) {
            q.a.a(this.aS, binder);
            q.a.a(this.aS, component);
            Iterator it = q.a.a(this.aS).iterator();
            while (it.hasNext()) {
                ((p.e) it.next()).onServiceConnected(component, binder);
            }
            q.a.a(this.aS, 1);
        }
    }

    @Override
    public void onServiceDisconnected(ComponentName component) {
        synchronized (q.a(this.aS.aR)) {
            q.a.a(this.aS, (IBinder) null);
            q.a.a(this.aS, component);
            Iterator it = q.a.a(this.aS).iterator();
            while (it.hasNext()) {
                ((p.e) it.next()).onServiceDisconnected(component);
            }
            q.a.a(this.aS, 2);
        }
    }
}
