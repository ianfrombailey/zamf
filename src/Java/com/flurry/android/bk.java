package com.flurry.android;

abstract class bk implements Runnable {
    public bk() {
    }

    public abstract void a();

    @Override
    public final void run() {
        try {
            a();
        } catch (Throwable th) {
            th.printStackTrace();
            db.b("FlurryAgent", "", th);
        }
    }
}
