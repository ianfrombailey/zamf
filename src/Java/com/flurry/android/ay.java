package com.flurry.android;

final class ay implements Runnable {
    private ac n;

    ay(ac acVar) {
        this.n = acVar;
    }

    @Override
    public final void run() {
        if (ac.a(this.n)) {
            this.n.post(ac.b(this.n));
        }
    }
}
