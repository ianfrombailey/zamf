package com.sessionm.a.a;

final class c {

    public interface a {
        void b(String str, String str2);
    }

    c() {
    }

    public static void a(String str, a aVar) {
        int iA;
        String strTrim;
        int i = 0;
        while (i < str.length()) {
            int iA2 = a(str, i, "=,");
            String strTrim2 = str.substring(i, iA2).trim();
            if (iA2 == str.length() || str.charAt(iA2) == ',') {
                i = iA2 + 1;
                aVar.b(strTrim2, null);
            } else {
                int iA3 = a(str, iA2 + 1);
                if (iA3 < str.length() && str.charAt(iA3) == '\"') {
                    int i2 = iA3 + 1;
                    int iA4 = a(str, i2, "\"");
                    strTrim = str.substring(i2, iA4);
                    iA = iA4 + 1;
                } else {
                    iA = a(str, iA3, ",");
                    strTrim = str.substring(iA3, iA).trim();
                }
                String str2 = strTrim;
                i = iA;
                aVar.b(strTrim2, str2);
            }
        }
    }

    private static int a(String str, int i, String str2) {
        while (i < str.length() && str2.indexOf(str.charAt(i)) == -1) {
            i++;
        }
        return i;
    }

    private static int a(String str, int i) {
        char cCharAt;
        while (i < str.length() && ((cCharAt = str.charAt(i)) == ' ' || cCharAt == '\t')) {
            i++;
        }
        return i;
    }

    public static int p(String str) {
        try {
            long j = Long.parseLong(str);
            if (j > 2147483647L) {
                return Integer.MAX_VALUE;
            }
            if (j < 0) {
                return 0;
            }
            return (int) j;
        } catch (NumberFormatException e) {
            return -1;
        }
    }
}
