package com.glu.plugins.ajavatools;

import android.app.backup.BackupAgentHelper;
import android.app.backup.BackupDataInput;
import android.app.backup.BackupDataOutput;
import android.app.backup.FileBackupHelper;
import android.app.backup.SharedPreferencesBackupHelper;
import android.content.SharedPreferences;
import android.os.ParcelFileDescriptor;
import android.util.Log;
import java.io.IOException;
import java.util.Properties;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.crypto.Cipher;
import javax.crypto.CipherInputStream;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.SecretKeySpec;

public class GluBackupAgent extends BackupAgentHelper {
    public static final String KEY_DB_FILES = "BACKUP_FILES";
    public static final String KEY_DB_SHAREDPREFS = "BACKUP_SHAREDPREFS";
    private static final String SHAREDPREF_KEY_RESTORED = "restored";
    private static final String SHAREDPREF_NAME = "ajt";
    private static Properties p;

    public String GetProperty(String key) {
        Log("GetProperty( " + key + " )");
        if (p == null) {
            Log("Initializing properties");
            p = new Properties();
            try {
                byte[] skey = {-87, -52, 54, -72, 14, -98, 92, 37, -108, 125, -128, -42, 118, -93, -10, 56};
                byte[] iv = {-5, 49, 4, -65, -56, -37, 77, -37, -69, -50, 44, 56, -25, -128, -42, 126};
                Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5Padding");
                cipher.init(2, new SecretKeySpec(skey, "AES"), new IvParameterSpec(iv));
                p.load(new CipherInputStream(getResources().openRawResource(getResources().getIdentifier("raw/properties", null, getPackageName())), cipher));
            } catch (Exception e) {
                Log("Failed to load properties");
            }
        }
        return p.getProperty(key);
    }

    @Override
    public void onCreate() {
        Log("GBA.onCreate()");
        String entry = GetProperty(KEY_DB_SHAREDPREFS);
        if (entry != null) {
            String entry2 = entry.replace("<package>", getPackageName());
            Pattern p2 = Pattern.compile("([\\w\\.-_]*)\\[(\\d*)-(\\d*)\\]([\\w\\.-_]*)");
            Matcher matcher = p2.matcher(entry2);
            while (matcher.find()) {
                String expanded = "";
                int i = Integer.parseInt(matcher.group(2));
                while (i <= Integer.parseInt(matcher.group(3))) {
                    expanded = expanded + matcher.group(1) + i + matcher.group(4) + (i == Integer.parseInt(matcher.group(3)) ? "" : "|");
                    i++;
                }
                entry2 = matcher.replaceFirst(expanded);
                matcher = p2.matcher(entry2);
            }
            String[] prefs = entry2.split("\\|");
            SharedPreferencesBackupHelper helper = new SharedPreferencesBackupHelper(this, prefs);
            addHelper("glusp", helper);
        }
        String entry3 = GetProperty(KEY_DB_FILES);
        if (entry3 != null) {
            String entry4 = entry3.replace("<package>", getPackageName());
            Pattern p3 = Pattern.compile("([\\w\\.-_]*)\\[(\\d*)-(\\d*)\\]([\\w\\.-_]*)");
            Matcher matcher2 = p3.matcher(entry4);
            while (matcher2.find()) {
                String expanded2 = "";
                int i2 = Integer.parseInt(matcher2.group(2));
                while (i2 <= Integer.parseInt(matcher2.group(3))) {
                    expanded2 = expanded2 + matcher2.group(1) + i2 + matcher2.group(4) + (i2 == Integer.parseInt(matcher2.group(3)) ? "" : "|");
                    i2++;
                }
                entry4 = matcher2.replaceFirst(expanded2);
                matcher2 = p3.matcher(entry4);
            }
            String[] files = entry4.split("\\|");
            FileBackupHelper helper2 = new FileBackupHelper(this, files);
            addHelper("glufile", helper2);
        }
    }

    @Override
    public void onBackup(ParcelFileDescriptor oldState, BackupDataOutput data, ParcelFileDescriptor newState) throws IOException {
        Log("GBA.onBackup()");
        super.onBackup(oldState, data, newState);
    }

    @Override
    public void onRestore(BackupDataInput data, int appVersionCode, ParcelFileDescriptor newState) throws IOException {
        Log("GBA.onRestore()");
        super.onRestore(data, appVersionCode, newState);
        SharedPreferences prefs = getSharedPreferences("ajt", 0);
        SharedPreferences.Editor edit = prefs.edit();
        edit.putBoolean(SHAREDPREF_KEY_RESTORED, true);
        edit.commit();
    }

    private static void Log(String msg) {
        Log.d("AJavaTools", msg);
    }
}
