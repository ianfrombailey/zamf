package com.google.common.util.concurrent;

import java.util.concurrent.Callable;

public final class Callables {
    private Callables() {
    }

    public static <T> Callable<T> returning(final T value) {
        return new Callable<T>() {
            @Override
            public T call() {
                return (T) value;
            }
        };
    }
}
