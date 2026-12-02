package com.google.android.gms.maps.model;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class TileCreator implements Parcelable.Creator<Tile> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(Tile tile, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, tile.u());
        ad.c(parcel, 2, tile.width);
        ad.c(parcel, 3, tile.height);
        ad.a(parcel, 4, tile.data, false);
        ad.C(parcel, iD);
    }

    @Override
    public Tile createFromParcel(Parcel parcel) {
        int iF = 0;
        int iC = ac.c(parcel);
        byte[] bArrO = null;
        int iF2 = 0;
        int iF3 = 0;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF3 = ac.f(parcel, iB);
                    break;
                case 2:
                    iF2 = ac.f(parcel, iB);
                    break;
                case 3:
                    iF = ac.f(parcel, iB);
                    break;
                case 4:
                    bArrO = ac.o(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new Tile(iF3, iF2, iF, bArrO);
    }

    @Override
    public Tile[] newArray(int size) {
        return new Tile[size];
    }

}
