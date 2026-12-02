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

public abstract class bb<T extends LifecycleDelegate> {
    private T bQ;
    private Bundle bR;
    private LinkedList<a> bS;
    private final be<T> bT = (be<T>) new bb$1(this);

    interface a {
        void b(LifecycleDelegate lifecycleDelegate);

        int getState();
    }

    static Bundle a(bb bbVar, Bundle bundle) {
        bbVar.bR = bundle;
        return bundle;
    }

    static LifecycleDelegate a(bb bbVar, LifecycleDelegate lifecycleDelegate) {
        bbVar.bQ = lifecycleDelegate;
        return lifecycleDelegate;
    }

    static LinkedList a(bb bbVar) {
        return bbVar.bS;
    }

    private void a(Bundle bundle, a aVar) {
        if (this.bQ != null) {
            aVar.b(this.bQ);
            return;
        }
        if (this.bS == null) {
            this.bS = new LinkedList<>();
        }
        this.bS.add(aVar);
        if (bundle != null) {
            if (this.bR == null) {
                this.bR = (Bundle) bundle.clone();
            } else {
                this.bR.putAll(bundle);
            }
        }
        a(this.bT);
    }

    static LifecycleDelegate b(bb bbVar) {
        return bbVar.bQ;
    }

    private void u(int i) {
        while (!this.bS.isEmpty() && this.bS.getLast().getState() >= i) {
            this.bS.removeLast();
        }
    }

    public void a(FrameLayout frameLayout) {
        final Context context = frameLayout.getContext();
        final int iIsGooglePlayServicesAvailable = GooglePlayServicesUtil.isGooglePlayServicesAvailable(context);
        String strB = GooglePlayServicesUtil.b(context, iIsGooglePlayServicesAvailable, -1);
        String strA = GooglePlayServicesUtil.a(context, iIsGooglePlayServicesAvailable);
        LinearLayout linearLayout = new LinearLayout(frameLayout.getContext());
        linearLayout.setOrientation(1);
        linearLayout.setLayoutParams(new FrameLayout.LayoutParams(-2, -2));
        frameLayout.addView(linearLayout);
        TextView textView = new TextView(frameLayout.getContext());
        textView.setLayoutParams(new FrameLayout.LayoutParams(-2, -2));
        textView.setText(strB);
        linearLayout.addView(textView);
        if (strA != null) {
            Button button = new Button(context);
            button.setLayoutParams(new FrameLayout.LayoutParams(-2, -2));
            button.setText(strA);
            linearLayout.addView(button);
            button.setOnClickListener(new bb$5(this, context, iIsGooglePlayServicesAvailable));
        }
    }

    protected abstract void a(be<T> beVar);

    public T ag() {
        return this.bQ;
    }

    public void onCreate(final Bundle savedInstanceState) {
        a(savedInstanceState, new bb$3(this, savedInstanceState));
    }

    public View onCreateView(final LayoutInflater inflater, final ViewGroup container, final Bundle savedInstanceState) {
        final FrameLayout frameLayout = new FrameLayout(inflater.getContext());
        a(savedInstanceState, new bb$4(this, frameLayout, inflater, container, savedInstanceState));
        if (this.bQ == null) {
            a(frameLayout);
        }
        return frameLayout;
    }

    public void onDestroy() {
        if (this.bQ != null) {
            this.bQ.onDestroy();
        } else {
            u(1);
        }
    }

    public void onDestroyView() {
        if (this.bQ != null) {
            this.bQ.onDestroyView();
        } else {
            u(2);
        }
    }

    public void onInflate(final Activity activity, final Bundle attrs, final Bundle savedInstanceState) {
        a(savedInstanceState, new bb$2(this, activity, attrs, savedInstanceState));
    }

    public void onLowMemory() {
        if (this.bQ != null) {
            this.bQ.onLowMemory();
        }
    }

    public void onPause() {
        if (this.bQ != null) {
            this.bQ.onPause();
        } else {
            u(3);
        }
    }

    public void onResume() {
        a((Bundle) null, new bb$6(this));
    }

    public void onSaveInstanceState(Bundle outState) {
        if (this.bQ != null) {
            this.bQ.onSaveInstanceState(outState);
        } else if (this.bR != null) {
            outState.putAll(this.bR);
        }
    }
}
