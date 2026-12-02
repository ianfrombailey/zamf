package com.jirbo.adcolony;

import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

public class URLSigner {
    private static String base64_alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    private static byte[] key;

    public static String sign(String request, String key_string) {
        return request + "&hash=" + getHash(request, key_string);
    }

    static String getHash(String request, String key_string) {
        key = key_string.getBytes();
        try {
            SecretKeySpec sha1_key = new SecretKeySpec(key, "HmacSHA1");
            Mac mac = Mac.getInstance("HmacSHA1");
            mac.init(sha1_key);
            byte[] sig_bytes = mac.doFinal(request.getBytes());
            StringBuilder buffer = new StringBuilder(sig_bytes.length * 2);
            for (byte b : sig_bytes) {
                int left = (b >> 4) & 15;
                int right = b & 15;
                if (left < 10) {
                    buffer.append((char) (left + 48));
                } else {
                    buffer.append((char) ((left - 10) + 97));
                }
                if (right < 10) {
                    buffer.append((char) (right + 48));
                } else {
                    buffer.append((char) ((right - 10) + 97));
                }
            }
            return buffer.toString();
        } catch (Exception err) {
            AdColony.logError("Error signing URL: " + request);
            AdColony.logError(err.toString());
            return "";
        }
    }
}
