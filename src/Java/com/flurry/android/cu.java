package com.flurry.android;

import android.content.Context;
import android.content.Intent;

final class cu extends bk {
    private Context eO;
    private String eS;
    private AdUnit eT;
    private boolean eU;
    private FlurryAds ee;

    cu(FlurryAds flurryAds, String str, AdUnit adUnit, Context context, boolean z) {
        this.ee = flurryAds;
        this.eS = str;
        this.eT = adUnit;
        this.eO = context;
        this.eU = z;
    }

    @Override
    public final void a() {
        if (this.eS != null) {
            String string = this.eT.getAdSpace().toString();
            if (this.eS.startsWith("market://")) {
                this.ee.a(this.eO, this.eS, this.eT);
                return;
            }
            if (this.eS.startsWith("http")) {
                Intent intent = new Intent(this.eO, FlurryFullscreenTakeoverActivity.class);
                intent.putExtra("url", this.eS);
                if (this.eU && bd.a(this.eO, intent)) {
                    this.ee.a(this.eO, intent, string);
                    return;
                } else {
                    db.d(FlurryAds.d, "Unable to launch FlurryFullscreenTakeoverActivity, falling back to browser. Fix by declaring this Activity in your AndroidManifest.xml");
                    this.ee.b(this.eO, this.eS, string);
                    return;
                }
            }
            if (!this.ee.b(this.eO, this.eS, string)) {
                db.g(FlurryAds.d, "Failed to launch intent for:" + this.eS);
                return;
            }
            return;
        }
        db.g(FlurryAds.d, "Unable to launch intent for: " + this.eS);
    }
}
