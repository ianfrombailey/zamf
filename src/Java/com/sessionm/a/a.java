package com.sessionm.a;

import android.util.Log;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.NoSuchElementException;
import java.util.StringTokenizer;
import org.apache.http.cookie.Cookie;
import org.apache.http.impl.cookie.BasicClientCookie;

public class a {
    static Map<String, a$a> a;

    public static List<Cookie> parse(String str) {
        ArrayList arrayList = new ArrayList();
        Cookie cookieA = a(str);
        ((BasicClientCookie) cookieA).setVersion(0);
        arrayList.add(cookieA);
        return arrayList;
    }

    private static Cookie a(String str) {
        String strTrim;
        String strTrim2;
        StringTokenizer stringTokenizer = new StringTokenizer(str, ";");
        try {
            String strNextToken = stringTokenizer.nextToken();
            int iIndexOf = strNextToken.indexOf(61);
            if (iIndexOf != -1) {
                BasicClientCookie basicClientCookie = new BasicClientCookie(strNextToken.substring(0, iIndexOf).trim(), b(strNextToken.substring(iIndexOf + 1).trim()));
                while (stringTokenizer.hasMoreTokens()) {
                    String strNextToken2 = stringTokenizer.nextToken();
                    int iIndexOf2 = strNextToken2.indexOf(61);
                    if (iIndexOf2 != -1) {
                        strTrim = strNextToken2.substring(0, iIndexOf2).trim();
                        strTrim2 = strNextToken2.substring(iIndexOf2 + 1).trim();
                    } else {
                        strTrim = strNextToken2.trim();
                        strTrim2 = null;
                    }
                    a(basicClientCookie, strTrim, strTrim2);
                }
                return basicClientCookie;
            }
            throw new IllegalArgumentException("Invalid cookie name-value pair");
        } catch (NoSuchElementException e) {
            throw new IllegalArgumentException("Empty cookie header string");
        }
    }

    private static String b(String str) {
        if (str != null && str.length() > 0 && str.charAt(0) == '\"' && str.charAt(str.length() - 1) == '\"') {
            return str.substring(1, str.length() - 1);
        }
        return str;
    }

    private static void a(BasicClientCookie basicClientCookie, String str, String str2) {
        String strB = b(str2);
        a$a aVar = a.get(str.toLowerCase());
        if (aVar != null) {
            aVar.b(basicClientCookie, str, strB);
        } else if (Log.isLoggable("SessionM", 3)) {
            Log.d("SessionM", "Illegal cookie attribute " + str);
        }
    }

    static {
        a = null;
        a = new HashMap();
        a.put("comment", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                if (basicClientCookie.getComment() == null) {
                    basicClientCookie.setComment(str2);
                }
            }
        });
        a.put("domain", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                if (basicClientCookie.getDomain() == null) {
                    basicClientCookie.setDomain(str2);
                }
            }
        });
        a.put("path", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                if (basicClientCookie.getPath() == null) {
                    basicClientCookie.setPath(str2);
                }
            }
        });
        a.put("secure", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                basicClientCookie.setSecure(true);
            }
        });
        a.put("version", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                try {
                    basicClientCookie.setVersion(Integer.parseInt(str2));
                } catch (NumberFormatException e) {
                    throw new IllegalArgumentException("Illegal cookie version attribute");
                }
            }
        });
        a.put("expires", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
                if (basicClientCookie.getExpiryDate() == null) {
                    basicClientCookie.setExpiryDate(new Date(str2));
                }
            }
        });
        a.put("max-age", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
            }
        });
        a.put("visitor", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
            }
        });
        a.put("httponly", new a$a() {
            @Override
            public void b(BasicClientCookie basicClientCookie, String str, String str2) {
            }
        });
    }
}
