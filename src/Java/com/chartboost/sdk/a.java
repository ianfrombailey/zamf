package com.chartboost.sdk;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateDisplayedByDefaultController;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateOther;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDismissal;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import com.chartboost.sdk.impl.n;
import com.chartboost.sdk.impl.r;
import com.chartboost.sdk.impl.s;

public final class a {
    private Chartboost a;
    private Activity b;
    private r c;
    private boolean d = false;
    private boolean e = false;
    private boolean f = false;
    private s g;
    private s h;

    static Chartboost a(a aVar) {
        return aVar.a;
    }

    protected a(Chartboost chartboost, Activity activity) {
        this.a = chartboost;
        this.b = activity;
    }

    protected void a(Activity activity) {
        this.b = activity;
    }

    protected void a(a$a c0002a) {
        if (c0002a.a) {
            b();
        } else if (c0002a.b != null) {
            b(c0002a.b);
        }
    }

    private void b(com.chartboost.sdk.impl.a aVar) {
        if (!this.e) {
            aVar.c = CBImpressionStateWaitingForDisplay;
            if (!aVar.f.b()) {
                if (aVar.f.d != null) {
                    aVar.f.d.a();
                    return;
                }
                return;
            }
            if (aVar.i) {
                aVar.i = false;
                this.g = new s(this.b, aVar.f.d());
                this.b.addContentView(this.g, new FrameLayout.LayoutParams(-1, -1));
                aVar.c = CBImpressionStateDisplayedByDefaultController;
                aVar.h = this.g;
                this.e = true;
                return;
            }
            this.g = new s(this.b, aVar.f.d());
            this.b.addContentView(this.g, new FrameLayout.LayoutParams(-1, -1));
            this.g.b().a();
            n.b bVar = n.b.CBAnimationTypePerspectiveRotate;
            if (aVar.d == CBImpressionTypeMoreApps) {
                bVar = n.b.CBAnimationTypePerspectiveZoom;
            }
            if (aVar.a.optInt("animation") != 0) {
                bVar = n.b.values()[aVar.a.optInt("animation")];
            }
            aVar.c = CBImpressionStateDisplayedByDefaultController;
            aVar.h = this.g;
            n.a(bVar, aVar);
            this.e = true;
            ChartboostDelegate delegate = this.a.getDelegate();
            if (delegate != null) {
                if (aVar.d == CBImpressionTypeInterstitial) {
                    delegate.didShowInterstitial(aVar.e);
                } else if (aVar.d == CBImpressionTypeMoreApps) {
                    delegate.didShowMoreApps();
                }
            }
        }
    }

    public void a(com.chartboost.sdk.impl.a aVar, boolean z) {
        this.e = false;
        if (!z) {
            this.f = true;
        }
        aVar.c = CBImpressionStateWaitingForDismissal;
        n.b bVar = n.b.CBAnimationTypePerspectiveRotate;
        if (aVar.d == CBImpressionTypeMoreApps) {
            bVar = n.b.CBAnimationTypePerspectiveZoom;
        }
        if (aVar.a.optInt("animation") != 0) {
            bVar = n.b.values()[aVar.a.optInt("animation")];
        }
        n.b(bVar, aVar, c(aVar));
    }

    public void a(com.chartboost.sdk.impl.a aVar) {
        this.e = false;
        new b(this, aVar, true).run();
        if (aVar.c == CBImpressionStateDisplayedByDefaultController) {
            aVar.c = CBImpressionStateWaitingForDisplay;
        } else {
            aVar.c = CBImpressionStateOther;
        }
        aVar.c();
        try {
            ((ViewGroup) this.g.getParent()).removeView(this.g);
        } catch (Exception e) {
        }
    }

    private void b() {
        this.c = new r(this.b);
        this.h = new s(this.b, this.c);
        this.h.b().a(true);
        this.b.addContentView(this.h, new FrameLayout.LayoutParams(-1, -1));
        this.h.b().a();
        this.h.b().a((View) this.c.getParent());
        this.d = true;
    }

    public void a(boolean z) {
        if (a()) {
            try {
                ((ViewGroup) this.h.getParent()).removeView(this.h);
            } catch (Exception e) {
                e.printStackTrace();
            }
            this.c = null;
            this.h = null;
            this.d = false;
            if (!this.f && z && this.a.getImpressionsUseActivities() && !this.e && (this.b instanceof CBImpressionActivity)) {
                this.a.c();
                this.b.finish();
            }
        }
    }

    public void b(com.chartboost.sdk.impl.a aVar, boolean z) {
        if (this.g != null) {
            try {
                ((ViewGroup) this.g.getParent()).removeView(this.g);
            } catch (Exception e) {
                e.printStackTrace();
            }
            aVar.b();
            this.g = null;
            this.f = false;
            if (this.a.getImpressionsUseActivities() && !z && !this.d && (this.b instanceof CBImpressionActivity)) {
                this.a.c();
                this.b.finish();
            }
        }
    }

    static class b implements Runnable {
        final a a;

        private com.chartboost.sdk.impl.a b;
        private boolean c;

        public b(a a, com.chartboost.sdk.impl.a aVar, boolean z) {
            this.a = a;
            this.b = aVar;
            this.c = z;
        }

        @Override
        public void run() {
            if (this.b.c == CBImpressionStateWaitingForDismissal) {
                this.b.c = CBImpressionStateOther;
                this.a.b(this.b, this.c);
            }
        }
    }

    private n.a c(com.chartboost.sdk.impl.a aVar) {
        return new a$1(this);
    }

    protected boolean a() {
        return this.d;
    }
}
