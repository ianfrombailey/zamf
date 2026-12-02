package com.flurry.android;

final class s extends bk {
    private a O;

    s(a aVar) {
        this.O = aVar;
    }

    @Override
    public final void a() {
        FlurryAgent.b(this.O.c, this.O.b);
    }
}
