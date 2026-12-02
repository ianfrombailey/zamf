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
class bb$1<T extends LifecycleDelegate> implements be<T> {
    final bb bU;

    bb$1(bb bU) {
        this.bU = bU;
    }

    @Override
    public void a(T t) {
        bb.a(this.bU, t);
        Iterator it = bb.a(this.bU).iterator();
        while (it.hasNext()) {
            ((bb.a) it.next()).b(bb.b(this.bU));
        }
        bb.a(this.bU).clear();
        bb.a(this.bU, (Bundle) null);
    }
}
