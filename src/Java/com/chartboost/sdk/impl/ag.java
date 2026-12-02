package com.chartboost.sdk.impl;


import java.nio.charset.Charset;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.logging.Logger;

public class ag {
    static final Logger f = Logger.getLogger("org.bson.BSON");
    private static boolean a = false;
    private static boolean b = false;
    static bd<List<an>> g = new bd<>();
    static bd<List<an>> h = new bd<>();
    protected static Charset i = Charset.forName("UTF-8");
    static ThreadLocal<ai> j = new ThreadLocal() {
        @Override
        protected Object initialValue() {
            return a();
        }

        protected ai a() {
            return new al();
        }
    };
    static ThreadLocal<ah> k = new ThreadLocal() {
        @Override
        protected Object initialValue() {
            return a();
        }

        protected ah a() {
            return new ak();
        }
    };

    public static String a(int i2) {
        StringBuilder sb = new StringBuilder();
        int i3 = i2;
        // the field a hides the private enum a, so values() is reached through a typed null
        for (a aVar : ((a) null).values()) {
            if ((aVar.j & i3) > 0) {
                sb.append(aVar.k);
                i3 -= aVar.j;
            }
        }
        if (i3 > 0) {
            throw new IllegalArgumentException("some flags could not be recognized.");
        }
        return sb.toString();
    }

    private enum a {
        CANON_EQ(128, 'c', "Pattern.CANON_EQ"),
        UNIX_LINES(1, 'd', "Pattern.UNIX_LINES"),
        GLOBAL(256, 'g', null),
        CASE_INSENSITIVE(2, 'i', null),
        MULTILINE(8, 'm', null),
        DOTALL(32, 's', "Pattern.DOTALL"),
        LITERAL(16, 't', "Pattern.LITERAL"),
        UNICODE_CASE(64, 'u', "Pattern.UNICODE_CASE"),
        COMMENTS(4, 'x', null);

        private static final Map<Character, a> m = new HashMap();
        public final int j;
        public final char k;
        public final String l;

        static {
            // the field a hides the private enum a, so values() is reached through a typed null
        for (a aVar : ((a) null).values()) {
                m.put(Character.valueOf(aVar.k), aVar);
            }
        }

        a(int i, char c, String str) {
            this.j = i;
            this.k = c;
            this.l = str;
        }
    }

    public static Object a(Object obj) {
        List<an> listA;
        if (a() && g.a() != 0 && obj != null && (listA = g.a((Object) obj.getClass())) != null) {
            Iterator<an> it = listA.iterator();
            while (it.hasNext()) {
                obj = it.next().a(obj);
            }
        }
        return obj;
    }

    private static boolean a() {
        return a || b;
    }
}
