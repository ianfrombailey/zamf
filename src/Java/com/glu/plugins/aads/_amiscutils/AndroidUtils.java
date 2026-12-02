package com.glu.plugins.aads._amiscutils;

import android.os.Handler;
import android.os.Looper;
import com.google.common.base.Preconditions;
import java.util.concurrent.Callable;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.FutureTask;

public class AndroidUtils {
    public static void runOnUIThreadBlocking(Runnable runnable) throws ExecutionException, InterruptedException {
        Preconditions.checkNotNull(runnable, "runnable == null");
        if (isOnUIThread()) {
            runnable.run();
            return;
        }
        FutureTask<?> task = new FutureTask<>(runnable, null);
        runOnUIThreadImpl(task);
        task.get();
    }

    public static <V> V runOnUIThreadBlocking(Callable<V> callable) throws Exception {
        Preconditions.checkNotNull(callable, "callable == null");
        if (isOnUIThread()) {
            return callable.call();
        }
        FutureTask<V> task = new FutureTask<>(callable);
        runOnUIThreadImpl(task);
        return task.get();
    }

    public static void runOnUIThread(Runnable runnable) {
        Preconditions.checkNotNull(runnable, "runnable == null");
        runOnUIThreadImpl(runnable);
    }

    private static void runOnUIThreadImpl(Runnable runnable) {
        Handler h = new Handler(Looper.getMainLooper());
        h.post(runnable);
    }

    private static boolean isOnUIThread() {
        return Looper.getMainLooper().getThread() == Thread.currentThread();
    }
}
