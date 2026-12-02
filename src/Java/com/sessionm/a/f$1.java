package com.sessionm.a;

import java.util.Comparator;

// anonymous class of f, written out because proguard renamed its fields.
class f$1 implements Comparator<String> {
    final f E;

    f$1(f E) {
        this.E = E;
    }

    @Override
    public int compare(String str2, String str3) {
        String[] strArrSplit2 = str2.split("=");
        String str4 = strArrSplit2[0];
        String str5 = strArrSplit2.length > 1 ? strArrSplit2[1] : "";
        for (int i = 2; i < strArrSplit2.length; i++) {
            str5 = str5 + "=" + strArrSplit2[i];
        }
        String[] strArrSplit3 = str3.split("=");
        String str6 = strArrSplit3[0];
        String str7 = strArrSplit3.length > 1 ? strArrSplit3[1] : "";
        for (int i2 = 2; i2 < strArrSplit3.length; i2++) {
            str7 = str7 + "=" + strArrSplit3[i2];
        }
        return str4.equals(str6) ? str5.compareTo(str7) : str4.compareTo(str6);
    }
}
