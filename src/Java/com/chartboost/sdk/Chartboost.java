package com.chartboost.sdk;

import static com.chartboost.sdk.impl.a.c.CBImpressionTypeInterstitial;
import static com.chartboost.sdk.impl.a.c.CBImpressionTypeMoreApps;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateCached;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateDisplayedByDefaultController;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateOther;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForCaching;
import static com.chartboost.sdk.impl.a.b.CBImpressionStateWaitingForDisplay;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Handler;
import android.util.Log;
import com.chartboost.sdk.Libraries.CBOrientation;
import com.chartboost.sdk.Libraries.d;
import com.chartboost.sdk.Libraries.e;
import com.chartboost.sdk.impl.j;
import com.chartboost.sdk.impl.k;
import com.chartboost.sdk.impl.l;
import com.chartboost.sdk.impl.m;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.TimeUnit;
import org.json.JSONException;
import org.json.JSONObject;

public final class Chartboost {
    private static Chartboost b = null;
    private com.chartboost.sdk.a c;
    private com.chartboost.sdk.impl.a l;
    private String m;
    private String n;
    private ChartboostDelegate o;
    private CBOrientation r;
    private boolean s;
    private Context e = null;
    private Activity f = null;
    private CBImpressionActivity g = null;
    private List<com.chartboost.sdk.a$a> i = new ArrayList();
    protected Handler a = new Handler();
    private int p = 30000;
    private boolean q = false;
    private boolean t = false;
    private Map<Integer, Boolean> u = new HashMap();
    private Map<Integer, com.chartboost.sdk.a> v = new HashMap();
    private boolean w = false;
    private long x = 0;
    private boolean y = false;
    private Runnable z = new a(this, null);
    private m.a A = new Chartboost$1(this);
    private com.chartboost.sdk.impl.a$a B = new Chartboost$2(this);
    private j.c C = new Chartboost$3(this);
    private j h = new j(null, this.C, null);
    private m d = new m(this.A);
    private Map<String, com.chartboost.sdk.impl.a> j = new HashMap();
    private com.chartboost.sdk.impl.a k = null;

    static void a(Chartboost chartboost, Activity activity) {
        chartboost.f = activity;
    }

    static Activity d(Chartboost chartboost) {
        return chartboost.f;
    }

    static void a(Chartboost chartboost, CBImpressionActivity cBImpressionActivity) {
        chartboost.g = cBImpressionActivity;
    }

    static CBImpressionActivity f(Chartboost chartboost) {
        return chartboost.g;
    }

    static j e(Chartboost chartboost) {
        return chartboost.h;
    }

    static Map b(Chartboost chartboost) {
        return chartboost.j;
    }

    static com.chartboost.sdk.impl.a c(Chartboost chartboost) {
        return chartboost.k;
    }

    static void c(Chartboost chartboost, com.chartboost.sdk.impl.a aVar) {
        chartboost.k = aVar;
    }

    static void d(Chartboost chartboost, com.chartboost.sdk.impl.a aVar) {
        chartboost.l = aVar;
    }

    static void a(Chartboost chartboost, ChartboostDelegate chartboostDelegate) {
        chartboost.o = chartboostDelegate;
    }

    static ChartboostDelegate g(Chartboost chartboost) {
        return chartboost.o;
    }

    public static synchronized Chartboost sharedChartboost() {
        if (b == null) {
            b = new Chartboost();
        }
        return b;
    }

    private Chartboost() {
    }

    public void startSession() {
        if (this.f == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling startSession().");
        }
        if (((long) (System.nanoTime() / 1000000.0d)) - this.x >= 10000) {
            SharedPreferences sharedPreferencesA = com.chartboost.sdk.Libraries.d.a();
            int i = sharedPreferencesA.getInt("cbPrefSessionCount", 0) + 1;
            SharedPreferences.Editor editorEdit = sharedPreferencesA.edit();
            editorEdit.putInt("cbPrefSessionCount", i);
            editorEdit.commit();
            k kVar = new k("api", "install");
            kVar.a(this.f);
            kVar.c(getAppID(), getAppSignature());
            kVar.h = new Chartboost$4(this);
            this.h.a(kVar);
        }
    }

