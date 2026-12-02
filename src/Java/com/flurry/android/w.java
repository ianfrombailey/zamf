package com.flurry.android;

import java.util.Iterator;
import java.util.Map;

final class w {
    private static String d = "FlurryAgent";
    private FlurryAds Q;

    w(FlurryAds flurryAds) {
        this.Q = flurryAds;
    }

    private static boolean a(String str, String str2) {
        return str2.equals("%{" + str + "}");
    }

    final String a(cz czVar, AdUnit adUnit, String str, String str2) {
        String str3;
        if (a("fids", str2)) {
            String str4 = "0:" + this.Q.getPhoneId();
            db.c(d, "Replacing param fids with: " + str4);
            return str.replace(str2, bd.p(str4));
        }
        if (a("sid", str2)) {
            String strValueOf = String.valueOf(this.Q.L());
            db.c(d, "Replacing param sid with: " + strValueOf);
            return str.replace(str2, bd.p(strValueOf));
        }
        if (a("lid", str2)) {
            String strValueOf2 = String.valueOf(czVar.getIndex());
            db.c(d, "Replacing param lid with: " + strValueOf2);
            return str.replace(str2, bd.p(strValueOf2));
        }
        if (a("guid", str2)) {
            String strAt = czVar.at();
            db.c(d, "Replacing param guid with: " + strAt);
            return str.replace(str2, bd.p(strAt));
        }
        if (a("ats", str2)) {
            String strValueOf3 = String.valueOf(System.currentTimeMillis());
            db.c(d, "Replacing param ats with: " + strValueOf3);
            return str.replace(str2, bd.p(strValueOf3));
        }
        if (a("apik", str2)) {
            String strW = FlurryAds.w();
            db.c(d, "Replacing param apik with: " + strW);
            return str.replace(str2, bd.p(strW));
        }
        if (a("hid", str2)) {
            String string = adUnit.getAdSpace().toString();
            db.c(d, "Replacing param hid with: " + string);
            return str.replace(str2, bd.p(string));
        }
        if (a("eso", str2)) {
            String string2 = Long.toString(System.currentTimeMillis() - this.Q.L());
            db.c(d, "Replacing param eso with: " + string2);
            return str.replace(str2, bd.p(string2));
        }
        if (a("uc", str2)) {
            String str5 = "";
            Iterator<Map.Entry<String, String>> it = this.Q.O().entrySet().iterator();
            while (true) {
                str3 = str5;
                if (!it.hasNext()) {
                    break;
                }
                Map.Entry<String, String> next = it.next();
                str5 = str3 + "c_" + bd.p(next.getKey()) + "=" + bd.p(next.getValue()) + "&";
            }
            db.c(d, "Replacing param uc with: " + str3);
            String strReplace = str.replace(str2, str3);
            if (str3.equals("") && strReplace.length() > 0) {
                return strReplace.substring(0, strReplace.length() - 1);
            }
            return strReplace;
        }
        db.c(d, "Unknown param: " + str2);
        return str.replace(str2, "");
    }
}
