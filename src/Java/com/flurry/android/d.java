package com.flurry.android;

import android.content.Context;

final class d extends bk {
    private Context b;
    private FlurryAgent c;
    private boolean f;

    d(FlurryAgent flurryAgent, Context context, boolean z) {
        this.c = flurryAgent;
        this.b = context;
        this.f = z;
    }

    @Override
    public final void a() {
        if (!FlurryAgent.a(this.c)) {
            FlurryAgent.a(this.c, this.b);
        }
        FlurryAgent.a(this.c, this.b, this.f);
    }
}