    public Context getContext() {
        return this.e;
    }

    public void onCreate(Activity activity, String appId, String appSignature, ChartboostDelegate chartBoostDelegate) {
        if (!com.chartboost.sdk.Libraries.d.d()) {
            throw new IllegalStateException("It is illegal to call this method from any thread other than the UI thread. Please call it from the onCreate() method of your host activity.");
        }
        if (this.f != null && d() && this.f != activity) {
            onStop(this.f);
            a(this.f, false);
        }
        this.a.removeCallbacks(this.z);
        c(activity);
        setAppID(appId);
        setAppSignature(appSignature);
        setDelegate(chartBoostDelegate);
    }

    private void c(Activity activity) {
        this.f = activity;
        this.e = activity.getApplicationContext();
    }

    private boolean d() {
        return d(this.f);
    }

    private boolean d(Activity activity) {
        if (activity == null) {
            return false;
        }
        Boolean bool = this.u.get(Integer.valueOf(activity.hashCode()));
        return bool != null ? bool.booleanValue() : false;
    }

    private void a(Activity activity, boolean z) {
        if (activity != null) {
            this.u.put(Integer.valueOf(activity.hashCode()), Boolean.valueOf(z));
        }
    }

    private void b(Activity activity, boolean z) {
        com.chartboost.sdk.a aVar;
        int iHashCode = activity.hashCode();
        com.chartboost.sdk.a aVar2 = this.v.get(Integer.valueOf(iHashCode));
        if (aVar2 == null && z) {
            if (this.c != null) {
                aVar = this.c;
                this.c = null;
                aVar.a(activity);
            } else {
                aVar = new com.chartboost.sdk.a(this, activity);
            }
            this.v.put(Integer.valueOf(iHashCode), aVar);
            return;
        }
        if (aVar2 != null && !z) {
            this.c = this.v.remove(Integer.valueOf(iHashCode));
        }
    }

    static com.chartboost.sdk.a a(Chartboost chartboost) {
        return chartboost.e();
    }

    private com.chartboost.sdk.a e() {
        if (b() == null) {
            return null;
        }
        return this.v.get(Integer.valueOf(b().hashCode()));
    }

    public void onStart(Activity activity) {
        if (!com.chartboost.sdk.Libraries.d.d()) {
            throw new IllegalStateException("It is illegal to call this method from any thread other than the UI thread. Please call it from the onStart() method of your host activity.");
        }
        this.a.removeCallbacks(this.z);
        a(activity, true);
        c(activity);
        if (!this.q) {
            a(activity);
        }
    }

    protected void a(Activity activity) {
        boolean z;
        this.e = activity.getApplicationContext();
        if (!(activity instanceof CBImpressionActivity)) {
            this.f = activity;
            a(this.f, true);
        } else {
            this.g = (CBImpressionActivity) activity;
        }
        this.a.removeCallbacks(this.z);
        if (activity != null && activity == b()) {
            b(activity, true);
            if (activity instanceof CBImpressionActivity) {
                com.chartboost.sdk.a aVarE = e();
                if (aVarE != null) {
                    for (int i = 0; i < this.i.size(); i++) {
                        aVarE.a(this.i.get(i));
                    }
                    this.i.clear();
                }
                this.y = false;
            }
            if (this.w) {
                this.w = false;
                z = true;
            } else {
                z = false;
            }
            if (this.l != null && this.l.c == CBImpressionStateWaitingForDisplay && this.l.a()) {
                z = false;
            }
            if (z) {
                a(new com.chartboost.sdk.a$a(true, null));
            }
        }
    }

