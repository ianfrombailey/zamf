package com.google.common.util.concurrent;

import com.google.common.annotations.Beta;
import com.google.common.base.Preconditions;
import com.google.common.base.Throwables;
import com.google.common.collect.Lists;
import java.util.ArrayList;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.Condition;
import java.util.concurrent.locks.ReentrantLock;

@Beta
public final class Monitor {
    private final ArrayList<Guard> activeGuards;
    private final boolean fair;
    private final ReentrantLock lock;

    @Beta
    public static abstract class Guard {
        final Condition condition;
        final Monitor monitor;
        int waiterCount = 0;

        public abstract boolean isSatisfied();

        protected Guard(Monitor monitor) {
            this.monitor = (Monitor) Preconditions.checkNotNull(monitor, "monitor");
            this.condition = monitor.lock.newCondition();
        }

        public final boolean equals(Object other) {
            return this == other;
        }

        public final int hashCode() {
            return super.hashCode();
        }
    }

    public Monitor() {
        this(false);
    }

    public Monitor(boolean fair) {
        this.activeGuards = Lists.newArrayListWithCapacity(1);
        this.fair = fair;
        this.lock = new ReentrantLock(fair);
    }

    public void enter() {
        this.lock.lock();
    }

    public void enterInterruptibly() throws InterruptedException {
        this.lock.lockInterruptibly();
    }

    public boolean enter(long time, TimeUnit unit) {
        boolean zTryLock;
        ReentrantLock lock = this.lock;
        if (!this.fair && lock.tryLock()) {
            return true;
        }
        long startNanos = System.nanoTime();
        long timeoutNanos = unit.toNanos(time);
        long remainingNanos = timeoutNanos;
        boolean interruptIgnored = false;
        while (true) {
            try {
                try {
                    zTryLock = lock.tryLock(remainingNanos, TimeUnit.NANOSECONDS);
                    break;
                } catch (InterruptedException e) {
                    interruptIgnored = true;
                    remainingNanos = timeoutNanos - (System.nanoTime() - startNanos);
                }
            } catch (Throwable th) {
                if (interruptIgnored) {
                    Thread.currentThread().interrupt();
                }
                throw th;
            }
        }
        if (interruptIgnored) {
            Thread.currentThread().interrupt();
            return zTryLock;
        }
        return zTryLock;
    }

    public boolean enterInterruptibly(long time, TimeUnit unit) throws InterruptedException {
        return this.lock.tryLock(time, unit);
    }

    public boolean tryEnter() {
        return this.lock.tryLock();
    }

    public void enterWhen(Guard guard) throws InterruptedException {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        boolean reentrant = lock.isHeldByCurrentThread();
        boolean success = false;
        lock.lockInterruptibly();
        try {
            waitInterruptibly(guard, reentrant);
            success = true;
        } finally {
            if (!success) {
                lock.unlock();
            }
        }
    }

    public void enterWhenUninterruptibly(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        boolean reentrant = lock.isHeldByCurrentThread();
        boolean success = false;
        lock.lock();
        try {
            waitUninterruptibly(guard, reentrant);
            success = true;
        } finally {
            if (!success) {
                lock.unlock();
            }
        }
    }

