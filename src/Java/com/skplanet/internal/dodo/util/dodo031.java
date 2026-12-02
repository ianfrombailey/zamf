package com.skplanet.internal.dodo.util;

import java.util.concurrent.Callable;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

public class dodo031 {
    private static final int CORE_POOL_SIZE = 4;
    private static final long KEEP_ALIVE_TIME = 30;
    private static final int MAX_POOL_SIZE = 4;
    private static final TimeUnit TIME_UNIT = TimeUnit.SECONDS;
    private final ThreadPoolExecutor _e = new ThreadPoolExecutor(4, 4, 30, TIME_UNIT, new LinkedBlockingQueue(), new dodo038());

    public <T> dodo037<T> dodo030(Callable<T> task, dodo027 req, dodo033<T> listener) {
        dodo029<T> rw = new dodo029<>(task, req, listener);
        this._e.execute(rw);
        return rw;
    }

    public <T> dodo037<T> dodo030(Callable<T> task, dodo027 req) {
        return dodo030(task, req, null);
    }

    public void shutdownNow0() {
        this._e.shutdownNow();
    }
}
