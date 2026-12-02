package com.google.common.collect;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;

@Beta
@GwtCompatible
public interface MapConstraint<K, V> {
    void checkKeyValue(K k, V v);

    String toString();
}
