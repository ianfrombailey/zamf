package com.sessionm.a;

import java.util.ArrayList;
import java.util.List;

public class d implements j {
    private static final int b = 20;
    private final List<f> c = new ArrayList();

    @Override
    public void a(f fVar) throws k {
        if (this.c.size() > 20) {
            throw new k("Maximum store size exceeded");
        }
        this.c.add(fVar);
    }

    @Override
    public void b(f fVar) {
        this.c.remove(fVar);
    }

    @Override
    public synchronized f d() {
        return this.c.size() > 0 ? this.c.get(0) : null;
    }

    @Override
    public synchronized List<f> b(int i) {
        return null;
    }

    @Override
    public synchronized long getSize() {
        return this.c.size();
    }

    @Override
    public synchronized void removeAll() {
        this.c.clear();
    }
}
