package com.sessionm.unity;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Build;
import android.os.Bundle;
import java.util.Iterator;
import java.util.Map;

public class BaseProxyActivity extends Activity {
    @Override
    protected void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        try {
            Intent intent = new Intent(this, Class.forName(new String[]{"com.sessionm.unity.BaseActivity", "com.sessionm.unity.BaseNativeActivity"}[Build.VERSION.SDK_INT < 9 ? (char) 0 : (char) 1]));
            intent.addFlags(65536);
            Bundle extras = getIntent().getExtras();
            if (extras != null) {
                intent.putExtras(extras);
            }
            startActivity(intent);
        } catch (ClassNotFoundException e) {
        } finally {
            finish();
        }
    }

    protected static void copyPlayerPrefs(Context context, String[] strArr) {
        if (context.getSharedPreferences(context.getPackageName(), 0).getAll().isEmpty()) {
            SharedPreferences.Editor editorEdit = context.getSharedPreferences(context.getPackageName(), 0).edit();
            for (String str : strArr) {
                if (!context.getSharedPreferences(str, 0).getAll().isEmpty()) {
                    Map<String, ?> all = context.getSharedPreferences(str, 0).getAll();
                    Iterator<Map.Entry<String, ?>> it = (Iterator) all.entrySet().iterator();
                    while (it.hasNext()) {
                        Map.Entry entry = (Map.Entry) ((Iterator) all).next();
                        Object value = entry.getValue();
                        if (value.getClass() == Integer.class) {
                            editorEdit.putInt((String) entry.getKey(), ((Integer) value).intValue());
                        } else if (value.getClass() == Float.class) {
                            editorEdit.putFloat((String) entry.getKey(), ((Float) value).floatValue());
                        } else if (value.getClass() == String.class) {
                            editorEdit.putString((String) entry.getKey(), (String) value);
                        }
                    }
                    editorEdit.commit();
                }
            }
        }
    }
}
