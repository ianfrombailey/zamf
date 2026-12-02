package com.flurry.android;

import android.content.Context;
import android.view.ViewGroup;
import android.widget.AbsoluteLayout;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import java.util.Collections;
import java.util.HashMap;
import java.util.Map;

final class at extends bf {
    private static final Map<Class<? extends ViewGroup>, ck> bO;
    private static final String d = at.class.getSimpleName();
    private final p bP;

    static {
        HashMap map = new HashMap();
        map.put(LinearLayout.class, new cf());
        map.put(AbsoluteLayout.class, new bl());
        map.put(FrameLayout.class, new ap());
        map.put(RelativeLayout.class, new ad());
        bO = Collections.unmodifiableMap(map);
    }

    public at(p pVar, AdUnit adUnit) {
        super(adUnit);
        this.bP = pVar;
    }

    @Override
    public final void a(Context context, ViewGroup viewGroup) {
        ViewGroup.LayoutParams layoutParamsA;
        int i;
        AdSpaceLayout adSpaceLayout;
        AdSpaceLayout adSpaceLayout2;
        String str = "render(" + context + ", " + viewGroup + ")";
        if (this.bP == null || context == null || viewGroup == null) {
            String str2 = "failed to render banner ad for bannerView = " + this.bP + " for context = " + context + " for viewGroup = " + viewGroup;
            return;
        }
        FlurryAds flurryAds = FlurryAds.getInstance();
        ac acVarA = flurryAds.cL.a(flurryAds, context, viewGroup, Y());
        if (acVarA == null) {
            String str3 = "failed to render banner ad for holder = " + acVarA + " for adSpaceName = " + Y();
            return;
        }
        ViewGroup viewGroup2 = (ViewGroup) acVarA.getParent();
        if (viewGroup2 != null) {
            viewGroup2.removeView(acVarA);
        }
        acVarA.stop();
        acVarA.removeAllViews();
        ViewGroup viewGroup3 = (ViewGroup) this.bP.getParent();
        if (viewGroup3 != null) {
            viewGroup3.removeView(this.bP);
        }
        acVarA.addView(this.bP, new RelativeLayout.LayoutParams(-1, -1));
        this.bP.initLayout(context);
        if (E() == null || E().getAdFrames().size() < 1 || (adSpaceLayout2 = E().getAdFrames().get(0).getAdSpaceLayout()) == null) {
            layoutParamsA = null;
        } else {
            ck ckVar = bO.get(viewGroup.getClass());
            if (ckVar == null) {
                String str4 = "Ad space layout and alignment from the server is being ignored for ViewGroup subclass " + viewGroup.getClass().getSimpleName();
                layoutParamsA = null;
            } else {
                layoutParamsA = ckVar.a(context, adSpaceLayout2);
                if (layoutParamsA == null) {
                    String str5 = "Ad space layout and alignment from the server is being ignored for ViewGroup subclass " + viewGroup.getClass().getSimpleName();
                }
            }
        }
        if (layoutParamsA != null) {
            acVarA.setLayoutParams(layoutParamsA);
            String str6 = "banner ad holder layout params = " + layoutParamsA.getClass().getName() + " {width = " + layoutParamsA.width + ", height = " + layoutParamsA.height + "} for banner ad with adSpaceName = " + Y();
        }
        int childCount = viewGroup.getChildCount();
        if (E() == null || E().getAdFrames().size() < 1 || (adSpaceLayout = E().getAdFrames().get(0).getAdSpaceLayout()) == null) {
            i = childCount;
        } else {
            String[] strArrSplit = adSpaceLayout.getAlignment().toString().split("-");
            if (strArrSplit.length == 2 && "t".equals(strArrSplit[0])) {
                i = 0;
            } else {
                i = childCount;
            }
        }
        viewGroup.addView(acVarA, i);
    }
}
