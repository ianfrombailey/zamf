package com.chartboost.sdk;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateDisplayedByDefaultController;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateOther;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDismissal;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import com.chartboost.sdk.impl.n;
import com.chartboost.sdk.impl.r;
import com.chartboost.sdk.impl.s;

// anonymous class of a, written out because proguard renamed its fields.
class a$1 implements com.chartboost.sdk.impl.n.a {
    final a a;

    a$1(a a) {
        this.a = a;
    }

    @Override
    public void a(com.chartboost.sdk.impl.a aVar2) {
        com.chartboost.sdk.a.a(this.a).a.post(new a.b(this.a, aVar2, false));
    }
}
