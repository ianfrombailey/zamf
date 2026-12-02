package com.sessionm.a.a;

// anonymous class of g, written out because proguard renamed its fields.
class g$1 implements c.a {
    final g bA;

    g$1(g bA) {
        this.bA = bA;
    }

    @Override
    public void b(String str, String str2) {
        if (str.equalsIgnoreCase("no-cache")) {
            g.a(this.bA, true);
            return;
        }
        if (str.equalsIgnoreCase("max-age")) {
            g.a(this.bA, c.p(str2));
            return;
        }
        if (str.equalsIgnoreCase("max-stale")) {
            g.b(this.bA, c.p(str2));
        } else if (str.equalsIgnoreCase("min-fresh")) {
            g.c(this.bA, c.p(str2));
        } else if (str.equalsIgnoreCase("only-if-cached")) {
            g.b(this.bA, true);
        }
    }
}