    public void onStop(Activity activity) {
        if (!com.chartboost.sdk.Libraries.d.d()) {
            throw new IllegalStateException("It is illegal to call this method from any thread other than the UI thread. Please call it from the onStop() method of your host activity.");
        }
        if (!this.q) {
            b(activity);
        }
        if (!(activity instanceof CBImpressionActivity)) {
            a(activity, false);
        }
        this.x = (long) (System.nanoTime() / 1000000.0d);
    }

    protected void b(Activity activity) {
        com.chartboost.sdk.a aVarE = e();
        if (activity == b() && aVarE != null) {
            b(activity, false);
            this.w = false;
            if (aVarE.a()) {
                aVarE.a(false);
                this.w = true;
            }
            if (this.l != null) {
                aVarE.a(this.l);
            }
        }
        if (!(activity instanceof CBImpressionActivity)) {
            a(this.f, false);
        }
    }

    public boolean onBackPressed() {
        if (!com.chartboost.sdk.Libraries.d.d()) {
            throw new IllegalStateException("It is illegal to call this method from any thread other than the UI thread. Please call it from the onBackPressed() method of your host activity.");
        }
        if (this.f == null) {
            throw new IllegalStateException("The Chartboost methods onCreate(), onStart(), onStop(), and onDestroy() must be called in the corresponding methods of your activity in order for Chartboost to function properly.");
        }
        if (!this.q) {
            return a();
        }
        if (!this.y) {
            return false;
        }
        this.y = false;
        a();
        return true;
    }

    protected boolean a() {
        if (this.l != null && this.l.c == CBImpressionStateDisplayedByDefaultController) {
            f();
            return true;
        }
        com.chartboost.sdk.a aVarE = e();
        if (aVarE != null && aVarE.a()) {
            aVarE.a(true);
            return true;
        }
        return false;
    }

    public void onDestroy(Activity activity) {
        this.a.postDelayed(this.z, 10000L);
    }

    private static class a implements Runnable {
        final Chartboost a;

        private int b;
        private int c;
        private int d;

        private a(Chartboost a) {
            this.a = a;
            this.b = Chartboost.f(a) == null ? -1 : Chartboost.f(a).hashCode();
            this.c = Chartboost.d(a) == null ? -1 : Chartboost.d(a).hashCode();
            this.d = Chartboost.g(a) != null ? Chartboost.g(a).hashCode() : -1;
        }

        a(Chartboost a, a aVar) {
            this(a);
        }

        @Override
        public void run() {
            if (Chartboost.d(this.a) != null && Chartboost.d(this.a).hashCode() == this.c) {
                Chartboost.a(this.a, (Activity) null);
            }
            if (Chartboost.f(this.a) != null && Chartboost.f(this.a).hashCode() == this.b) {
                Chartboost.a(this.a, (CBImpressionActivity) null);
            }
            if (Chartboost.g(this.a) != null && Chartboost.g(this.a).hashCode() == this.d) {
                Chartboost.a(this.a, (ChartboostDelegate) null);
            }
            this.a.clearImageCache();
        }
    }

    public void clearImageCache() {
        com.chartboost.sdk.Libraries.e.a().b();
    }

    public void clearCache() {
        this.j = new HashMap();
    }

    public void cacheInterstitial() {
        cacheInterstitial("Default");
    }

    public void cacheInterstitial(String location) {
        if (this.f == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling cacheInterstitial().");
        }
        if (getDelegate() == null || getDelegate().shouldRequestInterstitialsInFirstSession() || com.chartboost.sdk.Libraries.d.a().getInt("cbPrefSessionCount", 0) > 1) {
            a(location, true);
        }
    }

    public void showInterstitial() {
        showInterstitial("Default");
    }

    public void showInterstitial(String location) {
        if (this.f == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling showInterstitial().");
        }
        if (getDelegate() == null || getDelegate().shouldRequestInterstitialsInFirstSession() || com.chartboost.sdk.Libraries.d.a().getInt("cbPrefSessionCount", 0) != 1) {
            this.a.post(new b(this, location));
        }
    }

