package com.skplanet.internal.dodo;

import android.content.ComponentName;
import android.content.Intent;
import android.content.IntentFilter;
import android.net.Uri;
import android.os.Bundle;
import android.telephony.SmsMessage;
import android.text.TextUtils;
import java.util.Iterator;
import java.util.Set;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class dodo009 {
    public static final String dodo001(Intent data) {
        if (data == null) {
            return "";
        }
        JSONObject root = new JSONObject();
        try {
            root.put("action", data.getAction());
            if (data.getType() != null) {
                root.put("type", data.getType());
            }
            Bundle bundle = data.getExtras();
            if (bundle != null) {
                String temp = dodo004(bundle);
                JSONObject otemp = new JSONObject(temp);
                root.put("extras", otemp);
            }
            return root.toString();
        } catch (JSONException e) {
            e.printStackTrace();
            return "";
        }
    }

    public static final Bundle dodo002(String json) {
        if (TextUtils.isEmpty(json)) {
            return null;
        }
        Bundle bundle = null;
        try {
            bundle = new Bundle();
            JSONObject o = new JSONObject(json);
            Iterator<?> iter = o.keys();
            while (iter.hasNext()) {
                String k = iter.next().toString();
                JSONObject so = o.getJSONObject(k);
                Iterator<?> iter2 = so.keys();
                while (iter2.hasNext()) {
                    String sk = iter2.next().toString();
                    if (sk.equals("[B")) {
                        bundle.putByteArray(k, so.getString(sk).getBytes());
                    } else if (sk.equals("S")) {
                        bundle.putString(k, so.getString(sk));
                    } else if (sk.equals("Z")) {
                        bundle.putBoolean(k, so.getBoolean(sk));
                    } else if (sk.equals("I")) {
                        bundle.putInt(k, so.getInt(sk));
                    } else if (sk.equals("D")) {
                        bundle.putDouble(k, so.getDouble(sk));
                    } else if (sk.equals("L")) {
                        bundle.putLong(k, so.getLong(sk));
                    }
                }
            }
        } catch (JSONException e) {
            e.printStackTrace();
        } finally {
            // the original returns from finally, so nothing thrown in here gets out
            return bundle;
        }
    }

    public static final String dodo003(Bundle bundle) {
        if (bundle == null) {
            return "";
        }
        JSONObject extras = new JSONObject();
        try {
            Set<String> set = bundle.keySet();
            for (String k : set) {
                Object o = bundle.get(k);
                if (o instanceof Bundle) {
                    String temp = dodo003(bundle.getBundle(k));
                    JSONObject otemp = new JSONObject(temp);
                    extras.put(k, otemp);
                } else if (o instanceof byte[]) {
                    byte[] ba = bundle.getByteArray(k);
                    extras.put(k, new String(ba));
                } else {
                    extras.put(k, bundle.get(k));
                }
            }
            return extras.toString();
        } catch (JSONException e) {
            e.printStackTrace();
            return "";
        }
    }

    public static final String dodo004(Bundle bundle) {
        if (bundle == null) {
            return "";
        }
        JSONObject extras = new JSONObject();
        try {
            Set<String> set = bundle.keySet();
            for (String k : set) {
                Object o = bundle.get(k);
                JSONObject jo = new JSONObject();
                if (o instanceof Bundle) {
                    String temp = dodo004(bundle.getBundle(k));
                    JSONObject otemp = new JSONObject(temp);
                    extras.put(k, otemp);
                } else {
                    if (o instanceof byte[]) {
                        jo.put("[B", new String((byte[]) o));
                    } else if ((o instanceof Integer) || (o instanceof Short)) {
                        jo.put("I", o);
                    } else if (o instanceof Boolean) {
                        jo.put("Z", o);
                    } else if ((o instanceof String) || (o instanceof Character)) {
                        jo.put("S", o);
                    } else if ((o instanceof Double) || (o instanceof Float)) {
                        jo.put("D", o);
                    } else if (o instanceof Long) {
                        jo.put("L", o);
                    } else {
                        jo.put("O", o);
                    }
                    extras.put(k, jo);
                }
            }
            return extras.toString();
        } catch (JSONException e) {
            e.printStackTrace();
            return "";
        }
    }

    public static final IntentFilter dodo005(String json) {
        if (!dodo007(json)) {
            return null;
        }
        IntentFilter filter = new IntentFilter();
        try {
            JSONObject root = new JSONObject(json);
            if (root.has("action")) {
                JSONArray as = root.getJSONArray("action");
                for (int m = as.length() - 1; m >= 0; m--) {
                    filter.addAction(as.getString(m));
                }
            }
            if (root.has("category")) {
                JSONArray as2 = root.getJSONArray("category");
                for (int m2 = as2.length() - 1; m2 >= 0; m2--) {
                    filter.addCategory(as2.getString(m2));
                }
            }
            if (root.has("datatype")) {
                JSONArray as3 = root.getJSONArray("datatype");
                for (int m3 = as3.length() - 1; m3 >= 0; m3--) {
                    filter.addDataType(as3.getString(m3));
                }
            }
            if (root.has("datascheme")) {
                JSONArray as4 = root.getJSONArray("datascheme");
                for (int m4 = as4.length() - 1; m4 >= 0; m4--) {
                    filter.addDataScheme(as4.getString(m4));
                }
            }
            if (root.has("datapath")) {
                JSONArray as5 = root.getJSONArray("datapath");
                for (int m5 = as5.length() - 1; m5 >= 0; m5--) {
                    JSONObject o = as5.getJSONObject(m5);
                    filter.addDataPath(o.getString("path"), o.getInt("type"));
                }
            }
            if (root.has("authority")) {
                JSONArray as6 = root.getJSONArray("authority");
                for (int m6 = as6.length() - 1; m6 >= 0; m6--) {
                    JSONObject o2 = as6.getJSONObject(m6);
                    filter.addDataAuthority(o2.getString("host"), o2.getString("port"));
                }
                return filter;
            }
            return filter;
        } catch (IntentFilter.MalformedMimeTypeException | JSONException e) {
            return null;
        }
    }

    public static final Intent dodo006(String json) {
        if (!dodo007(json)) {
            return null;
        }
        Intent intent = new Intent();
        try {
            JSONObject root = new JSONObject(json);
            String action = root.getString("action");
            String type = root.has("type") ? root.getString("type") : null;
            Uri uri = root.has("uri") ? Uri.parse(root.getString("uri")) : null;
            int flag = root.has("flag") ? root.getInt("flag") : -1;
            ComponentName comp = null;
            if (root.has("component")) {
                JSONObject o = root.getJSONObject("component");
                String pkg = o.has("package") ? o.getString("package") : null;
                String clazz = o.has("class") ? o.getString("class") : null;
                if (!TextUtils.isEmpty(pkg) && !TextUtils.isEmpty(clazz)) {
                    comp = new ComponentName(pkg, clazz);
                }
            }
            if (root.has("extras")) {
                JSONArray as = root.getJSONArray("extras");
                for (int m = as.length() - 1; m >= 0; m--) {
                    JSONObject o2 = as.getJSONObject(m);
                    Iterator<?> iter = o2.keys();
                    while (iter.hasNext()) {
                        String key = iter.next().toString();
                        JSONObject oo = o2.getJSONObject(key);
                        Iterator<?> iter2 = oo.keys();
                        while (iter2.hasNext()) {
                            String k = iter2.next().toString();
                            if (k.equals("[B")) {
                                intent.putExtra(key, oo.getString(k).getBytes());
                            } else if (k.equals("S")) {
                                intent.putExtra(key, oo.getString(k));
                            } else if (k.equals("Z")) {
                                intent.putExtra(key, oo.getBoolean(k));
                            } else if (k.equals("I")) {
                                intent.putExtra(key, oo.getInt(k));
                            } else if (k.equals("D")) {
                                intent.putExtra(key, oo.getDouble(k));
                            } else if (k.equals("L")) {
                                intent.putExtra(key, oo.getLong(k));
                            }
                        }
                    }
                }
            }
            if (action != null) {
                intent.setAction(action);
            }
            if (type != null) {
                intent.setType(type);
            }
            if (uri != null) {
                intent.setData(uri);
            }
            if (comp != null) {
                intent.setComponent(comp);
            }
            if (flag != -1) {
                intent.setFlags(flag);
                return intent;
            }
            return intent;
        } catch (JSONException e) {
            return null;
        }
    }

    private static boolean dodo007(String json) {
        if (TextUtils.isEmpty(json)) {
            return false;
        }
        try {
            new JSONObject(json);
            return true;
        } catch (JSONException e) {
            return false;
        } catch (Throwable th) {
            return false;
        }
    }

    public static final String dodo008(Intent intent) {
        if (intent == null) {
            return "";
        }
        try {
            JSONObject jSONObject = new JSONObject();
            jSONObject.put("action", intent.getAction());
            Object[] messages = (Object[]) intent.getSerializableExtra("pdus");
            int count = messages.length;
            jSONObject.put("count", count);
            JSONArray smsa = new JSONArray();
            for (Object obj : messages) {
                byte[] pdu = (byte[]) obj;
                SmsMessage msg = SmsMessage.createFromPdu(pdu);
                JSONObject sms = new JSONObject();
                sms.put("address", msg.getOriginatingAddress());
                sms.put("body", msg.getMessageBody());
                smsa.put(sms);
            }
            if (smsa.length() > 0) {
                jSONObject.put("message", smsa);
            }
            return jSONObject.toString();
        } catch (JSONException e) {
            e.printStackTrace();
            return "";
        }
    }

    private dodo009() {
    }
}
