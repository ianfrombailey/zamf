package com.google.android.gms.internal;

import android.content.Intent;
import android.net.Uri;

public class r {
    private static final Uri aT = Uri.parse("http://plus.google.com/");
    private static final Uri aU = aT.buildUpon().appendPath("circles").appendPath("find").build();

    public static Intent e(String str) {
        Uri uriFromParts = Uri.fromParts("package", str, null);
        Intent intent = new Intent("android.settings.APPLICATION_DETAILS_SETTINGS");
        intent.setData(uriFromParts);
        return intent;
    }

    private static Uri f(String str) {
        return Uri.parse("market://details").buildUpon().appendQueryParameter("id", str).build();
    }

    public static Intent g(String str) {
        Intent intent = new Intent("android.intent.action.VIEW");
        intent.setData(f(str));
        intent.setPackage("com.android.vending");
        intent.addFlags(524288);
        return intent;
    }

    public static Intent h(String str) {
        Uri uri = Uri.parse("bazaar://search?q=pname:" + str);
        Intent intent = new Intent("android.intent.action.VIEW");
        intent.setData(uri);
        intent.setFlags(524288);
        return intent;
    }
}
