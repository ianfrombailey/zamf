package com.playhaven.src.utils;

import android.text.TextUtils;
import android.util.Base64;
import android.util.Log;
import com.playhaven.src.common.PHConfig;
import java.io.UnsupportedEncodingException;
import java.net.URLDecoder;
import java.net.URLEncoder;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Formatter;
import java.util.HashMap;
import java.util.Map;
import java.util.UUID;

public class PHStringUtil {
    public static UUIDGenerator UUID_GENERATOR = new DefaultUUIDGenerator();

    private static class DefaultUUIDGenerator implements UUIDGenerator {
        private DefaultUUIDGenerator() {
        }

        @Override
        public String generateUUID() {
            return UUID.randomUUID().toString();
        }
    }

    public interface UUIDGenerator {
        String generateUUID();
    }

    public static String base64Digest(String str) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        String strConvertToBase64 = convertToBase64(dataDigest(str));
        return strConvertToBase64.substring(0, strConvertToBase64.length() - 1);
    }

    private static String convertToBase64(byte[] bArr) throws UnsupportedEncodingException {
        if (bArr == null) {
            return null;
        }
        return new String(Base64.encode(bArr, 9), "UTF8");
    }

    private static String convertToHex(byte[] bArr) {
        StringBuilder sb = new StringBuilder(bArr.length * 2);
        Formatter formatter = new Formatter(sb);
        for (byte b : bArr) {
            formatter.format("%02x", Byte.valueOf(b));
        }
        return sb.toString();
    }

    public static String createQuery(HashMap<String, String> map) {
        if (map == null) {
            return null;
        }
        StringBuilder sb = new StringBuilder();
        for (Map.Entry<String, String> entry : map.entrySet()) {
            String key = entry.getKey();
            String value = entry.getValue();
            if (key != null && value != null) {
                sb.append(String.format(sb.length() == 0 ? "%s=%s" : "&%s=%s", urlEncode(key), weakUrlEncode(value)));
            }
        }
        return sb.toString();
    }

    public static HashMap<String, String> createQueryDict(String str) {
        if (str == null) {
            return null;
        }
        HashMap<String, String> map = new HashMap<>();
        for (String str2 : str.split("&|\\?")) {
            String[] strArrSplit = str2.split("=");
            if (strArrSplit.length >= 2) {
                map.put(urlDecode(strArrSplit[0]), urlDecode(strArrSplit[1]));
            }
        }
        return map;
    }

    private static byte[] dataDigest(String str) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        if (str == null) {
            return null;
        }
        return MessageDigest.getInstance("SHA-1").digest(str.getBytes("UTF8"));
    }

    public static String decodeURL(String str) {
        throw new UnsupportedOperationException("This method is not yet implemented");
    }

    public static String encodeHtml(String str) {
        return TextUtils.htmlEncode(str);
    }

    public static String encodeURL(String str) {
        throw new UnsupportedOperationException("This method is not yet implemented");
    }

    public static String generateUUID() {
        return UUID_GENERATOR.generateUUID();
    }

    public static String hexDigest(String str) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        return convertToHex(dataDigest(str));
    }

    public static void log(String str) {
        Log.i(String.format("|Playhaven-%s|", PHConfig.sdk_version), str);
    }

    public static String queryComponent(String str) {
        int iIndexOf = str.indexOf("?");
        if (iIndexOf == -1) {
            return null;
        }
        return str.substring(iIndexOf + 1);
    }

    public static String urlDecode(String str) {
        return URLDecoder.decode(str);
    }

    public static String urlEncode(String str) {
        return URLEncoder.encode(str);
    }

    public static String weakUrlEncode(String str) {
        if (str == null) {
            return null;
        }
        String[] strArr = {";", "?", " ", "&", "=", "$", ",", "[", "]", "#", "!", "'", "(", ")", "*"};
        String[] strArr2 = {"%3B", "%3F", "+", "%26", "%3D", "%24", "%2C", "%5B", "%5D", "%21", "%27", "%28", "%28", "%29", "%2A"};
        StringBuilder sb = new StringBuilder(str);
        for (int i = 0; i < strArr2.length; i++) {
            String str2 = strArr[i];
            String str3 = strArr2[i];
            for (int iIndexOf = sb.indexOf(str2); iIndexOf != -1; iIndexOf = sb.indexOf(str2)) {
                sb.replace(iIndexOf, str2.length() + iIndexOf, str3);
            }
        }
        return sb.toString();
    }
}