    private static class b implements Runnable {
        final Chartboost a;

        private String b;

        public b(Chartboost a, String str) {
            this.a = a;
            this.b = str;
        }

        @Override
        public void run() {
            if (this.a.hasCachedInterstitial(this.b)) {
                Chartboost.a(this.a, (com.chartboost.sdk.impl.a) Chartboost.b(this.a).get(this.b));
            } else {
                Chartboost.a(this.a, this.b, false);
            }
        }
    }

    public boolean hasCachedInterstitial() {
        return hasCachedInterstitial("Default");
    }

    public boolean hasCachedMoreApps() {
        return this.k != null;
    }

    public boolean hasCachedInterstitial(String location) {
        com.chartboost.sdk.impl.a aVar = this.j.get(location);
        if (aVar == null) {
            return false;
        }
        return TimeUnit.MILLISECONDS.toSeconds(new Date().getTime() - aVar.b.getTime()) < 86400;
    }

    public void cacheMoreApps() {
        if (this.f == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling cacheMoreApps().");
        }
        a(true);
    }

    public void showMoreApps() {
        if (this.f == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling showMoreApps().");
        }
        this.a.post(new c(this, null));
    }

    private static class c implements Runnable {
        final Chartboost a;

        private c(Chartboost a) {
            this.a = a;
        }

        c(Chartboost a, c cVar) {
            this(a);
        }

        @Override
        public void run() {
            if (Chartboost.c(this.a) != null) {
                Chartboost.b(this.a, Chartboost.c(this.a));
            } else {
                Chartboost.a(this.a, false);
            }
        }
    }

    public int getTimeout() {
        return this.p;
    }

    public void setTimeout(int timeout) {
        this.p = timeout;
    }

    public String getAppID() {
        return this.m;
    }

    public void setAppID(String appId) {
        this.m = appId;
    }

    public String getAppSignature() {
        return this.n;
    }

    public void setAppSignature(String appSignature) {
        this.n = appSignature;
    }

    public ChartboostDelegate getDelegate() {
        return this.o;
    }

    public void setDelegate(ChartboostDelegate delegate) {
        this.o = delegate;
    }

    public boolean getImpressionsUseActivities() {
        return this.q;
    }

    public void setImpressionsUseActivities(boolean impressionsUseActivities) {
        this.q = impressionsUseActivities;
    }

    public void setIdentityTrackingDisabledOnThisDevice(boolean disabled) {
        SharedPreferences.Editor editorEdit = com.chartboost.sdk.Libraries.d.a().edit();
        editorEdit.putBoolean("cbIdentityTrackingDisabled", disabled);
        editorEdit.commit();
    }

    public boolean isIdentityTrackingDisabledOnThisDevice() {
        return com.chartboost.sdk.Libraries.d.c();
    }

    public void setOrientation(CBOrientation _orientation) {
        this.s = _orientation != CBOrientation.UNSPECIFIED;
        this.r = _orientation;
    }

    public CBOrientation orientation() {
        if (getContext() == null) {
            throw new IllegalStateException("The context must be set through the Chartboost method onCreate() before calling orientation().");
        }
        return (!this.s || this.r == CBOrientation.UNSPECIFIED) ? com.chartboost.sdk.Libraries.d.c(getContext()) : this.r;
    }

    public CBOrientation.Difference getForcedOrientationDifference() {
        if (!this.s) {
            return CBOrientation.Difference.ANGLE_0;
        }
        CBOrientation cBOrientationC = com.chartboost.sdk.Libraries.d.c(getContext());
        CBOrientation cBOrientationOrientation = orientation();
        if (cBOrientationOrientation == CBOrientation.UNSPECIFIED || cBOrientationOrientation == cBOrientationC) {
            return CBOrientation.Difference.ANGLE_0;
        }
        if (cBOrientationOrientation == cBOrientationC.rotate90()) {
            return CBOrientation.Difference.ANGLE_90;
        }
        if (cBOrientationOrientation == cBOrientationC.rotate180()) {
            return CBOrientation.Difference.ANGLE_180;
        }
        return CBOrientation.Difference.ANGLE_270;
    }

