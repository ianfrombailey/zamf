package com.sessionm.a.a;

import java.util.concurrent.ThreadFactory;

// anonymous class of b, written out because proguard renamed its fields.
class b$2 implements ThreadFactory {
    final b aN;

    b$2(b aN) {
        this.aN = aN;
    }

    @Override
    public Thread newThread(Runnable runnable) {
        Thread thread = new Thread(runnable);
        thread.setName("SessionM Thread-" + b.E());
        return thread;
    }
}
