package com.google.android.gms.common.data;

import java.util.ArrayList;
import java.util.Iterator;

public final class DataBufferUtils {
    private DataBufferUtils() {
    }

    public static <T, E extends Freezable<T>> ArrayList<T> freezeAndClose(DataBuffer<E> dataBuffer) {
        ArrayList<T> list = new ArrayList<>(dataBuffer.getCount());
        try {
            Iterator<E> it = dataBuffer.iterator();
            while (it.hasNext()) {
                list.add(it.next().freeze());
            }
            return list;
        } finally {
            dataBuffer.close();
        }
    }
}
