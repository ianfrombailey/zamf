package com.flurry.android;

import android.content.Context;
import android.os.Bundle;
import android.text.TextUtils;
import java.util.List;

abstract class az implements bq, k {
    private static final String d = az.class.getSimpleName();

    protected abstract Bundle a(Context context);

    protected abstract ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit, Bundle bundle);

    protected abstract p a(Context context, FlurryAds flurryAds, cz czVar, AdCreative adCreative, Bundle bundle);

    protected abstract av b();

    protected abstract av c();

    az() {
    }

    @Override
    public final ao a(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        av avVarB;
        Bundle bundleA;
        if (context == null || flurryAds == null || czVar == null || adUnit == null || (avVarB = b()) == null || !a(avVarB) || (bundleA = a(context)) == null) {
            return null;
        }
        return a(context, flurryAds, czVar, adUnit, bundleA);
    }

    @Override
    public final p b(Context context, FlurryAds flurryAds, cz czVar, AdUnit adUnit) {
        Bundle bundleA;
        List<AdFrame> adFrames;
        AdFrame adFrame;
        AdSpaceLayout adSpaceLayout;
        if (context == null || flurryAds == null || czVar == null || adUnit == null) {
            return null;
        }
        av avVarC = c();
        if (avVarC != null && a(avVarC) && (bundleA = a(context)) != null) {
            AdCreative adCreativeB = (adUnit == null || (adFrames = adUnit.getAdFrames()) == null || adFrames.isEmpty() || (adFrame = adFrames.get(0)) == null || (adSpaceLayout = adFrame.getAdSpaceLayout()) == null) ? null : cx.b(adSpaceLayout);
            if (adCreativeB == null) {
                return null;
            }
            return a(context, flurryAds, czVar, adCreativeB, bundleA);
        }
        return null;
    }

    private static boolean a(av avVar) {
        boolean z = false;
        if (avVar != null) {
            try {
                if (!TextUtils.isEmpty(avVar.H())) {
                    Class.forName(avVar.H());
                    z = true;
                }
            } catch (ClassNotFoundException e) {
                db.a(6, d, "failed to find third party ad network api with exception: ", e);
            } catch (ExceptionInInitializerError e2) {
                db.a(6, d, "failed to initialize third party ad network api with exception: ", e2);
            } catch (LinkageError e3) {
                db.a(6, d, "failed to link third party ad network api with exception: ", e3);
            }
            if (!z) {
                db.d(d, "Please consider to add to the project the library: " + avVar.F() + " version: " + avVar.G() + " or higher");
            }
        }
        return z;
    }
}
