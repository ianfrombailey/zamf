package com.glu.plugins.ainapppurchase.utils;

import android.content.Context;
import com.glu.plugins.ajavatools.AJTUtil;
import java.io.File;
import java.util.logging.Logger;

public class PropertiesHelper {
    private final Context context;
    private final File dynamicPropertiesPath;
    private final Logger log = Logger.getLogger(getClass().getName());

    public PropertiesHelper(Context context, File dynamicPropertiesPath) {
        this.context = context;
        this.dynamicPropertiesPath = dynamicPropertiesPath;
    }

    public String getProperty(String key) {
        return AJTUtil.GetProperty(key);
    }
}
