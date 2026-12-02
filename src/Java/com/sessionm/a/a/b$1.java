package com.sessionm.a.a;

import java.util.Comparator;

// anonymous class of b, written out because proguard renamed its fields.
class b$1 implements Comparator {
    final b aN;

    b$1(b aN) {
        this.aN = aN;
    }

    public int a(f fVar, f fVar2) {
        return fVar2.getPriority() - fVar.getPriority();
    }

    @Override
    public int compare(Object obj, Object obj2) {
        return a((f) obj, (f) obj2);
    }
}
