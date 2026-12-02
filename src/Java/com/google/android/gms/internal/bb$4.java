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
class bb$4 implements bb.a {
    final bb bU;
    final android.widget.FrameLayout bY;
    final android.view.LayoutInflater bZ;
    final android.view.ViewGroup ca;
    final android.os.Bundle bX;

    bb$4(bb bU, android.widget.FrameLayout bY, android.view.LayoutInflater bZ, android.view.ViewGroup ca, android.os.Bundle bX) {
        this.bU = bU;
        this.bY = bY;
        this.bZ = bZ;
        this.ca = ca;
        this.bX = bX;
    }

    @Override
    public void b(LifecycleDelegate lifecycleDelegate) {
        this.bY.removeAllViews();
        this.bY.addView(bb.b(this.bU).onCreateView(this.bZ, this.ca, this.bX));
    }

    @Override
    public int getState() {
        return 2;
    }
}
