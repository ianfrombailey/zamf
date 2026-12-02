package com.google.android.gms.internal;

import com.google.android.gms.common.data.DataBuffer;
import java.util.ArrayList;

public abstract class m<T> extends DataBuffer<T> {
    private boolean ag;
    private ArrayList<Integer> ah;

    public m(k kVar) {
        super(kVar);
        this.ag = false;
    }

    private int g(int i) {
        n.a(i >= 0 && i < this.ah.size(), "Position " + i + " is out of bounds for this buffer");
        return this.ah.get(i).intValue();
    }

    private int h(int i) {
        if (i < 0 || i == this.ah.size()) {
            return 0;
        }
        return i == this.ah.size() + (-1) ? this.O.getCount() - this.ah.get(i).intValue() : this.ah.get(i + 1).intValue() - this.ah.get(i).intValue();
    }

    private void i() {
        synchronized (this) {
            if (!this.ag) {
                int count = this.O.getCount();
                this.ah = new ArrayList<>();
                if (count > 0) {
                    this.ah.add(0);
                    String primaryDataMarkerColumn = getPrimaryDataMarkerColumn();
                    String strC = this.O.c(primaryDataMarkerColumn, 0, this.O.d(0));
                    int i = 1;
                    while (i < count) {
                        String strC2 = this.O.c(primaryDataMarkerColumn, i, this.O.d(i));
                        if (strC2.equals(strC)) {
                            strC2 = strC;
                        } else {
                            this.ah.add(Integer.valueOf(i));
                        }
                        i++;
                        strC = strC2;
                    }
                }
                this.ag = true;
            }
        }
    }

    protected abstract T a(int i, int i2);

    @Override
    public final T get(int position) {
        i();
        return a(g(position), h(position));
    }

    @Override
    public int getCount() {
        i();
        return this.ah.size();
    }

    protected abstract String getPrimaryDataMarkerColumn();
}
