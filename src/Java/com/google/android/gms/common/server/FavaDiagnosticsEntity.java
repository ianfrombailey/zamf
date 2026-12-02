package com.google.android.gms.common.server;

import android.os.Parcel;
import com.google.android.gms.internal.ae;

public class FavaDiagnosticsEntity implements ae {
    public static final FavaDiagnosticsEntityCreator CREATOR = new FavaDiagnosticsEntityCreator();
    public static final String EXTRA_NAMESPACE = "namespace";
    public static final String EXTRA_TYPE_NUM = "typeNum";
    final int T;
    public final String namespace;
    public final int typeNum;

    public FavaDiagnosticsEntity(int versionCode, String namespace, int typeNum) {
        this.T = versionCode;
        this.namespace = namespace;
        this.typeNum = typeNum;
    }

    public FavaDiagnosticsEntity(String namespace, int typeNum) {
        this.T = 1;
        this.namespace = namespace;
        this.typeNum = typeNum;
    }

    @Override
    public int describeContents() {
        return 0;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        FavaDiagnosticsEntityCreator.a(this, out, flags);
    }
}
