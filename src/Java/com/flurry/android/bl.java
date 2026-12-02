package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.AbsoluteLayout;

final class bl extends ck {
    bl() {
    }

    @Override
    public final ViewGroup.LayoutParams a(Context context, AdSpaceLayout adSpaceLayout) {
        return new AbsoluteLayout.LayoutParams(b(context, adSpaceLayout), c(context, adSpaceLayout), 0, 0);
    }
}
