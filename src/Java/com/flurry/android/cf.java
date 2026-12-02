package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.LinearLayout;

final class cf extends ck {
    cf() {
    }

    @Override
    public final ViewGroup.LayoutParams a(Context context, AdSpaceLayout adSpaceLayout) {
        return new LinearLayout.LayoutParams(b(context, adSpaceLayout), c(context, adSpaceLayout));
    }
}
