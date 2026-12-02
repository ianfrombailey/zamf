package com.playhaven.src.utils;

import com.playhaven.src.common.PHConfig;

public class PHConversionUtils {
    public static float dipToPixels(float f) {
        return PHConfig.screen_density * f;
    }
}
