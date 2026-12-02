package com.sessionm.a.a;

public enum a$a {
    ANDROID_CACHE,
    CUSTOM_CACHE,
    NO_CACHE;

    // proguard renamed valueOf / values; javac still makes its own pair.
    public static a$a n(String str) {
        return (a$a) Enum.valueOf(a$a.class, str);
    }

    public static a$a[] A() {
        return values();
    }
}
