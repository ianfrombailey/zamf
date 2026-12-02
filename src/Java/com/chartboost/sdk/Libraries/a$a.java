package com.chartboost.sdk.Libraries;
import android.graphics.Bitmap;
import java.util.Collections;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;

public class a$a {
    private Bitmap a;
    private int b;
    private boolean c;

    public a$a(Bitmap bitmap, int i) {
        a(bitmap);
        a(i);
        a(true);
    }

    public void a() {
        if (!this.c) {
            try {
                if (this.a != null && !this.a.isRecycled()) {
                    this.a.recycle();
                }
            } catch (Exception e) {
            }
        }
    }

    public Bitmap b() {
        return this.a;
    }

    public void a(Bitmap bitmap) {
        this.a = bitmap;
    }

    public void a(int i) {
        this.b = i;
    }

    public int c() {
        return this.a.getWidth() * this.b;
    }

    public int d() {
        return this.a.getHeight() * this.b;
    }

    public void a(boolean z) {
        this.c = z;
    }
}
