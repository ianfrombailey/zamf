package com.chartboost.sdk.impl;

public class av extends au {
    final aj b;

    // proguard removed the original constructor (nothing made these); java needs the final fields assigned
    av() {
        this.b = null;
    }

    public aj b() {
        return this.b;
    }

    @Override
    public boolean equals(Object o) {
        if (!(o instanceof av)) {
            return false;
        }
        av avVar = (av) o;
        return this.a.equals(avVar.a) && this.b.equals(avVar.b);
    }

    @Override
    public int hashCode() {
        return this.a.hashCode() ^ this.b.hashCode();
    }
}
