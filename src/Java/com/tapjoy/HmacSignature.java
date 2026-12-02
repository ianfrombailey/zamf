package com.tapjoy;

import android.net.Uri;
import android.util.Log;
import java.util.Map;
import java.util.TreeSet;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;

public class HmacSignature {
    private String _method;
    private String _secret;

    public HmacSignature(String method, String secret) {
        this._method = method;
        this._secret = secret;
    }

    public String sign(String url, Map<String, String> params) {
        try {
            SecretKeySpec signingKey = new SecretKeySpec(this._secret.getBytes(), this._method);
            Mac mac = Mac.getInstance(this._method);
            mac.init(signingKey);
            byte[] hmac = mac.doFinal(prepareMessage(url, params).getBytes());
            StringBuilder sb = new StringBuilder();
            for (byte b : hmac) {
                String ch = Integer.toHexString(b & 255);
                if (ch.length() == 1) {
                    sb.append('0');
                }
                sb.append(ch);
            }
            return sb.toString();
        } catch (Exception e) {
            return null;
        }
    }

    public boolean matches(String url, Map<String, String> params, String signature) {
        String sig = sign(url, params);
        return sig.equals(signature);
    }

    private String prepareMessage(String url, Map<String, String> params) {
        Uri uri = Uri.parse(url);
        String baseUrl = uri.getScheme() + "://" + uri.getHost();
        boolean dropPort = (uri.getScheme().equals("http") && uri.getPort() == 80) || (uri.getScheme().equals("https") && uri.getPort() == 443);
        if (!dropPort && -1 != uri.getPort()) {
            baseUrl = baseUrl + ":" + uri.getPort();
        }
        String baseUrl2 = baseUrl.toLowerCase() + uri.getPath();
        String paramStr = prepareParams(params);
        String baseUrl3 = "POST&" + Uri.encode(baseUrl2) + "&" + Uri.encode(paramStr);
        Log.v("HmacSignature", "Base Url: " + baseUrl3);
        return baseUrl3;
    }

    private String prepareParams(Map<String, String> params) {
        TreeSet<String> keys = new TreeSet<>(params.keySet());
        StringBuilder message = new StringBuilder();
        for (String key : keys) {
            String val = params.get(key);
            message.append(key + "=" + val + "&");
        }
        message.deleteCharAt(message.lastIndexOf("&"));
        Log.v("HmacSignature", "Unhashed String: " + message.toString());
        return message.toString();
    }
}
