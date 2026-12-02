package com.sessionm.a.a;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;

public final class e {
    private static final Comparator<String> aQ = new Comparator<String>() {

        public int compare(String str, String str2) {
            if (str == str2) {
                return 0;
            }
            if (str == null) {
                return -1;
            }
            if (str2 == null) {
                return 1;
            }
            return String.CASE_INSENSITIVE_ORDER.compare(str, str2);
        }
    };
    private final List<String> aR;
    private String aS;
    private int aT;
    private int responseCode;
    private String responseMessage;

    public e() {
        this.aR = new ArrayList(20);
        this.aT = 1;
        this.responseCode = -1;
    }

    public e(e eVar) {
        this.aR = new ArrayList(20);
        this.aT = 1;
        this.responseCode = -1;
        this.aR.addAll(eVar.aR);
        this.aS = eVar.aS;
        this.aT = eVar.aT;
        this.responseCode = eVar.responseCode;
        this.responseMessage = eVar.responseMessage;
    }

    public void q(String str) {
        String strTrim = str.trim();
        this.aS = strTrim;
        if (strTrim != null && strTrim.startsWith("HTTP/")) {
            String strTrim2 = strTrim.trim();
            int iIndexOf = strTrim2.indexOf(" ") + 1;
            if (iIndexOf != 0) {
                if (strTrim2.charAt(iIndexOf - 2) != '1') {
                    this.aT = 0;
                }
                int length = iIndexOf + 3;
                if (length > strTrim2.length()) {
                    length = strTrim2.length();
                }
                this.responseCode = Integer.parseInt(strTrim2.substring(iIndexOf, length));
                if (length + 1 <= strTrim2.length()) {
                    this.responseMessage = strTrim2.substring(length + 1);
                }
            }
        }
    }

    public String G() {
        return this.aS;
    }

    public int H() {
        if (this.aT != -1) {
            return this.aT;
        }
        return 1;
    }

    public int getResponseCode() {
        return this.responseCode;
    }

    public String getResponseMessage() {
        return this.responseMessage;
    }

    public void r(String str) {
        int iIndexOf = str.indexOf(":");
        if (iIndexOf == -1) {
            c("", str);
        } else {
            c(str.substring(0, iIndexOf), str.substring(iIndexOf + 1));
        }
    }

    public void c(String str, String str2) {
        if (str == null) {
            throw new IllegalArgumentException("fieldName == null");
        }
        if (str2 != null) {
            this.aR.add(str);
            this.aR.add(str2.trim());
        }
    }

    public void s(String str) {
        int i = 0;
        while (true) {
            int i2 = i;
            if (i2 < this.aR.size()) {
                if (str.equalsIgnoreCase(this.aR.get(i2))) {
                    this.aR.remove(i2);
                    this.aR.remove(i2);
                }
                i = i2 + 2;
            } else {
                return;
            }
        }
    }

    public void a(String str, List<String> list) {
        Iterator<String> it = list.iterator();
        while (it.hasNext()) {
            c(str, it.next());
        }
    }

    public void set(String str, String str2) {
        s(str);
        c(str, str2);
    }

    public int length() {
        return this.aR.size() / 2;
    }

    public String c(int i) {
        int i2 = i * 2;
        if (i2 < 0 || i2 >= this.aR.size()) {
            return null;
        }
        return this.aR.get(i2);
    }

    public String getValue(int i) {
        int i2 = (i * 2) + 1;
        if (i2 < 0 || i2 >= this.aR.size()) {
            return null;
        }
        return this.aR.get(i2);
    }

    public String get(String str) {
        for (int size = this.aR.size() - 2; size >= 0; size -= 2) {
            if (str.equalsIgnoreCase(this.aR.get(size))) {
                return this.aR.get(size + 1);
            }
        }
        return null;
    }

    public e a(Set<String> set) {
        e eVar = new e();
        int i = 0;
        while (true) {
            int i2 = i;
            if (i2 < this.aR.size()) {
                String str = this.aR.get(i2);
                if (set.contains(str)) {
                    eVar.c(str, this.aR.get(i2 + 1));
                }
                i = i2 + 2;
            } else {
                return eVar;
            }
        }
    }

    public String I() {
        StringBuilder sb = new StringBuilder(256);
        sb.append(this.aS).append("\r\n");
        int i = 0;
        while (true) {
            int i2 = i;
            if (i2 < this.aR.size()) {
                sb.append(this.aR.get(i2)).append(": ").append(this.aR.get(i2 + 1)).append("\r\n");
                i = i2 + 2;
            } else {
                sb.append("\r\n");
                return sb.toString();
            }
        }
    }

    public Map<String, List<String>> J() {
        TreeMap treeMap = new TreeMap(aQ);
        int i = 0;
        while (true) {
            int i2 = i;
            if (i2 >= this.aR.size()) {
                break;
            }
            String str = this.aR.get(i2);
            String str2 = this.aR.get(i2 + 1);
            ArrayList arrayList = new ArrayList();
            List list = (List) treeMap.get(str);
            if (list != null) {
                arrayList.addAll(list);
            }
            arrayList.add(str2);
            treeMap.put(str, Collections.unmodifiableList(arrayList));
            i = i2 + 2;
        }
        if (this.aS != null) {
            treeMap.put(null, Collections.unmodifiableList(Collections.singletonList(this.aS)));
        }
        return Collections.unmodifiableMap(treeMap);
    }

    public static e a(Map<String, List<String>> map) {
        e eVar = new e();
        for (Map.Entry<String, List<String>> entry : map.entrySet()) {
            String key = entry.getKey();
            List<String> value = entry.getValue();
            if (key != null) {
                eVar.a(key, value);
            } else if (!value.isEmpty()) {
                eVar.q(value.get(value.size() - 1));
            }
        }
        return eVar;
    }
}
