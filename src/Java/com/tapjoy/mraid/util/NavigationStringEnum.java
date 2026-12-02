package com.tapjoy.mraid.util;

import com.tapjoy.TJAdUnitConstants;

public enum NavigationStringEnum {
    NONE("none"),
    CLOSE(TJAdUnitConstants.String.CLOSE),
    BACK("back"),
    FORWARD("forward"),
    REFRESH("refresh");

    private String text;

    NavigationStringEnum(String text) {
        this.text = text;
    }

    public String getText() {
        return this.text;
    }

    public static NavigationStringEnum fromString(String text) {
        if (text != null) {
            NavigationStringEnum[] arr$ = values();
            for (NavigationStringEnum b : arr$) {
                if (text.equalsIgnoreCase(b.text)) {
                    return b;
                }
            }
        }
        return null;
    }
}
