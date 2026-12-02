package com.google.common.util.concurrent;

import com.google.common.annotations.Beta;
import com.google.common.base.Function;
import com.google.common.base.Objects;
import com.google.common.base.Preconditions;
import com.google.common.base.Stopwatch;
import com.google.common.collect.ImmutableList;
import com.google.common.collect.ImmutableMap;
import com.google.common.collect.ImmutableMultimap;
import com.google.common.collect.Lists;
import com.google.common.collect.Maps;
import com.google.common.collect.Ordering;
import com.google.common.collect.Queues;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Queue;
import java.util.Set;
import java.util.concurrent.Executor;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.logging.Level;
import java.util.logging.Logger;

@Beta
public final class ServiceManager {
    private static final Logger logger = Logger.getLogger(ServiceManager.class.getName());
    private final ImmutableMap<Service, ServiceListener> services;
    private final ServiceManagerState state;

    @Beta
    public interface Listener {
        void failure(Service service);

        void healthy();

        void stopped();
    }

    public ServiceManager(Iterable<? extends Service> services) {
        ImmutableList<Service> copy = ImmutableList.copyOf(services);
        this.state = new ServiceManagerState(copy.size());
        ImmutableMap.Builder<Service, ServiceListener> builder = ImmutableMap.builder();
        Executor executor = MoreExecutors.sameThreadExecutor();
        for (Service service : copy) {
            ServiceListener listener = new ServiceListener(service, this.state);
            service.addListener(listener, executor);
            Preconditions.checkArgument(service.state() == Service.State.NEW, "Can only manage NEW services, %s", service);
            builder.put(service, listener);
        }
        this.services = builder.build();
    }

    ServiceManager(Set<Service> services) {
        this((Iterable<? extends Service>) services);
    }

    public void addListener(Listener listener, Executor executor) {
        this.state.addListener(listener, executor);
    }

    public ServiceManager startAsync() {
        for (Map.Entry<Service, ServiceListener> entry : this.services.entrySet()) {
            Service service = entry.getKey();
            Service.State state = service.state();
            Preconditions.checkState(state == Service.State.NEW, "Service %s is %s, cannot start it.", service, state);
        }
        Iterator i$ = this.services.values().iterator();
        while (i$.hasNext()) {
            ((ServiceListener) i$.next()).start();
        }
        return this;
    }

    public void awaitHealthy() {
        this.state.awaitHealthy();
        Preconditions.checkState(isHealthy(), "Expected to be healthy after starting");
    }

    public void awaitHealthy(long timeout, TimeUnit unit) throws TimeoutException {
        if (!this.state.awaitHealthy(timeout, unit)) {
            throw new TimeoutException("Timeout waiting for the services to become healthy.");
        }
        Preconditions.checkState(isHealthy(), "Expected to be healthy after starting");
    }

    public ServiceManager stopAsync() {
        for (Service service : this.services.keySet()) {
            service.stop();
        }
        return this;
    }

    public void awaitStopped() {
        this.state.awaitStopped();
    }

    public void awaitStopped(long timeout, TimeUnit unit) throws TimeoutException {
        if (!this.state.awaitStopped(timeout, unit)) {
            throw new TimeoutException("Timeout waiting for the services to stop.");
        }
    }

    public boolean isHealthy() {
        for (Service service : this.services.keySet()) {
            if (!service.isRunning()) {
                return false;
            }
        }
        return true;
    }

    public ImmutableMultimap<Service.State, Service> servicesByState() {
        ImmutableMultimap.Builder<Service.State, Service> builder = ImmutableMultimap.builder();
        for (Service service : this.services.keySet()) {
            builder.put(service.state(), service);
        }
        return builder.build();
    }

