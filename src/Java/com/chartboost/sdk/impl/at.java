package com.chartboost.sdk.impl;

import java.io.Serializable;

public class at implements Serializable {
    final byte a;
    final byte[] b;

    // proguard removed the original constructor (nothing made these); java needs the final fields assigned
    at() {
        this.a = 0;
        this.b = null;
    }

    public byte a() {
        return this.a;
    }

    public byte[] b() {
        return this.b;
    }
}
