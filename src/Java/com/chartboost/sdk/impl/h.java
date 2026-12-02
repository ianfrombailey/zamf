package com.chartboost.sdk.impl;

import android.content.Context;
import android.graphics.Shader;
import android.graphics.drawable.BitmapDrawable;
import android.os.Bundle;
import android.util.SparseArray;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AbsListView;
import android.widget.ArrayAdapter;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.RelativeLayout;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

public class h extends com.chartboost.sdk.b {
    private static int h = 50;
    private static int i = 50;
    private static int j = 30;
    private List<JSONObject> k;
    private com.chartboost.sdk.Libraries.a$a l;
    private com.chartboost.sdk.Libraries.a$a m;
    private com.chartboost.sdk.Libraries.a$a n;
    private SparseArray<com.chartboost.sdk.Libraries.a$a> o;

    public interface b {
        int a();

        void a(JSONObject jSONObject, int i);
    }

    static void a(h hVar, com.chartboost.sdk.Libraries.a$a c0000a) {
        hVar.a(c0000a);
    }

    static int f() {
        return h;
    }

    static int h() {
        return i;
    }

    static int g() {
        return j;
    }

    static List a(h hVar) {
        return hVar.k;
    }

    static void b(h hVar, com.chartboost.sdk.Libraries.a$a c0000a) {
        hVar.l = c0000a;
    }

    static com.chartboost.sdk.Libraries.a$a d(h hVar) {
        return hVar.l;
    }

    static com.chartboost.sdk.Libraries.a$a c(h hVar) {
        return hVar.m;
    }

    static void c(h hVar, com.chartboost.sdk.Libraries.a$a c0000a) {
        hVar.m = c0000a;
    }

    static com.chartboost.sdk.Libraries.a$a b(h hVar) {
        return hVar.n;
    }

    static void d(h hVar, com.chartboost.sdk.Libraries.a$a c0000a) {
        hVar.n = c0000a;
    }

    static SparseArray e(h hVar) {
        return hVar.o;
    }

    // static with an explicit outer field: proguard renamed this$0 to c and left static accessors in the class,
    // which java 8 source can't declare in an inner class
    public static class a extends com.chartboost.sdk.b$b {
        final h c;
        private static int[] k;
        private ImageView d;
        private ImageView e;
        private FrameLayout f;
        private q g;
        private t h;
        private t i;
        private h$a$a j;

        static void a(a aVar, boolean z) {
            aVar.a = z;
        }

        static h b(a aVar) {
            return aVar.c;
        }

        static int[] c() {
            int[] iArr = k;
            if (iArr == null) {
                iArr = new int[CBOrientation.Difference.values().length];
                try {
                    iArr[CBOrientation.Difference.ANGLE_0.ordinal()] = 1;
                } catch (NoSuchFieldError e) {
                }
                try {
                    iArr[CBOrientation.Difference.ANGLE_180.ordinal()] = 3;
                } catch (NoSuchFieldError e2) {
                }
                try {
                    iArr[CBOrientation.Difference.ANGLE_270.ordinal()] = 4;
                } catch (NoSuchFieldError e3) {
                }
                try {
                    iArr[CBOrientation.Difference.ANGLE_90.ordinal()] = 2;
                } catch (NoSuchFieldError e4) {
                }
                k = iArr;
            }
            return iArr;
        }

        static q a(a aVar) {
            return aVar.g;
        }

        private a(h hVar, Context context) {
            super(hVar, context);
            this.c = hVar;
            setBackgroundColor(-1842205);
            this.f = new FrameLayout(context);
            this.e = new ImageView(context);
            this.d = new ImageView(context);
            this.g = new q(context, Chartboost.sharedChartboost().getForcedOrientationDifference().isOdd() ? 0 : 1);
            this.g.b().setBackgroundColor(-1842205);
            this.f.setFocusable(false);
            this.e.setFocusable(false);
            this.d.setFocusable(false);
            this.d.setClickable(true);
            this.h = new t(context, this.d);
            this.i = new t(context, this.f);
            addView(this.i);
            this.f.addView(this.e);
            addView(this.h);
            a(this.e);
            a(this.f);
            a(this.d);
            a(this.i);
            a(this.h);
            this.d.setOnClickListener(new h$a$1(this));
            this.j = new h$a$a(this, context);
        }

        a(h hVar, Context context, a aVar) {
            this(hVar, context);
        }