    public ImmutableMap<Service, Long> startupTimes() {
        Map<Service, Long> loadTimes = Maps.newHashMapWithExpectedSize(this.services.size());
        for (Map.Entry<Service, ServiceListener> entry : this.services.entrySet()) {
            Service.State state = entry.getKey().state();
            if (state != Service.State.NEW && state != Service.State.STARTING) {
                loadTimes.put(entry.getKey(), Long.valueOf(entry.getValue().startupTimeMillis()));
            }
        }
        List<Map.Entry<Service, Long>> servicesByStartTime = Ordering.natural().onResultOf(new Function<Map.Entry<Service, Long>, Long>() {
            @Override
            public Long apply(Map.Entry<Service, Long> input) {
                return input.getValue();
            }
        }).sortedCopy(loadTimes.entrySet());
        ImmutableMap.Builder<Service, Long> builder = ImmutableMap.builder();
        Iterator<Map.Entry<Service, Long>> it = servicesByStartTime.iterator();
        while (it.hasNext()) {
            builder.put(it.next());
        }
        return builder.build();
    }

    public String toString() {
        return Objects.toStringHelper((Class<?>) ServiceManager.class).add("services", this.services.keySet()).toString();
    }

    private static final class ServiceManagerState {
        final int numberOfServices;
        int unstartedServices;
        int unstoppedServices;
        final Monitor monitor = new Monitor();
        final Monitor.Guard awaitHealthGuard = new Monitor.Guard(this.monitor) {
            @Override
            public boolean isSatisfied() {
                return ServiceManagerState.this.unstartedServices == 0 || ServiceManagerState.this.unstoppedServices != ServiceManagerState.this.numberOfServices;
            }
        };
        final Monitor.Guard stoppedGuard = new Monitor.Guard(this.monitor) {
            @Override
            public boolean isSatisfied() {
                return ServiceManagerState.this.unstoppedServices == 0;
            }
        };
        final List<ListenerExecutorPair> listeners = Lists.newArrayList();
        final Queue<Runnable> queuedListeners = Queues.newConcurrentLinkedQueue();

        ServiceManagerState(int numberOfServices) {
            this.numberOfServices = numberOfServices;
            this.unstoppedServices = numberOfServices;
            this.unstartedServices = numberOfServices;
        }

        void addListener(Listener listener, Executor executor) {
            Preconditions.checkNotNull(listener, "listener");
            Preconditions.checkNotNull(executor, "executor");
            this.monitor.enter();
            try {
                if (this.unstartedServices > 0 || this.unstoppedServices > 0) {
                    this.listeners.add(new ListenerExecutorPair(listener, executor));
                }
            } finally {
                this.monitor.leave();
            }
        }

        void awaitHealthy() {
            this.monitor.enter();
            try {
                this.monitor.waitForUninterruptibly(this.awaitHealthGuard);
            } finally {
                this.monitor.leave();
            }
        }

        boolean awaitHealthy(long timeout, TimeUnit unit) {
            this.monitor.enter();
            try {
                if (this.monitor.waitForUninterruptibly(this.awaitHealthGuard, timeout, unit)) {
                    this.monitor.leave();
                    return true;
                }
                this.monitor.leave();
                return false;
            } catch (Throwable th) {
                this.monitor.leave();
                throw th;
            }
        }

        void awaitStopped() {
            this.monitor.enter();
            try {
                this.monitor.waitForUninterruptibly(this.stoppedGuard);
            } finally {
                this.monitor.leave();
            }
        }

        boolean awaitStopped(long timeout, TimeUnit unit) {
            this.monitor.enter();
            try {
                return this.monitor.waitForUninterruptibly(this.stoppedGuard, timeout, unit);
            } finally {
                this.monitor.leave();
            }
        }
        private void serviceFinishedStarting(Service service, boolean currentlyHealthy) {
            Preconditions.checkState(this.unstartedServices > 0, "All services should have already finished starting but %s just finished.", service);
            this.unstartedServices--;
            if (currentlyHealthy && this.unstartedServices == 0 && this.unstoppedServices == this.numberOfServices) {
                for (final ListenerExecutorPair pair : this.listeners) {
                    this.queuedListeners.add(new Runnable() {
                        @Override
                        public void run() {
                            pair.execute(new Runnable() {
                                @Override
                                public void run() {
                                    pair.listener.healthy();
                                }
                            });
                        }
                    });
                }
            }
        }
        private void serviceTerminated(Service service) {
            serviceStopped(service);
        }
        private void serviceFailed(final Service service) {
            for (final ListenerExecutorPair pair : this.listeners) {
                this.queuedListeners.add(new Runnable() {
                    @Override
                    public void run() {
                        pair.execute(new Runnable() {
                            @Override
                            public void run() {
                                pair.listener.failure(service);
                            }
                        });
                    }
                });
            }
            serviceStopped(service);
        }
        private void serviceStopped(Service service) {
            Preconditions.checkState(this.unstoppedServices > 0, "All services should have already stopped but %s just stopped.", service);
            this.unstoppedServices--;
            if (this.unstoppedServices == 0) {
                Preconditions.checkState(this.unstartedServices == 0, "All services are stopped but %d services haven't finished starting", Integer.valueOf(this.unstartedServices));
                for (final ListenerExecutorPair pair : this.listeners) {
                    this.queuedListeners.add(new Runnable() {
                        @Override
                        public void run() {
                            pair.execute(new Runnable() {
                                @Override
                                public void run() {
                                    pair.listener.stopped();
                                }
                            });
                        }
                    });
                }
                this.listeners.clear();
            }
        }

