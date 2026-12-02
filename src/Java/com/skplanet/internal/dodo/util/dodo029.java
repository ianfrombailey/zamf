package com.skplanet.internal.dodo.util;

import java.util.concurrent.Callable;
import java.util.concurrent.TimeUnit;

public class dodo029<T> implements Runnable, dodo037<T> {
    private volatile boolean _c;
    private boolean _d;
    private dodo033<T> _l;
    private T _r;
    private final dodo027 _rq;
    private Callable<T> _t;

    public dodo029(Callable<T> task, dodo027 req, dodo033<T> listener) {
        this._t = task;
        this._l = listener;
        this._rq = req;
    }

    @Override
    public void run() {
        T result = null;
        try {
            result = this._t.call();
        } catch (Throwable e) {
            e.printStackTrace();
        }
        this._r = result;
        this._d = true;
        if (this._l != null) {
            this._l.dodo032(this);
        }
    }

    @Override
    public boolean dodo035() {
        return this._c;
    }

    @Override
    public synchronized boolean dodo034() {
        return this._d;
    }

    public void waitDone() {
        get();
    }

    @Override
    public boolean dodo036(boolean mayInterruptIfRunning) {
        if (!this._c) {
            this._c = true;
        }
        return true;
    }

    @Override
    public T get() {
        while (!this._d) {
            try {
                wait();
            } catch (Exception e) {
                e.printStackTrace();
            }
        }
        return this._r;
    }

    @Override
    public T get(long timeout, TimeUnit unit) {
        return null;
    }

    @Override
    public dodo027 dodo028() {
        return this._rq;
    }
}