    private void f() {
        if (this.l != null) {
            this.B.b(this.l);
        }
    }

    protected Activity b() {
        return this.q ? this.g : this.f;
    }

    protected void a(CBImpressionActivity cBImpressionActivity) {
        if (!this.t) {
            this.e = cBImpressionActivity.getApplicationContext();
            this.g = cBImpressionActivity;
            this.t = true;
        }
        this.a.removeCallbacks(this.z);
    }

    protected void c() {
        if (this.t) {
            this.e = this.f.getApplicationContext();
            this.g = null;
            this.t = false;
        }
    }

    protected void a(com.chartboost.sdk.a$a c0002a) {
        if (getImpressionsUseActivities()) {
            com.chartboost.sdk.a aVarE = e();
            if (b() != null && this.t && aVarE != null) {
                aVarE.a(c0002a);
                return;
            }
            if (d()) {
                this.i.add(c0002a);
                Intent intent = new Intent(this.f, CBImpressionActivity.class);
                boolean fullscreen = (this.f.getWindow().getAttributes().flags & 1024) != 0;
                boolean forceNotFullscreen = (this.f.getWindow().getAttributes().flags & 2048) != 0;
                intent.putExtra("paramFullscreen", fullscreen && !forceNotFullscreen);
                try {
                    this.f.startActivity(intent);
                    this.y = true;
                    return;
                } catch (ActivityNotFoundException e) {
                    throw new RuntimeException("Chartboost impression activity not declared in manifest. Please add the following inside your manifest's <application> tag: \n<activity android:name=\"com.chartboost.sdk.CBImpressionActivity\" android:theme=\"@android:style/Theme.Translucent.NoTitleBar\" android:excludeFromRecents=\"true\" />");
                }
            }
            return;
        }
        com.chartboost.sdk.a aVarE2 = e();
        if (aVarE2 != null) {
            aVarE2.a(c0002a);
        }
    }

    protected void a(com.chartboost.sdk.impl.a aVar) {
        this.l = aVar;
    }

    static void a(Chartboost chartboost, com.chartboost.sdk.impl.a.c cVar, String str) {
        chartboost.a(cVar, str);
    }

    private void a(com.chartboost.sdk.impl.a.c cVar, String str) {
        com.chartboost.sdk.a aVarE = e();
        if (cVar == CBImpressionTypeMoreApps && aVarE != null && aVarE.a()) {
            aVarE.a(true);
        }
        if (cVar == CBImpressionTypeInterstitial && getDelegate() != null) {
            getDelegate().didFailToLoadInterstitial(str);
        }
        if (cVar == CBImpressionTypeMoreApps && getDelegate() != null) {
            getDelegate().didFailToLoadMoreApps();
        }
    }

    static void a(Chartboost chartboost, String str, boolean z) {
        chartboost.a(str, z);
    }

    private void a(final String str, final boolean z) {
        if (getDelegate() == null || getDelegate().shouldRequestInterstitial(str)) {
            if (!com.chartboost.sdk.impl.l.a()) {
                if (getDelegate() != null) {
                    getDelegate().didFailToLoadInterstitial(str);
                    return;
                }
                return;
            }
            k kVar = new k("api", "get");
            kVar.a(this.f);
            kVar.a("location", str);
            if (z) {
                kVar.a("cache", "1");
            }
            kVar.c(getAppID(), getAppSignature());
            kVar.h = new Chartboost$5(this, z, str);
            this.h.a(kVar);
        }
    }

    static void a(Chartboost chartboost, boolean z) {
        chartboost.a(z);
    }

