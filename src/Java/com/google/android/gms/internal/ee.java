package com.google.android.gms.internal;

import android.os.Parcel;
import android.os.Parcelable;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.Set;

public class ee implements Parcelable.Creator {
    static void a(ed edVar, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        Set<Integer> setBy = edVar.by();
        if (setBy.contains(1)) {
            ad.c(parcel, 1, edVar.u());
        }
        if (setBy.contains(2)) {
            ad.a(parcel, 2, (Parcelable) edVar.bz(), i, true);
        }
        if (setBy.contains(3)) {
            ad.a(parcel, 3, edVar.getAdditionalName(), true);
        }
        if (setBy.contains(4)) {
            ad.a(parcel, 4, (Parcelable) edVar.bA(), i, true);
        }
        if (setBy.contains(5)) {
            ad.a(parcel, 5, edVar.getAddressCountry(), true);
        }
        if (setBy.contains(6)) {
            ad.a(parcel, 6, edVar.getAddressLocality(), true);
        }
        if (setBy.contains(7)) {
            ad.a(parcel, 7, edVar.getAddressRegion(), true);
        }
        if (setBy.contains(8)) {
            ad.b(parcel, 8, edVar.bB(), true);
        }
        if (setBy.contains(9)) {
            ad.c(parcel, 9, edVar.getAttendeeCount());
        }
        if (setBy.contains(10)) {
            ad.b(parcel, 10, edVar.bC(), true);
        }
        if (setBy.contains(11)) {
            ad.a(parcel, 11, (Parcelable) edVar.bD(), i, true);
        }
        if (setBy.contains(12)) {
            ad.b(parcel, 12, edVar.bE(), true);
        }
        if (setBy.contains(13)) {
            ad.a(parcel, 13, edVar.getBestRating(), true);
        }
        if (setBy.contains(14)) {
            ad.a(parcel, 14, edVar.getBirthDate(), true);
        }
        if (setBy.contains(15)) {
            ad.a(parcel, 15, (Parcelable) edVar.bF(), i, true);
        }
        if (setBy.contains(17)) {
            ad.a(parcel, 17, edVar.getContentSize(), true);
        }
        if (setBy.contains(16)) {
            ad.a(parcel, 16, edVar.getCaption(), true);
        }
        if (setBy.contains(19)) {
            ad.b(parcel, 19, edVar.bG(), true);
        }
        if (setBy.contains(18)) {
            ad.a(parcel, 18, edVar.getContentUrl(), true);
        }
        if (setBy.contains(21)) {
            ad.a(parcel, 21, edVar.getDateModified(), true);
        }
        if (setBy.contains(20)) {
            ad.a(parcel, 20, edVar.getDateCreated(), true);
        }
        if (setBy.contains(23)) {
            ad.a(parcel, 23, edVar.getDescription(), true);
        }
        if (setBy.contains(22)) {
            ad.a(parcel, 22, edVar.getDatePublished(), true);
        }
        if (setBy.contains(25)) {
            ad.a(parcel, 25, edVar.getEmbedUrl(), true);
        }
        if (setBy.contains(24)) {
            ad.a(parcel, 24, edVar.getDuration(), true);
        }
        if (setBy.contains(27)) {
            ad.a(parcel, 27, edVar.getFamilyName(), true);
        }
        if (setBy.contains(26)) {
            ad.a(parcel, 26, edVar.getEndDate(), true);
        }
        if (setBy.contains(29)) {
            ad.a(parcel, 29, (Parcelable) edVar.bH(), i, true);
        }
        if (setBy.contains(28)) {
            ad.a(parcel, 28, edVar.getGender(), true);
        }
        if (setBy.contains(31)) {
            ad.a(parcel, 31, edVar.getHeight(), true);
        }
        if (setBy.contains(30)) {
            ad.a(parcel, 30, edVar.getGivenName(), true);
        }
        if (setBy.contains(34)) {
            ad.a(parcel, 34, (Parcelable) edVar.bI(), i, true);
        }
        if (setBy.contains(32)) {
            ad.a(parcel, 32, edVar.getId(), true);
        }
        if (setBy.contains(33)) {
            ad.a(parcel, 33, edVar.getImage(), true);
        }
        if (setBy.contains(38)) {
            ad.a(parcel, 38, edVar.getLongitude());
        }
        if (setBy.contains(39)) {
            ad.a(parcel, 39, edVar.getName(), true);
        }
        if (setBy.contains(36)) {
            ad.a(parcel, 36, edVar.getLatitude());
        }
        if (setBy.contains(37)) {
            ad.a(parcel, 37, (Parcelable) edVar.bJ(), i, true);
        }
        if (setBy.contains(42)) {
            ad.a(parcel, 42, edVar.getPlayerType(), true);
        }
        if (setBy.contains(43)) {
            ad.a(parcel, 43, edVar.getPostOfficeBoxNumber(), true);
        }
        if (setBy.contains(40)) {
            ad.a(parcel, 40, (Parcelable) edVar.bK(), i, true);
        }
        if (setBy.contains(41)) {
            ad.b(parcel, 41, edVar.bL(), true);
        }
        if (setBy.contains(46)) {
            ad.a(parcel, 46, (Parcelable) edVar.bM(), i, true);
        }
        if (setBy.contains(47)) {
            ad.a(parcel, 47, edVar.getStartDate(), true);
        }
        if (setBy.contains(44)) {
            ad.a(parcel, 44, edVar.getPostalCode(), true);
        }
        if (setBy.contains(45)) {
            ad.a(parcel, 45, edVar.getRatingValue(), true);
        }
        if (setBy.contains(51)) {
            ad.a(parcel, 51, edVar.getThumbnailUrl(), true);
        }
        if (setBy.contains(50)) {
            ad.a(parcel, 50, (Parcelable) edVar.bN(), i, true);
        }
        if (setBy.contains(49)) {
            ad.a(parcel, 49, edVar.getText(), true);
        }
        if (setBy.contains(48)) {
            ad.a(parcel, 48, edVar.getStreetAddress(), true);
        }
        if (setBy.contains(55)) {
            ad.a(parcel, 55, edVar.getWidth(), true);
        }
        if (setBy.contains(54)) {
            ad.a(parcel, 54, edVar.getUrl(), true);
        }
        if (setBy.contains(53)) {
            ad.a(parcel, 53, edVar.getType(), true);
        }
        if (setBy.contains(52)) {
            ad.a(parcel, 52, edVar.getTickerSymbol(), true);
        }
        if (setBy.contains(56)) {
            ad.a(parcel, 56, edVar.getWorstRating(), true);
        }
        ad.C(parcel, iD);
    }