    public boolean enterWhen(Guard guard, long time, TimeUnit unit) throws InterruptedException {
        long remainingNanos;
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        boolean reentrant = lock.isHeldByCurrentThread();
        if (!this.fair && lock.tryLock()) {
            remainingNanos = unit.toNanos(time);
        } else {
            long startNanos = System.nanoTime();
            if (!lock.tryLock(time, unit)) {
                return false;
            }
            remainingNanos = unit.toNanos(time) - (System.nanoTime() - startNanos);
        }
        boolean satisfied = false;
        try {
            return satisfied = waitInterruptibly(guard, remainingNanos, reentrant);
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public boolean enterWhenUninterruptibly(Guard guard, long time, TimeUnit unit) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        boolean reentrant = lock.isHeldByCurrentThread();
        boolean interruptIgnored = false;
        try {
            long remainingNanos;
            if (this.fair || !lock.tryLock()) {
                long startNanos = System.nanoTime();
                long timeoutNanos = unit.toNanos(time);
                remainingNanos = timeoutNanos;
                while (true) {
                    try {
                        if (lock.tryLock(remainingNanos, TimeUnit.NANOSECONDS)) {
                            break;
                        } else {
                            return false;
                        }
                    } catch (InterruptedException interrupt) {
                        interruptIgnored = true;
                    } finally {
                        remainingNanos = timeoutNanos - (System.nanoTime() - startNanos);
                    }
                }
            } else {
                remainingNanos = unit.toNanos(time);
            }
            boolean satisfied = false;
            try {
                return satisfied = waitUninterruptibly(guard, remainingNanos, reentrant);
            } finally {
                if (!satisfied) {
                    lock.unlock();
                }
            }
        } finally {
            if (interruptIgnored) {
                Thread.currentThread().interrupt();
            }
        }
    }

    public boolean enterIf(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        lock.lock();
        boolean satisfied = false;
        try {
            return satisfied = guard.isSatisfied();
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public boolean enterIfInterruptibly(Guard guard) throws InterruptedException {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        lock.lockInterruptibly();
        boolean satisfied = false;
        try {
            return satisfied = guard.isSatisfied();
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public boolean enterIf(Guard guard, long time, TimeUnit unit) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        if (!enter(time, unit)) {
            return false;
        }
        boolean satisfied = false;
        try {
            return satisfied = guard.isSatisfied();
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public boolean enterIfInterruptibly(Guard guard, long time, TimeUnit unit) throws InterruptedException {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        if (!lock.tryLock(time, unit)) {
            return false;
        }
        boolean satisfied = false;
        try {
            return satisfied = guard.isSatisfied();
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public boolean tryEnterIf(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        ReentrantLock lock = this.lock;
        if (!lock.tryLock()) {
            return false;
        }
        boolean satisfied = false;
        try {
            return satisfied = guard.isSatisfied();
        } finally {
            if (!satisfied) {
                lock.unlock();
            }
        }
    }

    public void waitFor(Guard guard) throws InterruptedException {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        if (!this.lock.isHeldByCurrentThread()) {
            throw new IllegalMonitorStateException();
        }
        waitInterruptibly(guard, true);
    }

    public void waitForUninterruptibly(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        if (!this.lock.isHeldByCurrentThread()) {
            throw new IllegalMonitorStateException();
        }
        waitUninterruptibly(guard, true);
    }

    public boolean waitFor(Guard guard, long time, TimeUnit unit) throws InterruptedException {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        if (!this.lock.isHeldByCurrentThread()) {
            throw new IllegalMonitorStateException();
        }
        return waitInterruptibly(guard, unit.toNanos(time), true);
    }

    public boolean waitForUninterruptibly(Guard guard, long time, TimeUnit unit) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        if (!this.lock.isHeldByCurrentThread()) {
            throw new IllegalMonitorStateException();
        }
        return waitUninterruptibly(guard, unit.toNanos(time), true);
    }

    public void leave() {
        ReentrantLock lock = this.lock;
        if (!lock.isHeldByCurrentThread()) {
            throw new IllegalMonitorStateException();
        }
        try {
            signalConditionsOfSatisfiedGuards(null);
        } finally {
            lock.unlock();
        }
    }

    public boolean isFair() {
        return this.lock.isFair();
    }

    public boolean isOccupied() {
        return this.lock.isLocked();
    }

    public boolean isOccupiedByCurrentThread() {
        return this.lock.isHeldByCurrentThread();
    }

    public int getOccupiedDepth() {
        return this.lock.getHoldCount();
    }

    public int getQueueLength() {
        return this.lock.getQueueLength();
    }

    public boolean hasQueuedThreads() {
        return this.lock.hasQueuedThreads();
    }

    public boolean hasQueuedThread(Thread thread) {
        return this.lock.hasQueuedThread(thread);
    }

    public boolean hasWaiters(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        this.lock.lock();
        try {
            return guard.waiterCount > 0;
        } finally {
            this.lock.unlock();
        }
    }

    public int getWaitQueueLength(Guard guard) {
        if (guard.monitor != this) {
            throw new IllegalMonitorStateException();
        }
        this.lock.lock();
        try {
            return guard.waiterCount;
        } finally {
            this.lock.unlock();
        }
    }
    private void signalConditionsOfSatisfiedGuards(Guard interruptedGuard) {
        ArrayList<Guard> guards = this.activeGuards;
        int guardCount = guards.size();
        for (int i = 0; i < guardCount; i++) {
            try {
                Guard guard = guards.get(i);
                if ((guard != interruptedGuard || guard.waiterCount != 1) && guard.isSatisfied()) {
                    guard.condition.signal();
                    return;
                }
            } catch (Throwable throwable) {
                for (int i2 = 0; i2 < guardCount; i2++) {
                    guards.get(i2).condition.signalAll();
                }
                throw Throwables.propagate(throwable);
            }
        }
    }
    private void incrementWaiters(Guard guard) {
        int waiters = guard.waiterCount;
        guard.waiterCount = waiters + 1;
        if (waiters == 0) {
            this.activeGuards.add(guard);
        }
    }
    private void decrementWaiters(Guard guard) {
        int waiters = guard.waiterCount - 1;
        guard.waiterCount = waiters;
        if (waiters == 0) {
            this.activeGuards.remove(guard);
        }
    }
    private void waitInterruptibly(Guard guard, boolean signalBeforeWaiting) throws InterruptedException {
        if (!guard.isSatisfied()) {
            if (signalBeforeWaiting) {
                signalConditionsOfSatisfiedGuards(null);
            }
            incrementWaiters(guard);
            try {
                Condition condition = guard.condition;
                do {
                    try {
                        condition.await();
                    } catch (InterruptedException interrupt) {
                        try {
                            signalConditionsOfSatisfiedGuards(guard);
                            throw interrupt;
                        } catch (Throwable throwable) {
                            Thread.currentThread().interrupt();
                            throw Throwables.propagate(throwable);
                        }
                    }
                } while (!guard.isSatisfied());
                decrementWaiters(guard);
            } catch (Throwable th) {
                decrementWaiters(guard);
                throw th;
            }
        }
    }
    private void waitUninterruptibly(Guard guard, boolean signalBeforeWaiting) {
        if (!guard.isSatisfied()) {
            if (signalBeforeWaiting) {
                signalConditionsOfSatisfiedGuards(null);
            }
            incrementWaiters(guard);
            try {
                Condition condition = guard.condition;
                do {
                    condition.awaitUninterruptibly();
                } while (!guard.isSatisfied());
            } finally {
                decrementWaiters(guard);
            }
        }
    }
    private boolean waitInterruptibly(Guard guard, long remainingNanos, boolean signalBeforeWaiting) throws InterruptedException {
        if (!guard.isSatisfied()) {
            if (signalBeforeWaiting) {
                signalConditionsOfSatisfiedGuards(null);
            }
            incrementWaiters(guard);
            try {
                Condition condition = guard.condition;
                while (remainingNanos > 0) {
                    try {
                        remainingNanos = condition.awaitNanos(remainingNanos);
                        if (guard.isSatisfied()) {
                            decrementWaiters(guard);
                        }
                    } catch (InterruptedException interrupt) {
                        try {
                            signalConditionsOfSatisfiedGuards(guard);
                            throw interrupt;
                        } catch (Throwable throwable) {
                            Thread.currentThread().interrupt();
                            throw Throwables.propagate(throwable);
                        }
                    }
                }
                decrementWaiters(guard);
                return false;
            } catch (Throwable th) {
                decrementWaiters(guard);
                throw th;
            }
        }
        return true;
    }
    private boolean waitUninterruptibly(Guard guard, long timeoutNanos, boolean signalBeforeWaiting) {
        if (!guard.isSatisfied()) {
            long startNanos = System.nanoTime();
            if (signalBeforeWaiting) {
                signalConditionsOfSatisfiedGuards(null);
            }
            boolean interruptIgnored = false;
            try {
                incrementWaiters(guard);
                try {
                    Condition condition = guard.condition;
                    long remainingNanos = timeoutNanos;
                    while (remainingNanos > 0) {
                        try {
                            remainingNanos = condition.awaitNanos(remainingNanos);
                        } catch (InterruptedException e) {
                            try {
                                signalConditionsOfSatisfiedGuards(guard);
                                interruptIgnored = true;
                                remainingNanos = timeoutNanos - (System.nanoTime() - startNanos);
                            } catch (Throwable throwable) {
                                Thread.currentThread().interrupt();
                                throw Throwables.propagate(throwable);
                            }
                        }
                        if (guard.isSatisfied()) {
                            decrementWaiters(guard);
                            if (interruptIgnored) {
                                Thread.currentThread().interrupt();
                            }
                        }
                    }
                    decrementWaiters(guard);
                    if (!interruptIgnored) {
                        return false;
                    }
                    Thread.currentThread().interrupt();
                    return false;
                } catch (Throwable th) {
                    decrementWaiters(guard);
                    throw th;
                }
            } catch (Throwable th2) {
                if (interruptIgnored) {
                    Thread.currentThread().interrupt();
                }
                throw th2;
            }
        }
        return true;
    }
}
