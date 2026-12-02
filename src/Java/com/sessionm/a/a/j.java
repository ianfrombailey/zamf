package com.sessionm.a.a;

public enum j {
    CACHE,
    CONDITIONAL_CACHE,
    NETWORK;

    // proguard renamed valueOf / values; javac still makes its own pair.
    public static j A(String str) {
        return (j) Enum.valueOf(j.class, str);
    }

    public static j[] au() {
        return values();
    }

    public boolean av() {
        return this == CONDITIONAL_CACHE || this == NETWORK;
    }
}
