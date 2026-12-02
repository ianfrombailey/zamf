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
class bb$6 implements bb.a {
    final bb bU;

    bb$6(bb bU) {
        this.bU = bU;
    }

    @Override
    public void b(LifecycleDelegate lifecycleDelegate) {
        bb.b(this.bU).onResume();
    }

    @Override
    public int getState() {
        return 3;
    }
}
