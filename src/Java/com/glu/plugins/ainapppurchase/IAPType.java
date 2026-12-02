package com.glu.plugins.ainapppurchase;

public enum IAPType {
    UNKNOWN(0),
    INAPPPURCHASE(1),
    INAPPPURCHASE_MANAGED(3),
    INAPPPURCHASE_UNMANAGED(5),
    SUBSCRIPTION(8);

    private final int value;

    IAPType(int v) {
        this.value = v;
    }

    public static IAPType fromInt(int v) {
        IAPType[] arr$ = values();
        for (IAPType t : arr$) {
            if (t.toInt() == v) {
                return t;
            }
        }
        return UNKNOWN;
    }

    public int toInt() {
        return this.value;
    }
}
