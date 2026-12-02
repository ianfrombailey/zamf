package com.tapjoy.mraid.util;

public enum TransitionStringEnum {
    DEFAULT("default"),
    DISSOLVE("dissolve"),
    FADE("fade"),
    ROLL("roll"),
    SLIDE("slide"),
    ZOOM("zoom"),
    NONE("none");

    private String text;

    TransitionStringEnum(String text) {
        this.text = text;
    }

    public String getText() {
        return this.text;
    }

    public static TransitionStringEnum fromString(String text) {
        if (text != null) {
            TransitionStringEnum[] arr$ = values();
            for (TransitionStringEnum b : arr$) {
                if (text.equalsIgnoreCase(b.text)) {
                    return b;
                }
            }
        }
        return null;
    }
}