        private void executeListeners() {
            Preconditions.checkState(!this.monitor.isOccupiedByCurrentThread(), "It is incorrect to execute listeners with the monitor held.");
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

    private static final class ServiceListener implements Service.Listener {
        final Service service;
        final ServiceManagerState state;
        final Stopwatch watch = new Stopwatch();

        ServiceListener(Service service, ServiceManagerState state) {
            this.service = service;
            this.state = state;
        }

        @Override
        public void starting() {
            startTimer();
        }

        @Override
        public void running() {
            this.state.monitor.enter();
            try {
                finishedStarting(true);
            } finally {
                this.state.monitor.leave();
                this.state.executeListeners();
            }
        }

        @Override
        public void stopping(Service.State from) {
            if (from == Service.State.STARTING) {
                this.state.monitor.enter();
                try {
                    finishedStarting(false);
                } finally {
                    this.state.monitor.leave();
                    this.state.executeListeners();
                }
            }
        }

        @Override
        public void terminated(Service.State from) {
            ServiceManager.logger.info("Service " + this.service + " has terminated. Previous state was " + from + " state.");
            this.state.monitor.enter();
            try {
                if (from == Service.State.NEW) {
                    startTimer();
                    finishedStarting(false);
                }
                this.state.serviceTerminated(this.service);
            } finally {
                this.state.monitor.leave();
                this.state.executeListeners();
            }
        }

        @Override
        public void failed(Service.State from, Throwable failure) {
            ServiceManager.logger.log(Level.SEVERE, "Service " + this.service + " has failed in the " + from + " state.", failure);
            this.state.monitor.enter();
            try {
                if (from == Service.State.STARTING) {
                    finishedStarting(false);
                }
                this.state.serviceFailed(this.service);
            } finally {
                this.state.monitor.leave();
                this.state.executeListeners();
            }
        }
        void finishedStarting(boolean currentlyHealthy) {
            synchronized (this.watch) {
                this.watch.stop();
                ServiceManager.logger.log(Level.INFO, "Started " + this.service + " in " + startupTimeMillis() + " ms.");
            }
            this.state.serviceFinishedStarting(this.service, currentlyHealthy);
        }

        void start() {
            startTimer();
            this.service.start();
        }

        void startTimer() {
            synchronized (this.watch) {
                if (!this.watch.isRunning()) {
                    this.watch.start();
                    ServiceManager.logger.log(Level.INFO, "Starting {0}", this.service);
                }
            }
        }

        synchronized long startupTimeMillis() {
            long jElapsed;
            synchronized (this.watch) {
                jElapsed = this.watch.elapsed(TimeUnit.MILLISECONDS);
            }
            return jElapsed;
        }
    }
    private static final class ListenerExecutorPair {
        final Executor executor;
        final Listener listener;

        ListenerExecutorPair(Listener listener, Executor executor) {
            this.listener = listener;
            this.executor = executor;
        }

        void execute(Runnable runnable) {
            try {
                this.executor.execute(runnable);
            } catch (Exception e) {
                ServiceManager.logger.log(Level.SEVERE, "Exception while executing listener " + this.listener + " with executor " + this.executor, (Throwable) e);
            }
        }
    }
}
