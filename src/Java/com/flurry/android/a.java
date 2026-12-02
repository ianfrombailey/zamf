package com.flurry.android;

import android.content.Context;

final class a extends bk {
    private boolean a;
    final Context b;
    final FlurryAgent c;

    a(FlurryAgent flurryAgent, boolean z, Context context) {
        this.c = flurryAgent;
        this.a = z;
        this.b = context;
    }

    @Override
    public final void a() {
        FlurryAgent.b(this.c);
        FlurryAgent.c(this.c);
        if (!this.a) {
            FlurryAgent.d(this.c).postDelayed(new s(this), FlurryAgent.y());
        }
        if (FlurryAgent.n()) {
            db.c("FlurryAgent", "Attempting to persist AdLogs");
            this.c.Q.S();
            db.c("FlurryAgent", "Attempting to persist FreqCap");
            this.c.Q.U();
        }
    }
}
