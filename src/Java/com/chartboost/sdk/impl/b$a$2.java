package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.b.a.a;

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
class b$a$2 implements android.view.View.OnClickListener {
    final com.chartboost.sdk.impl.b.a a;

    b$a$2(com.chartboost.sdk.impl.b.a a) {
        this.a = a;
    }

    @Override
    public void onClick(View v) {
        if (a(this.a).b != null) {
            a(this.a).b.a(null, null);
        }
    }
}
