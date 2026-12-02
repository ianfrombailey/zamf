package com.sessionm.a.a;

// anonymous class of i, written out because proguard renamed its fields.
class i$1 implements c.a {
    final i bS;

    i$1(i bS) {
        this.bS = bS;
    }

    @Override
    public void b(String str, String str2) {
        if (str.equalsIgnoreCase("no-cache")) {
            i.a(this.bS, true);
            return;
        }
        if (str.equalsIgnoreCase("no-store")) {
            i.b(this.bS, true);
            return;
        }
        if (str.equalsIgnoreCase("max-age")) {
            i.a(this.bS, c.p(str2));
            return;
        }
        if (str.equalsIgnoreCase("s-maxage")) {
            i.b(this.bS, c.p(str2));
        } else if (str.equalsIgnoreCase("public")) {
            i.c(this.bS, true);
        } else if (str.equalsIgnoreCase("must-revalidate")) {
            i.d(this.bS, true);
        }
    }
}
