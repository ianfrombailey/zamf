package com.google.common.util.concurrent;

import com.google.common.annotations.Beta;
import com.google.common.base.Preconditions;
import com.google.common.collect.Lists;
import com.google.common.collect.Queues;
import java.util.List;
import java.util.Queue;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.Executor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.concurrent.locks.ReentrantLock;
import java.util.logging.Level;
import java.util.logging.Logger;

@Beta
public abstract class AbstractService implements Service {
    private static final Logger logger = Logger.getLogger(AbstractService.class.getName());
    private final Transition shutdown;
    private final Transition startup;
    private final ReentrantLock lock = new ReentrantLock();
    private final List<ListenerExecutorPair> listeners = Lists.newArrayList();
    private final Queue<Runnable> queuedListeners = Queues.newConcurrentLinkedQueue();
    private volatile StateSnapshot snapshot = new StateSnapshot(Service.State.NEW);

    protected abstract void doStart();

    protected abstract void doStop();

    protected AbstractService() {
        this.startup = new Transition();
        this.shutdown = new Transition();
        addListener(new Service.Listener() {
            @Override
            public void starting() {
            }

            @Override
            public void running() {
                AbstractService.this.startup.set(Service.State.RUNNING);
            }

            @Override
            public void stopping(Service.State from) {
                if (from == Service.State.STARTING) {
                    AbstractService.this.startup.set(Service.State.STOPPING);
                }
            }

            @Override
            public void terminated(Service.State from) {
                if (from == Service.State.NEW) {
                    AbstractService.this.startup.set(Service.State.TERMINATED);
                }
                AbstractService.this.shutdown.set(Service.State.TERMINATED);
            }

            @Override
            public void failed(Service.State from, Throwable failure) {
                switch (from) {
                    case STARTING:
                        AbstractService.this.startup.setException(failure);
                        AbstractService.this.shutdown.setException(new Exception("Service failed to start.", failure));
                        return;
                    case RUNNING:
                        AbstractService.this.shutdown.setException(new Exception("Service failed while running", failure));
                        return;
                    case STOPPING:
                        AbstractService.this.shutdown.setException(failure);
                        return;
                    default:
                        throw new AssertionError("Unexpected from state: " + from);
                }
            }
        }, MoreExecutors.sameThreadExecutor());
    }

    @Override
    public final ListenableFuture<Service.State> start() {
        this.lock.lock();
        try {
            if (this.snapshot.state == Service.State.NEW) {
                this.snapshot = new StateSnapshot(Service.State.STARTING);
                starting();
                doStart();
            }
        } catch (Throwable startupFailure) {
            notifyFailed(startupFailure);
        } finally {
            this.lock.unlock();
            executeListeners();
        }
        return this.startup;
    }

    @Override
    public final ListenableFuture<Service.State> stop() {
        this.lock.lock();
        try {
            switch (this.snapshot.state) {
                case NEW:
                    this.snapshot = new StateSnapshot(Service.State.TERMINATED);
                    terminated(Service.State.NEW);
                    break;
                case STARTING:
                    this.snapshot = new StateSnapshot(Service.State.STARTING, true, null);
                    stopping(Service.State.STARTING);
                    break;
                case RUNNING:
                    this.snapshot = new StateSnapshot(Service.State.STOPPING);
                    stopping(Service.State.RUNNING);
                    doStop();
                    break;
                case STOPPING:
                case TERMINATED:
                case FAILED:
                    break;
                default:
                    throw new AssertionError("Unexpected state: " + this.snapshot.state);
            }
        } catch (Throwable shutdownFailure) {
            notifyFailed(shutdownFailure);
        } finally {
            this.lock.unlock();
            executeListeners();
        }
        return this.shutdown;
    }

    @Override
    public Service.State startAndWait() {
        return (Service.State) Futures.getUnchecked(start());
    }

    @Override
    public Service.State stopAndWait() {
        return (Service.State) Futures.getUnchecked(stop());
    }

    protected final void notifyStarted() {
        this.lock.lock();
        try {
            if (this.snapshot.state != Service.State.STARTING) {
                IllegalStateException failure = new IllegalStateException("Cannot notifyStarted() when the service is " + this.snapshot.state);
                notifyFailed(failure);
                throw failure;
            }
            if (this.snapshot.shutdownWhenStartupFinishes) {
                this.snapshot = new StateSnapshot(Service.State.STOPPING);
                doStop();
            } else {
                this.snapshot = new StateSnapshot(Service.State.RUNNING);
                running();
            }
            this.lock.unlock();
            executeListeners();
        } catch (Throwable th) {
            this.lock.unlock();
            executeListeners();
            throw th;
        }
    }

    protected final void notifyStopped() {
        this.lock.lock();
        try {
            if (this.snapshot.state != Service.State.STOPPING && this.snapshot.state != Service.State.RUNNING) {
                IllegalStateException failure = new IllegalStateException("Cannot notifyStopped() when the service is " + this.snapshot.state);
                notifyFailed(failure);
                throw failure;
            }
            Service.State previous = this.snapshot.state;
            this.snapshot = new StateSnapshot(Service.State.TERMINATED);
            terminated(previous);
            this.lock.unlock();
            executeListeners();
        } catch (Throwable th) {
            this.lock.unlock();
            executeListeners();
            throw th;
        }
    }

