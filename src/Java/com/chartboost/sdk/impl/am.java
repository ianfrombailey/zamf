package com.chartboost.sdk.impl;

import java.util.LinkedHashMap;
import java.util.Map;
import java.util.regex.Pattern;

// raw LinkedHashMap: proguard folded put(String, Object) into its put(Object, Object) bridge
public class am extends LinkedHashMap implements aj {
    @Override
    public Object put(Object x0, Object x1) {
        return a((String) x0, x1);
    }

    public am() {
    }

    public am(String str, Object obj) {
        a(str, obj);
    }

    @Override
    public boolean b(String str) {
        return super.containsKey(str);
    }

    @Override
    public Object a(String str) {
        return super.get(str);
    }

    @Override
    public Object a(String str, Object obj) {
        return super.put(str, obj);
    }

    @Override
    public void putAll(Map m) {
        for (Map.Entry entry : (Iterable<Map.Entry>) m.entrySet()) {
            a(entry.getKey().toString(), entry.getValue());
        }
    }

    @Override
    public String toString() {
        return ac.a(this);
    }

    @Override
    public boolean equals(Object o) {
        if (!(o instanceof aj)) {
            return false;
        }
        aj ajVar = (aj) o;
        if (!keySet().equals(ajVar.keySet())) {
            return false;
        }
        for (String str : (Iterable<String>) keySet()) {
            Object objA = a(str);
            Object objA2 = ajVar.a(str);
            if (objA == null && objA2 != null) {
                return false;
            }
            if (objA2 == null) {
                if (objA != null) {
                    return false;
                }
            } else if ((objA instanceof Number) && (objA2 instanceof Number)) {
                if (((Number) objA).doubleValue() != ((Number) objA2).doubleValue()) {
                    return false;
                }
            } else if ((objA instanceof Pattern) && (objA2 instanceof Pattern)) {
                Pattern pattern = (Pattern) objA;
                Pattern pattern2 = (Pattern) objA2;
                if (!pattern.pattern().equals(pattern2.pattern()) || pattern.flags() != pattern2.flags()) {
                    return false;
                }
            } else if (!objA.equals(objA2)) {
                return false;
            }
        }
        return true;
    }
}
