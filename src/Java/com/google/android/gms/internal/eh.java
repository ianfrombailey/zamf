package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.plus.model.moments.ItemScope;
import com.google.android.gms.plus.model.moments.Moment;

public final class eh extends j implements Moment {
    private ef iS;

    public eh(k kVar, int i) {
        super(kVar, i);
    }

    private ef bS() {
        synchronized (this) {
            if (this.iS == null) {
                byte[] byteArray = getByteArray("momentImpl");
                Parcel parcelObtain = Parcel.obtain();
                parcelObtain.unmarshall(byteArray, 0, byteArray.length);
                parcelObtain.setDataPosition(0);
                this.iS = ef.CREATOR.w(parcelObtain);
                parcelObtain.recycle();
            }
        }
        return this.iS;
    }

    public ef bR() {
        return bS();
    }

    @Override
    public Object freeze() {
        return bR();
    }

    @Override
    public String getId() {
        return bS().getId();
    }

    @Override
    public ItemScope getResult() {
        return bS().getResult();
    }

    @Override
    public String getStartDate() {
        return bS().getStartDate();
    }

    @Override
    public ItemScope getTarget() {
        return bS().getTarget();
    }

    @Override
    public String getType() {
        return bS().getType();
    }

    @Override
    public boolean hasId() {
        return bS().hasId();
    }

    @Override
    public boolean hasResult() {
        return bS().hasId();
    }

    @Override
    public boolean hasStartDate() {
        return bS().hasStartDate();
    }

    @Override
    public boolean hasTarget() {
        return bS().hasTarget();
    }

    @Override
    public boolean hasType() {
        return bS().hasType();
    }
}
