package com.google.common.util.concurrent;

import com.google.common.annotations.Beta;
import com.google.common.collect.ForwardingObject;
import java.util.concurrent.Executor;

@Beta
@Deprecated
public abstract class ForwardingService extends ForwardingObject implements Service {
    @Override
    protected abstract Service delegate();

    protected ForwardingService() {
    }

    @Override
    public ListenableFuture<Service.State> start() {
        return delegate().start();
    }

    @Override
    public Service.State state() {
        return delegate().state();
    }

    @Override
    public ListenableFuture<Service.State> stop() {
        return delegate().stop();
    }

    @Override
    public Service.State startAndWait() {
        return delegate().startAndWait();
    }

    @Override
    public Service.State stopAndWait() {
        return delegate().stopAndWait();
    }

    @Override
    public boolean isRunning() {
        return delegate().isRunning();
    }

    @Override
    public void addListener(Service.Listener listener, Executor executor) {
        delegate().addListener(listener, executor);
    }

    @Override
    public Throwable failureCause() {
        return delegate().failureCause();
    }

    protected Service.State standardStartAndWait() {
        return (Service.State) Futures.getUnchecked(start());
    }

    protected Service.State standardStopAndWait() {
        return (Service.State) Futures.getUnchecked(stop());
    }
}
