package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.Set;

public class er implements Parcelable.Creator {
    static void a(eq eqVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = eqVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, eqVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, eqVar.getAboutMe(), true);
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, (Parcelable) eqVar.bT(), i, true);
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, eqVar.getBirthday(), true);
        }
        if (setBy.contains(5)) {
            ad.a(parcel, 5, eqVar.getBraggingRights(), true);
        }
        if (setBy.contains(6)) {
            ad.c(parcel, 6, eqVar.getCircledByCount());
        }
        if (setBy.contains(7)) {
            ad.a(parcel, 7, (Parcelable) eqVar.bU(), i, true);
        }
        if (setBy.contains(8)) {
            ad.a(parcel, 8, eqVar.getCurrentLocation(), true);
        }
        if (setBy.contains(9)) {
            ad.a(parcel, 9, eqVar.getDisplayName(), true);
        }
        if (setBy.contains(10)) {
            ad.b(parcel, 10, eqVar.bV(), true);
        }
        if (setBy.contains(11)) {
            ad.a(parcel, 11, eqVar.bW(), true);
        }
        if (setBy.contains(12)) {
            ad.c(parcel, 12, eqVar.getGender());
        }
        if (setBy.contains(13)) {
            ad.a(parcel, 13, eqVar.isHasApp());
        }
        if (setBy.contains(14)) {
            ad.a(parcel, 14, eqVar.getId(), true);
        }
        if (setBy.contains(15)) {
            ad.a(parcel, 15, (Parcelable) eqVar.bX(), i, true);
        }
        if (setBy.contains(16)) {
            ad.a(parcel, 16, eqVar.isPlusUser());
        }
        if (setBy.contains(19)) {
            ad.a(parcel, 19, (Parcelable) eqVar.bY(), i, true);
        }
        if (setBy.contains(18)) {
            ad.a(parcel, 18, eqVar.getLanguage(), true);
        }
        if (setBy.contains(21)) {
            ad.c(parcel, 21, eqVar.getObjectType());
        }
        if (setBy.contains(20)) {
            ad.a(parcel, 20, eqVar.getNickname(), true);
        }
        if (setBy.contains(23)) {
            ad.b(parcel, 23, eqVar.ca(), true);
        }
        if (setBy.contains(22)) {
            ad.b(parcel, 22, eqVar.bZ(), true);
        }
        if (setBy.contains(25)) {
            ad.c(parcel, 25, eqVar.getRelationshipStatus());
        }
        if (setBy.contains(24)) {
            ad.c(parcel, 24, eqVar.getPlusOneCount());
        }
        if (setBy.contains(27)) {
            ad.a(parcel, 27, eqVar.getUrl(), true);
        }
        if (setBy.contains(26)) {
            ad.a(parcel, 26, eqVar.getTagline(), true);
        }
        if (setBy.contains(29)) {
            ad.a(parcel, 29, eqVar.isVerified());
        }
        if (setBy.contains(28)) {
            ad.b(parcel, 28, eqVar.cb(), true);
        }
        ad.C(parcel, iD);
    }

    public eq F(Parcel parcel) {
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF = 0;
        String strL = null;
        eq.a aVar = null;
        String strL2 = null;
        String strL3 = null;
        int iF2 = 0;
        eq.b bVar = null;
        String strL4 = null;
        String strL5 = null;
        ArrayList arrayListC = null;
        String strL6 = null;
        int iF3 = 0;
        boolean zC = false;
        String strL7 = null;
        eq.d dVar = null;
        boolean zC2 = false;
        String strL8 = null;
        eq.e eVar = null;
        String strL9 = null;
        int iF4 = 0;
        ArrayList arrayListC2 = null;
        ArrayList arrayListC3 = null;
        int iF5 = 0;
        int iF6 = 0;
        String strL10 = null;
        String strL11 = null;
        ArrayList arrayListC4 = null;
        boolean zC3 = false;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    strL = ac.l(parcel, iB);
                    hashSet.add(2);
                    break;
                case 3:
                    eq.a aVar2 = (eq.a) ac.a(parcel, iB, eq.a.CREATOR);
                    hashSet.add(3);
                    aVar = aVar2;
                    break;
                case 4:
                    strL2 = ac.l(parcel, iB);
                    hashSet.add(4);
                    break;
                case 5:
                    strL3 = ac.l(parcel, iB);
                    hashSet.add(5);
                    break;
                case 6:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(6);
                    break;
                case 7:
                    eq.b bVar2 = (eq.b) ac.a(parcel, iB, eq.b.CREATOR);
                    hashSet.add(7);
                    bVar = bVar2;
                    break;
                case 8:
                    strL4 = ac.l(parcel, iB);
                    hashSet.add(8);
                    break;
                case 9:
                    strL5 = ac.l(parcel, iB);
                    hashSet.add(9);
                    break;
                case 10:
                    arrayListC = ac.c(parcel, iB, eq.c.CREATOR);
                    hashSet.add(10);
                    break;
                case 11:
                    strL6 = ac.l(parcel, iB);
                    hashSet.add(11);
                    break;
                case 12:
                    iF3 = ac.f(parcel, iB);
                    hashSet.add(12);
                    break;
                case 13:
                    zC = ac.c(parcel, iB);
                    hashSet.add(13);
                    break;
                case 14:
                    strL7 = ac.l(parcel, iB);
                    hashSet.add(14);
                    break;
                case 15:
                    eq.d dVar2 = (eq.d) ac.a(parcel, iB, eq.d.CREATOR);
                    hashSet.add(15);
                    dVar = dVar2;
                    break;
                case 16:
                    zC2 = ac.c(parcel, iB);
                    hashSet.add(16);
                    break;
                case 17:
                default:
                    ac.b(parcel, iB);
                    break;
                case 18:
                    strL8 = ac.l(parcel, iB);
                    hashSet.add(18);
                    break;
                case 19:
                    eq.e eVar2 = (eq.e) ac.a(parcel, iB, eq.e.CREATOR);
                    hashSet.add(19);
                    eVar = eVar2;
                    break;
                case 20:
                    strL9 = ac.l(parcel, iB);
                    hashSet.add(20);
                    break;
                case 21:
                    iF4 = ac.f(parcel, iB);
                    hashSet.add(21);
                    break;
                case 22:
                    arrayListC2 = ac.c(parcel, iB, eq.g.CREATOR);
                    hashSet.add(22);
                    break;
                case 23:
                    arrayListC3 = ac.c(parcel, iB, eq.h.CREATOR);
                    hashSet.add(23);
                    break;
                case 24:
                    iF5 = ac.f(parcel, iB);
                    hashSet.add(24);
                    break;
                case 25:
                    iF6 = ac.f(parcel, iB);
                    hashSet.add(25);
                    break;
                case 26:
                    strL10 = ac.l(parcel, iB);
                    hashSet.add(26);
                    break;
                case 27:
                    strL11 = ac.l(parcel, iB);
                    hashSet.add(27);
                    break;
                case 28:
                    arrayListC4 = ac.c(parcel, iB, eq.i.CREATOR);
                    hashSet.add(28);
                    break;
                case 29:
                    zC3 = ac.c(parcel, iB);
                    hashSet.add(29);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new eq(hashSet, iF, strL, aVar, strL2, strL3, iF2, bVar, strL4, strL5, arrayListC, strL6, iF3, zC, strL7, dVar, zC2, strL8, eVar, strL9, iF4, arrayListC2, arrayListC3, iF5, iF6, strL10, strL11, arrayListC4, zC3);
    }

    public eq[] Z(int i) {
        return new eq[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return F(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return Z(x0);
    }
}
