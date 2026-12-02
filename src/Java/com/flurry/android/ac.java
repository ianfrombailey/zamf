package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.ScheduledFuture;
import java.util.concurrent.TimeUnit;

final class ac extends RelativeLayout {
    private static String d = "FlurryAgent";
    private final Context J;
    private final FlurryAds am;
    private final String an;
    private final ViewGroup ao;
    private long ap;
    private final ScheduledExecutorService aq;
    private final Runnable ar;
    private ScheduledFuture<?> as;

    static boolean a(ac acVar) {
        p pVarK = acVar.k();
        return pVarK != null && pVarK.shouldRotate();
    }

    static Runnable b(ac acVar) {
        return acVar.ar;
    }

    static void c(ac acVar) {
        String str = "Rotating banner for adSpace: " + acVar.an;
        acVar.am.a(acVar.J, acVar.an, FlurryAdSize.BANNER_BOTTOM, acVar.ao, 1L);
    }

    public ac(FlurryAds flurryAds, Context context, String str, ViewGroup viewGroup) {
        super(context);
        this.aq = Executors.newSingleThreadScheduledExecutor();
        this.ar = new g(this);
        this.am = flurryAds;
        this.J = context;
        this.an = str;
        this.ao = viewGroup;
    }

    public final ViewGroup h() {
        return this.ao;
    }

    public final synchronized void a(long j) {
        if (this.ap != j) {
            j();
            this.ap = j;
            if (this.as == null && 0 != this.ap) {
                String str = "schedule banner rotation for adSpace = " + this.an + " with fixed rate in milliseconds = " + this.ap;
                this.as = this.aq.scheduleAtFixedRate(new ay(this), this.ap, this.ap, TimeUnit.MILLISECONDS);
            }
        }
    }

    private synchronized void i() {
        j();
        this.ap = 0L;
        removeCallbacks(this.ar);
    }

    private void j() {
        if (this.as != null) {
            String str = "cancel banner rotation for adSpace = " + this.an + " with fixed rate in milliseconds = " + this.ap;
            this.as.cancel(true);
            this.as = null;
        }
    }

    public final void stop() {
        i();
        p pVarK = k();
        if (pVarK != null) {
            pVarK.stop();
        }
    }

    private p k() {
        if (getChildCount() < 1) {
            return null;
        }
        try {
            return (p) getChildAt(0);
        } catch (ClassCastException e) {
            return null;
        }
    }
}
