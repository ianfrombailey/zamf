package com.chartboost.sdk.impl;

import android.content.Context;
import android.graphics.Point;
import android.graphics.drawable.BitmapDrawable;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import org.json.JSONObject;

// anonymous class of b, written out because proguard renamed its fields.
class b$1 implements com.chartboost.sdk.Libraries.e.b {
    final b a;

    b$1(b a) {
        this.a = a;
    }

    @Override
    public void a(com.chartboost.sdk.Libraries.a$a c0000a, Bundle bundle) {
        this.a.i = c0000a;
        com.chartboost.sdk.impl.b.a(this.a, c0000a);
    }
}
