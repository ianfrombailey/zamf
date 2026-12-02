package com.google.android.gms.internal;

import com.google.android.gms.appstate.OnStateLoadedListener;

// java can't nest a class named e inside a class named e, so the dex's e$e is written at top level.
final class e$e extends com.google.android.gms.internal.d {
    final com.google.android.gms.internal.e o;

    private final OnStateLoadedListener s;

    public e$e(com.google.android.gms.internal.e o, OnStateLoadedListener onStateLoadedListener) {
        this.o = o;
        this.s = (OnStateLoadedListener) x.b(onStateLoadedListener, "Listener must not be null");
    }

    @Override
    public void a(int i, k kVar) {
        this.o.a(new com.google.android.gms.internal.e.f(this.o, this.s, i, kVar));
    }
}
