package com.flurry.android;

import java.util.Map;

final class af {
    final String bu;
    final Map<String, String> bv;
    final cw bw;

    af(String str, Map<String, String> map, cw cwVar) {
        this.bu = str;
        this.bv = map;
        this.bw = cwVar;
    }

    public final String toString() {
        return "action=" + this.bu + ",params=" + this.bv + "," + this.bw;
    }
}
