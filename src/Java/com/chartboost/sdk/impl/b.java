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

public class b extends com.chartboost.sdk.b {
    public com.chartboost.sdk.Libraries.a$a h;
    public com.chartboost.sdk.Libraries.a$a i;
    public com.chartboost.sdk.Libraries.a$a j;
    public com.chartboost.sdk.Libraries.a$a k;
    public com.chartboost.sdk.Libraries.a$a l;

    static void a(b bVar, com.chartboost.sdk.Libraries.a$a c0000a) {
        bVar.a(c0000a);
    }

    static JSONObject a(b bVar) {
        return bVar.f;
    }

    // static with an explicit outer field g (renamed this$0): proguard left a static accessor in this class
    public static class a extends com.chartboost.sdk.b$b {
        public ImageView c;
        public ImageView d;
        public Button e;
        public t f;
        final com.chartboost.sdk.impl.b g;

        static b a(a aVar) {
            return aVar.g;
        }

        private a(com.chartboost.sdk.impl.b bVar, Context context) {
            super(bVar, context);
            this.g = bVar;
            setBackgroundColor(0);
            setLayoutParams(new RelativeLayout.LayoutParams(-1, -1));
            this.f = new t(context);
            this.d = new ImageView(context);
            this.e = new Button(context);
            this.c = new ImageView(context);
            this.e.setOnClickListener(new b$a$1(this));
            this.d.setClickable(true);
            this.d.setOnClickListener(new b$a$2(this));
            this.f.a(this.c);
            this.f.a(this.d);
            this.f.a(this.e);
            addView(this.f, new RelativeLayout.LayoutParams(-1, -1));
        }

        a(com.chartboost.sdk.impl.b bVar, Context context, a aVar) {
            this(bVar, context);
        }

        @Override
        protected void a(int i, int i2) {
            boolean zIsPortrait = Chartboost.sharedChartboost().orientation().isPortrait();
            com.chartboost.sdk.Libraries.a$a c0000a = zIsPortrait ? a.this.g.h : a.this.g.i;
            com.chartboost.sdk.Libraries.a$a c0000a2 = zIsPortrait ? a.this.g.j : a.this.g.k;
            RelativeLayout.LayoutParams layoutParams = new RelativeLayout.LayoutParams(-2, -2);
            RelativeLayout.LayoutParams layoutParams2 = new RelativeLayout.LayoutParams(-2, -2);
            RelativeLayout.LayoutParams layoutParams3 = new RelativeLayout.LayoutParams(-2, -2);
            float fMax = zIsPortrait ? Math.max(320.0f / i, 480.0f / i2) : Math.max(320.0f / i2, 480.0f / i);
            layoutParams.width = (int) (c0000a2.c() / fMax);
            layoutParams.height = (int) (c0000a2.d() / fMax);
            Point pointA = a(zIsPortrait ? "frame-portrait" : "frame-landscape");
            layoutParams.leftMargin = Math.round(((i - layoutParams.width) / 2.0f) + (pointA.x / fMax));
            layoutParams.topMargin = Math.round((pointA.y / fMax) + ((i2 - layoutParams.height) / 2.0f));
            this.d.setId(100);
            layoutParams2.width = (int) (c0000a.c() / fMax);
            layoutParams2.height = (int) (c0000a.d() / fMax);
            Point pointA2 = a(zIsPortrait ? "ad-portrait" : "ad-landscape");
            layoutParams2.leftMargin = Math.round(((i - layoutParams2.width) / 2.0f) + (pointA2.x / fMax));
            layoutParams2.topMargin = Math.round((pointA2.y / fMax) + ((i2 - layoutParams2.height) / 2.0f));
            layoutParams3.width = (int) (a.this.g.l.c() / fMax);
            layoutParams3.height = (int) (a.this.g.l.d() / fMax);
            Point pointA3 = a("close");
            layoutParams3.leftMargin = layoutParams2.leftMargin + layoutParams2.width + Math.round((pointA3.x / fMax) - com.chartboost.sdk.Libraries.d.b(10, getContext()));
            layoutParams3.topMargin = Math.round((pointA3.y / fMax) - com.chartboost.sdk.Libraries.d.b(10, getContext())) + (layoutParams2.topMargin - layoutParams3.height);
            this.c.setLayoutParams(layoutParams);
            this.d.setLayoutParams(layoutParams2);
            this.e.setLayoutParams(layoutParams3);
            BitmapDrawable bitmapDrawable = new BitmapDrawable(c0000a2.b());
            this.c.setScaleType(ImageView.ScaleType.FIT_CENTER);
            this.c.setImageDrawable(bitmapDrawable);
            BitmapDrawable bitmapDrawable2 = new BitmapDrawable(c0000a.b());
            this.d.setScaleType(ImageView.ScaleType.FIT_CENTER);
            this.d.setImageDrawable(bitmapDrawable2);
            this.e.setBackgroundDrawable(new BitmapDrawable(a.this.g.l.b()));
        }

        @Override
        public void b() {
            super.b();
            this.d = null;
            this.c = null;
            this.e = null;
        }

        private Point a(String str) {
            JSONObject jSONObjectOptJSONObject;
            JSONObject jSONObjectOptJSONObject2 = com.chartboost.sdk.impl.b.a(a.this.g).optJSONObject(str);
            return (jSONObjectOptJSONObject2 == null || (jSONObjectOptJSONObject = jSONObjectOptJSONObject2.optJSONObject("offset")) == null) ? new Point(0, 0) : new Point(jSONObjectOptJSONObject.optInt("x", 0), jSONObjectOptJSONObject.optInt("y", 0));
        }
    }

    public b(com.chartboost.sdk.impl.a aVar) {
        super(aVar);
        this.e = 5;
        this.j = null;
        this.k = null;
        this.h = null;
        this.i = null;
        this.l = null;
    }

    @Override
    protected com.chartboost.sdk.b$b a(Context context) {
        return new a(this, context, null);
    }

    @Override
    public void a(JSONObject jSONObject) {
        super.a(jSONObject);
        com.chartboost.sdk.Libraries.e.b bVar = new b$1(this);
        com.chartboost.sdk.Libraries.e.b bVar2 = new b$2(this);
        com.chartboost.sdk.Libraries.e.b bVar3 = new b$3(this);
        com.chartboost.sdk.Libraries.e.b bVar4 = new b$4(this);
        com.chartboost.sdk.Libraries.e.b bVar5 = new b$5(this);
        a("ad-landscape", bVar, true);
        a("ad-portrait", bVar2, true);
        a("frame-landscape", bVar3);
        a("frame-portrait", bVar4);
        a("close", bVar5);
    }

    @Override
    public void c() {
        super.c();
        if (this.i != null) {
            this.i.a();
            this.i = null;
        }
        if (this.h != null) {
            this.h.a();
            this.h = null;
        }
        this.k = null;
        this.j = null;
        this.l = null;
    }
}