    public ed[] P(int i) {
        return new ed[i];
    }

    @Override
    public Object createFromParcel(Parcel x0) {
        return v(x0);
    }

    @Override
    public Object[] newArray(int x0) {
        return P(x0);
    }

    public ed v(Parcel parcel) {
        int iC = ac.c(parcel);
        HashSet hashSet = new HashSet();
        int iF = 0;
        ed edVar = null;
        ArrayList<String> arrayListX = null;
        ed edVar2 = null;
        String strL = null;
        String strL2 = null;
        String strL3 = null;
        ArrayList arrayListC = null;
        int iF2 = 0;
        ArrayList arrayListC2 = null;
        ed edVar3 = null;
        ArrayList arrayListC3 = null;
        String strL4 = null;
        String strL5 = null;
        ed edVar4 = null;
        String strL6 = null;
        String strL7 = null;
        String strL8 = null;
        ArrayList arrayListC4 = null;
        String strL9 = null;
        String strL10 = null;
        String strL11 = null;
        String strL12 = null;
        String strL13 = null;
        String strL14 = null;
        String strL15 = null;
        String strL16 = null;
        String strL17 = null;
        ed edVar5 = null;
        String strL18 = null;
        String strL19 = null;
        String strL20 = null;
        String strL21 = null;
        ed edVar6 = null;
        double dJ = 0.0d;
        ed edVar7 = null;
        double dJ2 = 0.0d;
        String strL22 = null;
        ed edVar8 = null;
        ArrayList arrayListC5 = null;
        String strL23 = null;
        String strL24 = null;
        String strL25 = null;
        String strL26 = null;
        ed edVar9 = null;
        String strL27 = null;
        String strL28 = null;
        String strL29 = null;
        ed edVar10 = null;
        String strL30 = null;
        String strL31 = null;
        String strL32 = null;
        String strL33 = null;
        String strL34 = null;
        String strL35 = null;
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    iF = ac.f(parcel, iB);
                    hashSet.add(1);
                    break;
                case 2:
                    ed edVar11 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(2);
                    edVar = edVar11;
                    break;
                case 3:
                    arrayListX = ac.x(parcel, iB);
                    hashSet.add(3);
                    break;
                case 4:
                    ed edVar12 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(4);
                    edVar2 = edVar12;
                    break;
                case 5:
                    strL = ac.l(parcel, iB);
                    hashSet.add(5);
                    break;
                case 6:
                    strL2 = ac.l(parcel, iB);
                    hashSet.add(6);
                    break;
                case 7:
                    strL3 = ac.l(parcel, iB);
                    hashSet.add(7);
                    break;
                case 8:
                    arrayListC = ac.c(parcel, iB, ed.CREATOR);
                    hashSet.add(8);
                    break;
                case 9:
                    iF2 = ac.f(parcel, iB);
                    hashSet.add(9);
                    break;
                case 10:
                    arrayListC2 = ac.c(parcel, iB, ed.CREATOR);
                    hashSet.add(10);
                    break;
                case 11:
                    ed edVar13 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(11);
                    edVar3 = edVar13;
                    break;
                case 12:
                    arrayListC3 = ac.c(parcel, iB, ed.CREATOR);
                    hashSet.add(12);
                    break;
                case 13:
                    strL4 = ac.l(parcel, iB);
                    hashSet.add(13);
                    break;
                case 14:
                    strL5 = ac.l(parcel, iB);
                    hashSet.add(14);
                    break;
                case 15:
                    ed edVar14 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(15);
                    edVar4 = edVar14;
                    break;
                case 16:
                    strL6 = ac.l(parcel, iB);
                    hashSet.add(16);
                    break;
                case 17:
                    strL7 = ac.l(parcel, iB);
                    hashSet.add(17);
                    break;
                case 18:
                    strL8 = ac.l(parcel, iB);
                    hashSet.add(18);
                    break;
                case 19:
                    arrayListC4 = ac.c(parcel, iB, ed.CREATOR);
                    hashSet.add(19);
                    break;
                case 20:
                    strL9 = ac.l(parcel, iB);
                    hashSet.add(20);
                    break;
                case 21:
                    strL10 = ac.l(parcel, iB);
                    hashSet.add(21);
                    break;
                case 22:
                    strL11 = ac.l(parcel, iB);
                    hashSet.add(22);
                    break;
                case 23:
                    strL12 = ac.l(parcel, iB);
                    hashSet.add(23);
                    break;
                case 24:
                    strL13 = ac.l(parcel, iB);
                    hashSet.add(24);
                    break;
                case 25:
                    strL14 = ac.l(parcel, iB);
                    hashSet.add(25);
                    break;
                case 26:
                    strL15 = ac.l(parcel, iB);
                    hashSet.add(26);
                    break;
                case 27:
                    strL16 = ac.l(parcel, iB);
                    hashSet.add(27);
                    break;
                case 28:
                    strL17 = ac.l(parcel, iB);
                    hashSet.add(28);
                    break;
                case 29:
                    ed edVar15 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(29);
                    edVar5 = edVar15;
                    break;
                case 30:
                    strL18 = ac.l(parcel, iB);
                    hashSet.add(30);
                    break;
                case 31:
                    strL19 = ac.l(parcel, iB);
                    hashSet.add(31);
                    break;
                case 32:
                    strL20 = ac.l(parcel, iB);
                    hashSet.add(32);
                    break;
                case 33:
                    strL21 = ac.l(parcel, iB);
                    hashSet.add(33);
                    break;
                case 34:
                    ed edVar16 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(34);
                    edVar6 = edVar16;
                    break;
                case 35:
                default:
                    ac.b(parcel, iB);
                    break;
                case 36:
                    dJ = ac.j(parcel, iB);
                    hashSet.add(36);
                    break;
                case 37:
                    ed edVar17 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(37);
                    edVar7 = edVar17;
                    break;
                case 38:
                    dJ2 = ac.j(parcel, iB);
                    hashSet.add(38);
                    break;
                case 39:
                    strL22 = ac.l(parcel, iB);
                    hashSet.add(39);
                    break;
                case 40:
                    ed edVar18 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(40);
                    edVar8 = edVar18;
                    break;
                case 41:
                    arrayListC5 = ac.c(parcel, iB, ed.CREATOR);
                    hashSet.add(41);
                    break;
                case 42:
                    strL23 = ac.l(parcel, iB);
                    hashSet.add(42);
                    break;
                case 43:
                    strL24 = ac.l(parcel, iB);
                    hashSet.add(43);
                    break;
                case 44:
                    strL25 = ac.l(parcel, iB);
                    hashSet.add(44);
                    break;
                case 45:
                    strL26 = ac.l(parcel, iB);
                    hashSet.add(45);
                    break;
                case 46:
                    ed edVar19 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(46);
                    edVar9 = edVar19;
                    break;
                case 47:
                    strL27 = ac.l(parcel, iB);
                    hashSet.add(47);
                    break;
                case 48:
                    strL28 = ac.l(parcel, iB);
                    hashSet.add(48);
                    break;
                case 49:
                    strL29 = ac.l(parcel, iB);
                    hashSet.add(49);
                    break;
                case 50:
                    ed edVar20 = (ed) ac.a(parcel, iB, ed.CREATOR);
                    hashSet.add(50);
                    edVar10 = edVar20;
                    break;
                case 51:
                    strL30 = ac.l(parcel, iB);
                    hashSet.add(51);
                    break;
                case 52:
                    strL31 = ac.l(parcel, iB);
                    hashSet.add(52);
                    break;
                case 53:
                    strL32 = ac.l(parcel, iB);
                    hashSet.add(53);
                    break;
                case 54:
                    strL33 = ac.l(parcel, iB);
                    hashSet.add(54);
                    break;
                case 55:
                    strL34 = ac.l(parcel, iB);
                    hashSet.add(55);
                    break;
                case 56:
                    strL35 = ac.l(parcel, iB);
                    hashSet.add(56);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return new ed(hashSet, iF, edVar, arrayListX, edVar2, strL, strL2, strL3, arrayListC, iF2, arrayListC2, edVar3, arrayListC3, strL4, strL5, edVar4, strL6, strL7, strL8, arrayListC4, strL9, strL10, strL11, strL12, strL13, strL14, strL15, strL16, strL17, edVar5, strL18, strL19, strL20, strL21, edVar6, dJ, edVar7, dJ2, strL22, edVar8, arrayListC5, strL23, strL24, strL25, strL26, edVar9, strL27, strL28, strL29, edVar10, strL30, strL31, strL32, strL33, strL34, strL35);
    }
}
