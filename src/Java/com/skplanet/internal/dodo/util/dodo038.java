package com.skplanet.internal.dodo.util;

import android.os.Process;
import java.util.concurrent.ThreadFactory;
import java.util.concurrent.atomic.AtomicInteger;

class dodo038 implements ThreadFactory {
    private AtomicInteger mThreadNumber = new AtomicInteger(1);
    private final String mNamePrefix;

    public dodo038() {
        this.mNamePrefix = "tpool-";
    }

    @Override
    public Thread newThread(Runnable r) {
        return new Thread(r, this.mNamePrefix + this.mThreadNumber.getAndIncrement()) {
            @Override
            public void run() {
                Process.setThreadPriority(10);
                super.run();
            }
        };
    }
}
