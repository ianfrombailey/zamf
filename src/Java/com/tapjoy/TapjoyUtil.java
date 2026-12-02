package com.tapjoy;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.net.Uri;
import android.view.View;
import android.view.ViewGroup;
import android.webkit.WebView;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.InputStream;
import java.io.UnsupportedEncodingException;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.HashMap;
import java.util.Map;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

public class TapjoyUtil {
    private static final String TAG = "TapjoyUtil";
    private static String mraidJs = null;

    public static String SHA1(String text) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        return hashAlgorithm("SHA-1", text);
    }

    public static String SHA256(String text) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        return hashAlgorithm("SHA-256", text);
    }

    private static String hashAlgorithm(String hash, String text) throws NoSuchAlgorithmException, UnsupportedEncodingException {
        byte[] bArr = new byte[40];
        MessageDigest md = MessageDigest.getInstance(hash);
        md.update(text.getBytes("iso-8859-1"), 0, text.length());
        byte[] sha1hash = md.digest();
        return convertToHex(sha1hash);
    }

    private static String convertToHex(byte[] data) {
        StringBuffer buf = new StringBuffer();
        for (int i = 0; i < data.length; i++) {
            int halfbyte = (data[i] >>> 4) & 15;
            int two_halfs = 0;
            while (true) {
                if (halfbyte >= 0 && halfbyte <= 9) {
                    buf.append((char) (halfbyte + 48));
                } else {
                    buf.append((char) ((halfbyte - 10) + 97));
                }
                halfbyte = data[i] & 15;
                int two_halfs2 = two_halfs + 1;
                if (two_halfs >= 1) {
                    break;
                }
                two_halfs = two_halfs2;
            }
        }
        return buf.toString();
    }

    public static Document buildDocument(String xml) {
        try {
            DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
            InputStream is = new ByteArrayInputStream(xml.getBytes("UTF-8"));
            DocumentBuilder documentBuilder = factory.newDocumentBuilder();
            Document document = documentBuilder.parse(is);
            return document;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "buildDocument exception: " + e.toString());
            return null;
        }
    }

    public static String getNodeTrimValue(NodeList nodeList) {
        Element element = (Element) nodeList.item(0);
        String nodeValue = "";
        if (element == null) {
            return null;
        }
        NodeList itemNodeList = element.getChildNodes();
        int length = itemNodeList.getLength();
        for (int i = 0; i < length; i++) {
            Node node = itemNodeList.item(i);
            if (node != null) {
                nodeValue = nodeValue + node.getNodeValue();
            }
        }
        if (nodeValue == null || nodeValue.equals("")) {
            return null;
        }
        return nodeValue.trim();
    }

    public static void deleteFileOrDirectory(File fileOrDirectory) {
        if (fileOrDirectory.isDirectory()) {
            File[] arr$ = fileOrDirectory.listFiles();
            for (File child : arr$) {
                deleteFileOrDirectory(child);
            }
        }
        TapjoyLog.i(TAG, "****************************************");
        TapjoyLog.i(TAG, "deleteFileOrDirectory: " + fileOrDirectory.getAbsolutePath());
        TapjoyLog.i(TAG, "****************************************");
        fileOrDirectory.delete();
    }

    public static Bitmap createBitmapFromView(View v) {
        Bitmap b = null;
        if (v == null || v.getLayoutParams().width <= 0 || v.getLayoutParams().height <= 0) {
            return null;
        }
        try {
            b = Bitmap.createBitmap(v.getLayoutParams().width, v.getLayoutParams().height, Bitmap.Config.ARGB_8888);
            Canvas c = new Canvas(b);
            v.layout(v.getLeft(), v.getTop(), v.getRight(), v.getBottom());
            v.draw(c);
            return b;
        } catch (Exception e) {
            TapjoyLog.i(TAG, "error creating bitmap: " + e.toString());
            return b;
        }
    }

    public static View scaleDisplayAd(View adView, int targetWidth) {
        int adWidth = adView.getLayoutParams().width;
        int adHeight = adView.getLayoutParams().height;
        TapjoyLog.i(TAG, "wxh: " + adWidth + "x" + adHeight);
        if (adWidth > targetWidth) {
            Double val = Double.valueOf(Double.valueOf(targetWidth).doubleValue() / Double.valueOf(adWidth).doubleValue());
            int scale = Double.valueOf(val.doubleValue() * 100.0d).intValue();
            ((WebView) adView).getSettings().setSupportZoom(true);
            ((WebView) adView).setPadding(0, 0, 0, 0);
            ((WebView) adView).setVerticalScrollBarEnabled(false);
            ((WebView) adView).setHorizontalScrollBarEnabled(false);
            ((WebView) adView).setInitialScale(scale);
            ViewGroup.LayoutParams layout = new ViewGroup.LayoutParams(targetWidth, (targetWidth * adHeight) / adWidth);
            adView.setLayoutParams(layout);
        }
        return adView;
    }

    public static void safePut(Map<String, String> map, String key, String value, boolean encode) {
        if (key != null && key.length() > 0 && value != null && value.length() > 0) {
            if (encode) {
                map.put(Uri.encode(key), Uri.encode(value));
            } else {
                map.put(key, value);
            }
        }
    }

    public static String convertURLParams(Map<String, String> source, boolean encode) {
        String result = "";
        for (Map.Entry<String, String> entry : source.entrySet()) {
            if (result.length() > 0) {
                result = result + "&";
            }
            if (encode) {
                result = result + Uri.encode(entry.getKey()) + "=" + Uri.encode(entry.getValue());
            } else {
                result = result + entry.getKey() + "=" + entry.getValue();
            }
        }
        return result;
    }

    public static Map<String, String> convertURLParams(String source, boolean decode) {
        String value;
        String value2;
        Map<String, String> result = new HashMap<>();
        int mode = 0;
        String word = "";
        String key = "";
        for (int index = 0; index < source.length() && index != -1; index++) {
            char c = source.charAt(index);
            if (mode == 0) {
                if (c == '=') {
                    mode = 1;
                    if (decode) {
                        key = Uri.decode(word);
                    } else {
                        key = word;
                    }
                    word = "";
                } else {
                    word = word + c;
                }
            } else if (mode == 1) {
                if (c == '&') {
                    mode = 0;
                    if (decode) {
                        value2 = Uri.decode(word);
                    } else {
                        value2 = word;
                    }
                    word = "";
                    result.put(key, value2);
                } else {
                    word = word + c;
                }
            }
        }
        if (mode == 1 && word.length() > 0) {
            if (decode) {
                value = Uri.decode(word);
            } else {
                value = word;
            }
            result.put(key, value);
        }
        return result;
    }

    public static void setMraidJsString(String js) {
        mraidJs = js;
    }

    public static String getMraidJsString() {
        return mraidJs;
    }
}
