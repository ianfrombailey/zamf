package com.google.android.gms.internal;

import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.os.Handler;
import android.os.IBinder;
import android.os.Message;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;

public final class q implements Handler.Callback {
    private static q aI;
    private final Context aJ;
    private final HashMap<String, a> aK = new HashMap<>();
    private final Handler mHandler;

    static final class a {
        final q aR;

        private final String aL;
        private boolean aO;
        private IBinder aP;
        private ComponentName aQ;
        private final q$a$a aM = new q$a$a(this);
        private final HashSet<p.e> aN = new HashSet<>();
        private int mState = 0;

        public a(q aR, String str) {
            this.aR = aR;
            this.aL = str;
        }

        static int a(a aVar, int i) {
            aVar.mState = i;
            return i;
        }

        static ComponentName a(a aVar, ComponentName componentName) {
            aVar.aQ = componentName;
            return componentName;
        }

        static IBinder a(a aVar, IBinder iBinder) {
            aVar.aP = iBinder;
            return iBinder;
        }

        static HashSet a(a aVar) {
            return aVar.aN;
        }

        public void a(p.e eVar) {
            this.aN.add(eVar);
        }

        public void b(p.e eVar) {
            this.aN.remove(eVar);
        }

        public void b(boolean z) {
            this.aO = z;
        }

        public boolean c(p.e eVar) {
            return this.aN.contains(eVar);
        }

        public IBinder getBinder() {
            return this.aP;
        }

        public ComponentName getComponentName() {
            return this.aQ;
        }

        public int getState() {
            return this.mState;
        }

        public boolean isBound() {
            return this.aO;
        }

        public q$a$a r() {
            return this.aM;
        }

        public String s() {
            return this.aL;
        }

        public boolean t() {
            return this.aN.isEmpty();
        }
    }

    private q(Context context) {
        this.mHandler = new Handler(context.getMainLooper(), this);
        this.aJ = context.getApplicationContext();
    }

    static HashMap a(q qVar) {
        return qVar.aK;
    }

    public static q e(Context context) {
        if (aI == null) {
            aI = new q(context.getApplicationContext());
        }
        return aI;
    }

    public boolean a(String str, p.e eVar) {
        boolean zIsBound;
        synchronized (this.aK) {
            a aVar = this.aK.get(str);
            if (aVar != null) {
                this.mHandler.removeMessages(0, aVar);
                if (!aVar.c(eVar)) {
                    aVar.a(eVar);
                    switch (aVar.getState()) {
                        case 1:
                            eVar.onServiceConnected(aVar.getComponentName(), aVar.getBinder());
                            break;
                        case 2:
                            aVar.b(this.aJ.bindService(new Intent(str), aVar.r(), 129));
                            break;
                    }
                } else {
                    throw new IllegalStateException("Trying to bind a GmsServiceConnection that was already connected before.  startServiceAction=" + str);
                }
            } else {
                aVar = new a(this, str);
                aVar.a(eVar);
                aVar.b(this.aJ.bindService(new Intent(str), aVar.r(), 129));
                this.aK.put(str, aVar);
            }
            zIsBound = aVar.isBound();
        }
        return zIsBound;
    }

    public void b(String str, p.e eVar) {
        synchronized (this.aK) {
            a aVar = this.aK.get(str);
            if (aVar == null) {
                throw new IllegalStateException("Nonexistent connection status for service action: " + str);
            }
            if (!aVar.c(eVar)) {
                throw new IllegalStateException("Trying to unbind a GmsServiceConnection  that was not bound before.  startServiceAction=" + str);
            }
            aVar.b(eVar);
            if (aVar.t()) {
                this.mHandler.sendMessageDelayed(this.mHandler.obtainMessage(0, aVar), 5000L);
            }
        }
    }

    @Override
    public boolean handleMessage(Message msg) {
        switch (msg.what) {
            case 0:
                a aVar = (a) msg.obj;
                synchronized (this.aK) {
                    if (aVar.t()) {
                        this.aJ.unbindService(aVar.r());
                        this.aK.remove(aVar.s());
                    }
                }
                return true;
            default:
                return false;
        }
    }
}
