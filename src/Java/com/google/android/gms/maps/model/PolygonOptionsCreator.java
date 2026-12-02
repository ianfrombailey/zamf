package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;
import java.util.ArrayList;

public class PolygonOptionsCreator implements Parcelable.Creator<PolygonOptions> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(PolygonOptions polygonOptions, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, polygonOptions.u());
        ad.b(parcel, 2, polygonOptions.getPoints(), false);
        ad.c(parcel, 3, polygonOptions.aZ(), false);
        ad.a(parcel, 4, polygonOptions.getStrokeWidth());
        ad.c(parcel, 5, polygonOptions.getStrokeColor());
        ad.c(parcel, 6, polygonOptions.getFillColor());
        ad.a(parcel, 7, polygonOptions.getZIndex());
        ad.a(parcel, 8, polygonOptions.isVisible());
        ad.a(parcel, 9, polygonOptions.isGeodesic());
        ad.C(parcel, iD);
    }

    @Override
    public PolygonOptions createFromParcel(Parcel parcel) {
        float fI = 0.0f;
        boolean zC = false;
        int iC = ac.c(parcel);
        ArrayList arrayListC = null;
        ArrayList arrayList = new ArrayList();
        boolean zC2 = false;
        int iF = 0;
        int iF2 = 0;
        float fI2 = 0.0f;
        int iF3 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF3 = ac.f(parcel, iB);
                    break;
                case 2:
                    arrayListC = ac.c(parcel, iB, LatLng.CREATOR);
                    break;
                case 3:
                    ac.a(parcel, iB, arrayList, getClass().getClassLoader());
                    break;
                case 4:
                    fI2 = ac.i(parcel, iB);
                    break;
                case 5:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 6:
                    iF = ac.f(parcel, iB);
                    break;
                case 7:
                    fI = ac.i(parcel, iB);
                    break;
                case 8:
                    zC2 = ac.c(parcel, iB);
                    break;
                case 9:
                    zC = ac.c(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new PolygonOptions(iF3, arrayListC, arrayList, fI2, iF2, iF, fI, zC2, zC);
    }

    @Override
    public PolygonOptions[] newArray(int size) {
        return new PolygonOptions[size];
    }

}
