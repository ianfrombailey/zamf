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
class bb$5 implements View.OnClickListener {
    final bb bU;
    final android.content.Context cb;
    final int cc;

    bb$5(bb bU, android.content.Context cb, int cc) {
        this.bU = bU;
        this.cb = cb;
        this.cc = cc;
    }

    @Override
    public void onClick(View v) {
        this.cb.startActivity(GooglePlayServicesUtil.a(this.cb, this.cc, -1));
    }
}
