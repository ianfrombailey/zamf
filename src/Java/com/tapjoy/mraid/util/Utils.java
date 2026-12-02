package com.tapjoy.mraid.util;

import android.os.Bundle;

public class Utils {
    private static final String CHAR_SET = "ISO-8859-1";

    public static String byteToHex(byte b) {
        char[] hexDigit = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
        char[] array = {hexDigit[(b >> 4) & 15], hexDigit[b & 15]};
        return new String(array);
    }

    public static String convert(String str) {
        try {
            byte[] array = str.getBytes();
            StringBuffer buffer = new StringBuffer();
            for (int k = 0; k < array.length; k++) {
                if ((array[k] & 128) > 0) {
                    buffer.append("%" + byteToHex(array[k]));
                } else {
                    buffer.append((char) array[k]);
                }
            }
            return new String(buffer.toString().getBytes(), CHAR_SET);
        } catch (Exception e) {
            return null;
        }
    }

    public static String getData(String key, Bundle data) {
        return data.getString(key);
    }
}
