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

public final class a$a {
    protected boolean a;
    protected com.chartboost.sdk.impl.a b;

    protected a$a(boolean z, com.chartboost.sdk.impl.a aVar) {
        this.a = z;
        this.b = aVar;
    }

    public a$a(com.chartboost.sdk.impl.a aVar) {
        this.a = false;
        this.b = aVar;
    }
}