        private void a(View view) {
            int i = 200;
            if (200 == getId()) {
                i = 201;
            }
            int i2 = i;
            View viewFindViewById = findViewById(i);
            while (viewFindViewById != null) {
                i2++;
                viewFindViewById = findViewById(i2);
            }
            view.setId(i2);
            view.setSaveEnabled(false);
        }

        @Override
        protected void a(int i, int i2) {
            if (this.g.a() != null) {
                removeView(this.g.a());
            }
            FrameLayout.LayoutParams layoutParams = new FrameLayout.LayoutParams(-2, -2, 17);
            RelativeLayout.LayoutParams layoutParams2 = new RelativeLayout.LayoutParams(-2, -2);
            RelativeLayout.LayoutParams layoutParams3 = new RelativeLayout.LayoutParams(-2, -2);
            RelativeLayout.LayoutParams layoutParams4 = new RelativeLayout.LayoutParams(-2, -2);
            final CBOrientation.Difference forcedOrientationDifference = Chartboost.sharedChartboost().getForcedOrientationDifference();
            layoutParams2.width = forcedOrientationDifference.isOdd() ? com.chartboost.sdk.Libraries.d.a(com.chartboost.sdk.impl.h.f(), getContext()) : -1;
            layoutParams2.height = forcedOrientationDifference.isOdd() ? -1 : com.chartboost.sdk.Libraries.d.a(com.chartboost.sdk.impl.h.f(), getContext());
            switch (c()[forcedOrientationDifference.ordinal()]) {
                case 2:
                    layoutParams2.addRule(11);
                    break;
                case 3:
                    layoutParams2.addRule(12);
                    break;
            }
            BitmapDrawable bitmapDrawable = new BitmapDrawable(com.chartboost.sdk.impl.h.b(a.this.c).b());
            bitmapDrawable.setTileModeX(Shader.TileMode.REPEAT);
            bitmapDrawable.setTileModeY(Shader.TileMode.CLAMP);
            this.f.setBackgroundDrawable(bitmapDrawable);
            if (com.chartboost.sdk.impl.h.c(a.this.c) != null) {
                this.e.setImageBitmap(com.chartboost.sdk.impl.h.c(a.this.c).b());
                layoutParams.width = com.chartboost.sdk.Libraries.d.a(com.chartboost.sdk.impl.h.c(a.this.c).c(), getContext());
                layoutParams.height = com.chartboost.sdk.Libraries.d.a(Math.min(com.chartboost.sdk.impl.h.f(), com.chartboost.sdk.impl.h.c(a.this.c).d()), getContext());
            }
            this.d.setImageBitmap(com.chartboost.sdk.impl.h.d(a.this.c).b());
            layoutParams3.width = com.chartboost.sdk.Libraries.d.a(forcedOrientationDifference.isOdd() ? com.chartboost.sdk.impl.h.g() : com.chartboost.sdk.impl.h.h(), getContext());
            layoutParams3.height = com.chartboost.sdk.Libraries.d.a(forcedOrientationDifference.isOdd() ? com.chartboost.sdk.impl.h.h() : com.chartboost.sdk.impl.h.g(), getContext());
            switch (c()[forcedOrientationDifference.ordinal()]) {
                case 2:
                    layoutParams3.bottomMargin = com.chartboost.sdk.Libraries.d.a(10, getContext());
                    layoutParams3.rightMargin = com.chartboost.sdk.Libraries.d.a((com.chartboost.sdk.impl.h.f() - com.chartboost.sdk.impl.h.g()) / 2, getContext());
                    layoutParams3.addRule(11);
                    layoutParams3.addRule(12);
                    break;
                case 3:
                    layoutParams3.leftMargin = com.chartboost.sdk.Libraries.d.a(10, getContext());
                    layoutParams3.bottomMargin = com.chartboost.sdk.Libraries.d.a((com.chartboost.sdk.impl.h.f() - com.chartboost.sdk.impl.h.g()) / 2, getContext());
                    layoutParams3.addRule(12);
                    break;
                case 4:
                    layoutParams3.topMargin = com.chartboost.sdk.Libraries.d.a(10, getContext());
                    layoutParams3.leftMargin = com.chartboost.sdk.Libraries.d.a((com.chartboost.sdk.impl.h.f() - com.chartboost.sdk.impl.h.g()) / 2, getContext());
                    break;
                default:
                    layoutParams3.rightMargin = com.chartboost.sdk.Libraries.d.a(10, getContext());
                    layoutParams3.topMargin = com.chartboost.sdk.Libraries.d.a((com.chartboost.sdk.impl.h.f() - com.chartboost.sdk.impl.h.g()) / 2, getContext());
                    layoutParams3.addRule(11);
                    break;
            }
            layoutParams4.width = -1;
            layoutParams4.height = -1;
            switch (c()[forcedOrientationDifference.ordinal()]) {
                case 2:
                    layoutParams4.addRule(0, this.i.getId());
                    break;
                case 3:
                    layoutParams4.addRule(2, this.i.getId());
                    break;
                case 4:
                    layoutParams4.addRule(1, this.i.getId());
                    break;
                default:
                    layoutParams4.addRule(3, this.i.getId());
                    break;
            }
            this.g.a(forcedOrientationDifference.isOdd() ? 0 : 1);
            a(this.g.a());
            this.g.a(this.j);
            addView(this.g.a(), layoutParams4);
            if (forcedOrientationDifference == CBOrientation.Difference.ANGLE_180) {
                this.g.b().setGravity(80);
            } else if (forcedOrientationDifference == CBOrientation.Difference.ANGLE_90) {
                this.g.b().setGravity(5);
            } else {
                this.g.b().setGravity(0);
            }
            this.i.setLayoutParams(layoutParams2);
            this.e.setLayoutParams(layoutParams);
            this.e.setScaleType(ImageView.ScaleType.FIT_CENTER);
            this.h.setLayoutParams(layoutParams3);
            this.d.setScaleType(ImageView.ScaleType.FIT_CENTER);
            post(new h$a$2(this, forcedOrientationDifference));
        }