    protected final void notifyFailed(Throwable cause) {
        Preconditions.checkNotNull(cause);
        this.lock.lock();
        try {
            switch (this.snapshot.state) {
                case STARTING:
                case RUNNING:
                case STOPPING:
                    Service.State previous = this.snapshot.state;
                    this.snapshot = new StateSnapshot(Service.State.FAILED, false, cause);
                    failed(previous, cause);
                    break;
                case TERMINATED:
                case NEW:
                    throw new IllegalStateException("Failed while in state:" + this.snapshot.state, cause);
                case FAILED:
                    break;
                default:
                    throw new AssertionError("Unexpected state: " + this.snapshot.state);
            }
            this.lock.unlock();
            executeListeners();
        } catch (Throwable th) {
            this.lock.unlock();
            executeListeners();
            throw th;
        }
    }

    @Override
    public final boolean isRunning() {
        return state() == Service.State.RUNNING;
    }

    @Override
    public final Service.State state() {
        return this.snapshot.externalState();
    }

    @Override
    public final Throwable failureCause() {
        return this.snapshot.failureCause();
    }

    @Override
    public final void addListener(Service.Listener listener, Executor executor) {
        Preconditions.checkNotNull(listener, "listener");
        Preconditions.checkNotNull(executor, "executor");
        this.lock.lock();
        try {
            if (this.snapshot.state != Service.State.TERMINATED && this.snapshot.state != Service.State.FAILED) {
                this.listeners.add(new ListenerExecutorPair(listener, executor));
            }
        } finally {
            this.lock.unlock();
        }
    }

    public String toString() {
        return getClass().getSimpleName() + " [" + state() + "]";
    }

    private class Transition extends AbstractFuture<Service.State> {
        private Transition() {
        }

        @Override
        public Service.State get(long timeout, TimeUnit unit) throws ExecutionException, InterruptedException, TimeoutException {
            try {
                return (Service.State) super.get(timeout, unit);
            } catch (TimeoutException e) {
                throw new TimeoutException(AbstractService.this.toString());
            }
        }
    }

    private void executeListeners() {
        if (!this.lock.isHeldByCurrentThread()) {
            synchronized (this.queuedListeners) {
                while (true) {
                    Runnable listener = this.queuedListeners.poll();
                    if (listener != null) {
                        listener.run();
                    }
                }
            }
        }
    }
    private void starting() {
        for (final ListenerExecutorPair pair : this.listeners) {
            this.queuedListeners.add(new Runnable() {
                @Override
                public void run() {
                    pair.execute(new Runnable() {
                        @Override
                        public void run() {
                            pair.listener.starting();
                        }
                    });
                }
            });
        }
    }
    private void running() {
        for (final ListenerExecutorPair pair : this.listeners) {
            this.queuedListeners.add(new Runnable() {
                @Override
                public void run() {
                    pair.execute(new Runnable() {
                        @Override
                        public void run() {
                            pair.listener.running();
                        }
                    });
                }
            });
        }
    }
    private void stopping(final Service.State from) {
        for (final ListenerExecutorPair pair : this.listeners) {
            this.queuedListeners.add(new Runnable() {
                @Override
                public void run() {
                    pair.execute(new Runnable() {
                        @Override
                        public void run() {
                            pair.listener.stopping(from);
                        }
                    });
                }
            });
        }
    }
    private void terminated(final Service.State from) {
        for (final ListenerExecutorPair pair : this.listeners) {
            this.queuedListeners.add(new Runnable() {
                @Override
                public void run() {
                    pair.execute(new Runnable() {
                        @Override
                        public void run() {
                            pair.listener.terminated(from);
                        }
                    });
                }
            });
        }
        this.listeners.clear();
    }
    private void failed(final Service.State from, final Throwable cause) {
        for (final ListenerExecutorPair pair : this.listeners) {
            this.queuedListeners.add(new Runnable() {
                @Override
                public void run() {
                    pair.execute(new Runnable() {
                        @Override
                        public void run() {
                            pair.listener.failed(from, cause);
                        }
                    });
                }
            });
        }
        this.listeners.clear();
    }

    private static class ListenerExecutorPair {
        final Executor executor;
        final Service.Listener listener;

        ListenerExecutorPair(Service.Listener listener, Executor executor) {
            this.listener = listener;
            this.executor = executor;
        }

        void execute(Runnable runnable) {
            try {
                this.executor.execute(runnable);
            } catch (Exception e) {
                AbstractService.logger.log(Level.SEVERE, "Exception while executing listener " + this.listener + " with executor " + this.executor, (Throwable) e);
            }
        }
    }
    private static final class StateSnapshot {
        
        final Throwable failure;
        final boolean shutdownWhenStartupFinishes;
        final Service.State state;

        StateSnapshot(Service.State internalState) {
            this(internalState, false, null);
        }

        StateSnapshot(Service.State internalState, boolean shutdownWhenStartupFinishes, Throwable failure) {
            Preconditions.checkArgument(!shutdownWhenStartupFinishes || internalState == Service.State.STARTING, "shudownWhenStartupFinishes can only be set if state is STARTING. Got %s instead.", internalState);
            Preconditions.checkArgument(!((failure != null) ^ (internalState == Service.State.FAILED)), "A failure cause should be set if and only if the state is failed.  Got %s and %s instead.", internalState, failure);
            this.state = internalState;
            this.shutdownWhenStartupFinishes = shutdownWhenStartupFinishes;
            this.failure = failure;
        }

        Service.State externalState() {
            return (this.shutdownWhenStartupFinishes && this.state == Service.State.STARTING) ? Service.State.STOPPING : this.state;
        }

        Throwable failureCause() {
            Preconditions.checkState(this.state == Service.State.FAILED, "failureCause() is only valid if the service has failed, service is %s", this.state);
            return this.failure;
        }
    }
}
