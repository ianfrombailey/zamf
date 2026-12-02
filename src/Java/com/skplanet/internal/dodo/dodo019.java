package com.skplanet.internal.dodo;

import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.ResultReceiver;
import com.skplanet.dodo.IapPlugin;
import com.skplanet.internal.dodo.util.dodo027;
import com.skplanet.internal.dodo.util.dodo031;
import com.skplanet.internal.dodo.util.dodo033;
import com.skplanet.internal.dodo.util.dodo037;

public class dodo019 {
    private final Handler _h = new Handler();
    private dodo031 _j;
    private final Object _o;

    private static native void _qSetup();

    private static native void _qTeardown();

    private native synchronized Object dodo016(Object obj, Object obj2);

    private native synchronized Object dodo017(Object obj, Object obj2);

    private native synchronized Object dodo018(Object obj, Object obj2);

    public static final dodo019 dodo010(IapPlugin plugin, Context ctx) {
        return new dodo019(ctx);
    }

    public void exitGracefully() {
        if (this._j != null) {
            this._j.shutdownNow0();
        }
        _qTeardown();
    }

    private dodo019(Context ctx) {
        this._o = ctx;
        _qSetup();
    }

    private dodo031 dodo011() {
        if (this._j == null) {
            this._j = new dodo031();
        }
        return this._j;
    }

    static class dodo012 implements dodo033<dodo043> {
        @Override
        public native void dodo032(dodo037<dodo043> dodo037Var);

        dodo012() {
        }
    }

    static class dodo013 extends ResultReceiver {
        private final dodo027 _rq;

        @Override
        protected native void onReceiveResult(int i, Bundle bundle);

        dodo013(dodo027 rq, Handler handler) {
            super(handler);
            this._rq = rq;
        }
    }
}
