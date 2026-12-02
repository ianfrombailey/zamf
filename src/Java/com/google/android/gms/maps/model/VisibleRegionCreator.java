package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class VisibleRegionCreator implements Parcelable.Creator<VisibleRegion> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(VisibleRegion visibleRegion, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, visibleRegion.u());
        ad.a(parcel, 2, (Parcelable) visibleRegion.nearLeft, i, false);
        ad.a(parcel, 3, (Parcelable) visibleRegion.nearRight, i, false);
        ad.a(parcel, 4, (Parcelable) visibleRegion.farLeft, i, false);
        ad.a(parcel, 5, (Parcelable) visibleRegion.farRight, i, false);
        ad.a(parcel, 6, (Parcelable) visibleRegion.latLngBounds, i, false);
        ad.C(parcel, iD);
    }

    @Override
    public VisibleRegion createFromParcel(Parcel parcel) {
        LatLngBounds latLngBounds = null;
        int iC = ac.c(parcel);
        int iF = 0;
        LatLng latLng = null;
        LatLng latLng2 = null;
        LatLng latLng3 = null;
        LatLng latLng4 = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    break;
                case 2:
                    latLng4 = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 3:
                    latLng3 = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 4:
                    latLng2 = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 5:
                    latLng = (LatLng) ac.a(parcel, iB, LatLng.CREATOR);
                    break;
                case 6:
                    latLngBounds = (LatLngBounds) ac.a(parcel, iB, LatLngBounds.CREATOR);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new VisibleRegion(iF, latLng4, latLng3, latLng2, latLng, latLngBounds);
    }

    @Override
    public VisibleRegion[] newArray(int size) {
        return new VisibleRegion[size];
    }

}