    private void a(final boolean z) {
        if (!com.chartboost.sdk.impl.l.a()) {
            if (getDelegate() != null) {
                getDelegate().didFailToLoadMoreApps();
                return;
            }
            return;
        }
        if (!z && (getDelegate() == null || getDelegate().shouldDisplayLoadingViewForMoreApps())) {
            a(new com.chartboost.sdk.a$a(true, null));
        }
        k kVar = new k("api", "more");
        kVar.a(this.f);
        if (z) {
            kVar.a("cache", "1");
        }
        kVar.c(getAppID(), getAppSignature());
        kVar.h = new Chartboost$6(this, z);
        this.h.a(kVar);
    }

    static void a(Chartboost chartboost, JSONObject jSONObject, com.chartboost.sdk.impl.a.c cVar, boolean z, String str) {
        chartboost.a(jSONObject, cVar, z, str);
    }

    private void a(JSONObject jSONObject, com.chartboost.sdk.impl.a.c cVar, boolean z, String str) {
        com.chartboost.sdk.impl.a.b bVar;
        boolean z2 = false;
        if (!jSONObject.optString("status", "").equals("200")) {
            a(cVar, str);
            return;
        }
        boolean z3 = getDelegate() == null || getDelegate().shouldDisplayLoadingViewForMoreApps();
        if (e() != null && e().a()) {
            z2 = true;
        }
        if (cVar != CBImpressionTypeMoreApps || z || !z3 || z2) {
            if (z) {
                bVar = CBImpressionStateWaitingForCaching;
            } else {
                bVar = CBImpressionStateWaitingForDisplay;
            }
            new com.chartboost.sdk.impl.a(jSONObject, cVar, this.B, bVar, str);
        }
    }

    static void a(Chartboost chartboost, JSONObject jSONObject, String str) {
        chartboost.a(jSONObject, str);
    }

    private void a(JSONObject jSONObject, String str) {
        this.d.a(str, this.f);
    }

    static void a(Chartboost chartboost, com.chartboost.sdk.impl.a aVar) {
        chartboost.b(aVar);
    }

    private void b(com.chartboost.sdk.impl.a aVar) {
        if (aVar.k || getDelegate() == null || getDelegate().shouldDisplayInterstitial(aVar.e)) {
            if (aVar.c == CBImpressionStateCached && this.j.get(aVar.e) == aVar) {
                this.j.remove(aVar.e);
                k kVar = new k("api", "show");
                kVar.a(this.f);
                String strOptString = aVar.a.optString("ad_id");
                if (strOptString != null) {
                    kVar.a("ad_id", strOptString);
                }
                kVar.c(getAppID(), getAppSignature());
                this.h.a(kVar);
            }
            aVar.c = CBImpressionStateWaitingForDisplay;
            a(new com.chartboost.sdk.a$a(aVar));
        }
    }

    static void b(Chartboost chartboost, com.chartboost.sdk.impl.a aVar) {
        chartboost.c(aVar);
    }

    private void c(com.chartboost.sdk.impl.a aVar) {
        boolean z = true;
        if (aVar.k || getDelegate() == null || getDelegate().shouldDisplayMoreApps()) {
            if (aVar == this.k) {
                this.k = null;
            }
            boolean z2 = aVar.c == CBImpressionStateCached;
            aVar.c = CBImpressionStateOther;
            if (getDelegate() != null && !getDelegate().shouldDisplayLoadingViewForMoreApps()) {
                z = false;
            }
            com.chartboost.sdk.a aVarE = e();
            if (aVarE != null) {
                if (aVarE.a() || !z) {
                    if (z) {
                        aVarE.a(false);
                    }
                } else if (!z2 && !aVar.j) {
                    return;
                }
            }
            aVar.c = CBImpressionStateWaitingForDisplay;
            a(new com.chartboost.sdk.a$a(aVar));
        }
    }
}
