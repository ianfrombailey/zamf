package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.FrameLayout;

final class ap extends ck {
    ap() {
    }

    @Override
    public final ViewGroup.LayoutParams a(Context context, AdSpaceLayout adSpaceLayout) {
        return new FrameLayout.LayoutParams(b(context, adSpaceLayout), c(context, adSpaceLayout), 0);
    }
}
