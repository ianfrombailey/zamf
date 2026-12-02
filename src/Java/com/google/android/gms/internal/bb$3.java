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
class bb$3 implements bb.a {
    final bb bU;
    final android.os.Bundle bX;

    bb$3(bb bU, android.os.Bundle bX) {
        this.bU = bU;
        this.bX = bX;
    }

    @Override
    public void b(LifecycleDelegate lifecycleDelegate) {
        bb.b(this.bU).onCreate(this.bX);
    }

    @Override
    public int getState() {
        return 1;
    }
}