        @Override
        public void b() {
            super.b();
            this.d = null;
            this.e = null;
            this.g = null;
        }

        // static with an explicit outer field b (renamed this$0) and a raw ArrayAdapter: proguard left only
        // getItem(int) returning Object and a static accessor here
    }

    public h(com.chartboost.sdk.impl.a aVar) {
        super(aVar);
        this.e = 3;
        this.k = new ArrayList();
    }

    @Override
    protected com.chartboost.sdk.b$b a(Context context) {
        return new a(this, context, null);
    }

    @Override
    public void a(JSONObject jSONObject) {
        super.a(jSONObject);
        JSONArray jSONArrayOptJSONArray = jSONObject.optJSONArray("cells");
        if (jSONArrayOptJSONArray == null) {
            if (this.d != null) {
                this.d.a();
                return;
            }
            return;
        }
        this.o = new SparseArray<>();
        com.chartboost.sdk.Libraries.e.b bVar = new h$1(this);
        for (int i2 = 0; i2 < jSONArrayOptJSONArray.length(); i2++) {
            JSONObject jSONObjectOptJSONObject = jSONArrayOptJSONArray.optJSONObject(i2);
            this.k.add(jSONObjectOptJSONObject);
            String strOptString = jSONObjectOptJSONObject.optString("type", "");
            if (strOptString.equals("regular")) {
                JSONObject jSONObjectOptJSONObject2 = jSONObjectOptJSONObject.optJSONObject("assets");
                if (jSONObjectOptJSONObject2 != null) {
                    this.e++;
                    Bundle bundle = new Bundle();
                    bundle.putInt("index", i2);
                    a(jSONObjectOptJSONObject2, "icon", bVar, bundle);
                }
            } else if (strOptString.equals("featured")) {
                JSONObject jSONObjectOptJSONObject3 = jSONObjectOptJSONObject.optJSONObject("assets");
                if (jSONObjectOptJSONObject3 != null) {
                    this.e++;
                    Bundle bundle2 = new Bundle();
                    bundle2.putInt("index", i2);
                    a(jSONObjectOptJSONObject3, "portrait", bVar, bundle2);
                    this.e++;
                    Bundle bundle3 = new Bundle();
                    bundle3.putInt("index", i2);
                    a(jSONObjectOptJSONObject3, "landscape", bVar, bundle3);
                }
            } else {
                strOptString.equals("webview");
            }
        }
        com.chartboost.sdk.Libraries.e.b bVar2 = new h$2(this);
        com.chartboost.sdk.Libraries.e.b bVar3 = new h$3(this);
        com.chartboost.sdk.Libraries.e.b bVar4 = new h$4(this);
        a("close", bVar2);
        a("header-center", bVar3);
        a("header-tile", bVar4);
    }

    @Override
    public void c() {
        super.c();
        this.k = null;
        this.l = null;
        this.n = null;
        this.m = null;
    }
}
