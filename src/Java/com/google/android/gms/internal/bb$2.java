package com.google.android.gms.internal;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import com.google.android.gms.common.GooglePlayServicesUtil;
import com.google.android.gms.dynamic.LifecycleDelegate;
import java.util.Iterator;
import java.util.LinkedList;

// anonymous class of bb, written out because proguard renamed its fields.
class bb$2 implements bb.a {
    final bb bU;
    final android.app.Activity bV;
    final android.os.Bundle bW;
    final android.os.Bundle bX;

    bb$2(bb bU, android.app.Activity bV, android.os.Bundle bW, android.os.Bundle bX) {
        this.bU = bU;
        this.bV = bV;
        this.bW = bW;
        this.bX = bX;
    }

    @Override
    public void b(LifecycleDelegate lifecycleDelegate) {
        bb.b(this.bU).onInflate(this.bV, this.bW, this.bX);
    }

    @Override
    public int getState() {
        return 0;
    }
}
