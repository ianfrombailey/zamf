package com.skplanet.internal.dodo;

public final class dodo056 {
    public static final String PLUGIN_MODE_C = "release";
    public static final String PLUGIN_MODE_D = "development";
    private static dodo056 mInstance;
    private final int mode;

    private dodo056(String pluginMode) {
        if (pluginMode.equalsIgnoreCase("development")) {
            this.mode = 0;
        } else if (pluginMode.equalsIgnoreCase("release")) {
            this.mode = 1;
        } else {
            this.mode = 1;
        }
    }

    public int getPluginMode() {
        return this.mode;
    }

    public static dodo056 getInstance(String pluginMode) {
        if (mInstance != null) {
            return mInstance;
        }
        mInstance = new dodo056(pluginMode);
        return mInstance;
    }

    public static dodo056 getInstance() {
        if (mInstance != null) {
            return mInstance;
        }
        mInstance = new dodo056("release");
        return mInstance;
    }
}
