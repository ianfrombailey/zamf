package com.flurry.android;

import android.app.KeyguardManager;
import android.content.ActivityNotFoundException;
import android.content.Context;
import android.content.Intent;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.text.TextUtils;
import android.util.Pair;
import android.view.ViewGroup;
import com.flurry.org.apache.avro.io.BinaryDecoder;
import com.flurry.org.apache.avro.io.BinaryEncoder;
import com.flurry.org.apache.avro.io.DecoderFactory;
import com.flurry.org.apache.avro.io.EncoderFactory;
import com.flurry.org.apache.avro.specific.SpecificDatumReader;
import com.flurry.org.apache.avro.specific.SpecificDatumWriter;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import org.apache.http.HttpResponse;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.entity.ByteArrayEntity;
import org.apache.http.params.BasicHttpParams;
import org.apache.http.params.HttpConnectionParams;

public class FlurryAds implements bm {
    private static List<Integer> cr;
    private static DecoderFactory cs;
    private static ag ct;
    static String d = "FlurryAgent";
    private static FlurryAds dc;
    private String aS;
    private String aW;
    private Map<Integer, ByteBuffer> aX;
    private long bb;
    private long bc;
    private volatile float cD;
    private volatile float cE;
    private volatile Map<String, String> cF;
    private cz cG;
    private AdUnit cH;
    private long cI;
    aj cJ;
    private Handler cK;
    dc cL;
    private ICustomAdNetworkHandler cN;
    private final k cO;
    private final bq cP;
    private FlurryAdListener cQ;
    private int cR;
    private Map<String, String> cX;
    private AdUnit cY;
    private bf cZ;
    private w cu;
    private String cz;
    private final Map<String, String> da;
    private final Set<String> db;
    private boolean dd;
    private FlurryUserIdProvider de;
    private boolean cv = false;
    private boolean cw = false;
    private File cx = null;
    private File cy = null;
    private boolean cA = true;
    private volatile String cB = null;
    private volatile String cC = null;
    FlurryFreqCapManager cM = FlurryFreqCapManager.an();
    private volatile List<cz> cS = new CopyOnWriteArrayList();
    private volatile Map<String, cz> cT = new HashMap();
    private volatile List<cz> cU = new ArrayList();
    private volatile List<String> cV = new ArrayList();
    private volatile boolean cW = false;

    static File a(FlurryAds flurryAds) {
        return flurryAds.cx;
    }

    static boolean b(FlurryAds flurryAds) {
        return flurryAds.cv;
    }

    static File c(FlurryAds flurryAds) {
        return flurryAds.cy;
    }

    static boolean d(FlurryAds flurryAds) {
        return flurryAds.cw;
    }

    static boolean j(Context context) {
        return i(context);
    }

    static boolean k(Context context) {
        return h(context);
    }

    FlurryAds() {
        HashMap map = new HashMap();
        map.put("open", "directOpen");
        map.put("expand", "doExpand");
        map.put("collapse", "doCollapse");
        this.da = Collections.unmodifiableMap(map);
        HashSet hashSet = new HashSet();
        hashSet.addAll(Arrays.asList("closeAd", "processRedirect", "nextFrame", "nextAdUnit", "notifyUser"));
        this.db = Collections.unmodifiableSet(hashSet);
        HandlerThread handlerThread = new HandlerThread("FlurryAdThread");
        handlerThread.start();
        this.cK = new Handler(handlerThread.getLooper());
        this.cJ = new aj();
        cr = Arrays.asList(0, 1, 2, 3, 4, 5);
        cs = new DecoderFactory();
        ct = new ag(this);
        this.cu = new w(this);
        this.cL = new dc();
        this.aS = Build.VERSION.RELEASE;
        this.cz = Build.DEVICE;
        this.cF = new HashMap();
        this.cO = new j();
        this.cP = new h();
    }

    static FlurryAds getInstance() {
        if (dc == null) {
            dc = new FlurryAds();
        }
        return dc;
    }

    private synchronized void g(Context context) {
        if (!this.dd) {
            this.cx = context.getFileStreamPath(".flurryadlog." + Integer.toString(FlurryAgent.w().hashCode(), 16));
            this.cy = context.getFileStreamPath(".flurryfreqcap." + Integer.toString(FlurryAgent.w().hashCode(), 16));
            this.cA = a(context, "market://details?id=" + context.getPackageName(), "android.intent.action.VIEW");
            this.cJ.bE = context;
            T();
            com.flurry.android.db.c(d, "Attempting to load FreqCap data");
            V();
            this.dd = true;
        }
    }

    public static boolean getAd(Context context, String str, ViewGroup viewGroup, FlurryAdSize flurryAdSize, long j) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to getAd was null.");
            return false;
        }
        if (str == null) {
            com.flurry.android.db.d(d, "Ad space name passed to getAd was null.");
            return false;
        }
        if (str.length() == 0) {
            com.flurry.android.db.d(d, "Ad space name passed to getAd was empty.");
            return false;
        }
        if (viewGroup == null) {
            com.flurry.android.db.d(d, "ViewGroup passed to getAd was null.");
            return false;
        }
        if (flurryAdSize == null) {
            com.flurry.android.db.d(d, "FlurryAdSize passed to getAd was null.");
            return false;
        }
        getInstance().g(context);
        try {
            return dc.a(context, str, flurryAdSize, viewGroup, j);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
            return false;
        }
    }

    public static void initializeAds(Context context) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to initializeAds was null.");
            return;
        }
        getInstance().g(context);
        try {
            FlurryAds flurryAds = dc;
            com.flurry.android.db.e(d, "Initializing ads -- requesting ads with precaching enabled on the server");
            flurryAds.cK.postDelayed(new cr(flurryAds, context), FlurryAgent.m() ? 0 : 500);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        }
    }

    public static boolean isAdAvailable(Context context, String str, FlurryAdSize flurryAdSize, long j) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to isAdAvailable was null.");
            return false;
        }
        if (str == null) {
            com.flurry.android.db.d(d, "Ad space name passed to isAdAvailable was null.");
            return false;
        }
        if (str.length() == 0) {
            com.flurry.android.db.d(d, "Ad space name passed to isAdAvailable was empty.");
            return false;
        }
        if (flurryAdSize == null) {
            com.flurry.android.db.d(d, "FlurryAdSize passed to isAdAvailable was null.");
            return false;
        }
        getInstance().g(context);
        try {
            return dc.a(context, str, flurryAdSize, j);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
            return false;
        }
    }

    public static void fetchAd(Context context, String str, ViewGroup viewGroup, FlurryAdSize flurryAdSize) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to fetchAd was null.");
            return;
        }
        if (str == null) {
            com.flurry.android.db.d(d, "Ad space name passed to fetchAd was null.");
            return;
        }
        if (str.length() == 0) {
            com.flurry.android.db.d(d, "Ad space name passed to fetchAd was empty.");
            return;
        }
        if (viewGroup == null) {
            com.flurry.android.db.d(d, "ViewGroup passed to fetchAd was null.");
            return;
        }
        if (flurryAdSize == null) {
            com.flurry.android.db.d(d, "FlurryAdSize passed to fetchAd was null.");
            return;
        }
        getInstance().g(context);
        try {
            FlurryAds flurryAds = dc;
            if (flurryAds.i(str) && !h(context)) {
                flurryAds.c(context, str);
            } else if (!h(context)) {
                new bw(flurryAds, context, str, flurryAdSize, viewGroup, true, false).execute(new Void[0]);
            }
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        }
    }

    public static void displayAd(Context context, String str, ViewGroup viewGroup) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to displayAd was null.");
            return;
        }
        if (str == null) {
            com.flurry.android.db.d(d, "Ad space name passed to displayAd was null.");
            return;
        }
        if (str.length() == 0) {
            com.flurry.android.db.d(d, "Ad space name passed to displayAd was empty.");
            return;
        }
        if (viewGroup == null) {
            com.flurry.android.db.d(d, "ViewGroup  passed to displayAd was null.");
            return;
        }
        getInstance().g(context);
        try {
            FlurryAds flurryAds = dc;
            bf bfVarN = flurryAds.n(str);
            if (bfVarN != null) {
                if (flurryAds.cQ != null) {
                    if (bfVarN instanceof at) {
                        flurryAds.cQ.shouldDisplayAd(str.toString(), FlurryAdType.WEB_BANNER);
                    } else {
                        flurryAds.cQ.shouldDisplayAd(str.toString(), FlurryAdType.WEB_TAKEOVER);
                    }
                }
                bfVarN.a(context, viewGroup);
            }
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        }
    }

    public static void removeAd(Context context, String str, ViewGroup viewGroup) {
        if (context == null) {
            com.flurry.android.db.d(d, "Context passed to removeAd was null.");
            return;
        }
        if (str == null) {
            com.flurry.android.db.d(d, "Ad space name passed to removeAd was null.");
            return;
        }
        if (str.length() == 0) {
            com.flurry.android.db.d(d, "Ad space name passed to removeAd was empty.");
            return;
        }
        if (viewGroup == null) {
            com.flurry.android.db.d(d, "ViewGroup passed to removeAd was null.");
            return;
        }
        getInstance().g(context);
        try {
            dc.d(context, str);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        }
    }

    public static void setAdListener(FlurryAdListener flurryAdListener) {
        getInstance().cQ = flurryAdListener;
    }

    public static void setLocation(float f, float f2) {
        getInstance().cD = f;
        getInstance().cE = f2;
    }

    public static void setCustomAdNetworkHandler(ICustomAdNetworkHandler iCustomAdNetworkHandler) {
        if (iCustomAdNetworkHandler == null) {
            com.flurry.android.db.d(d, "ICustomAdNetworkHandler passed to setCustomAdNetworkHandler was null.");
        } else {
            getInstance().cN = iCustomAdNetworkHandler;
        }
    }

    public static void setUserCookies(Map<String, String> map) {
        if (map == null) {
            com.flurry.android.db.d(d, "userCookies Map passed to setUserCookies was null.");
            return;
        }
        FlurryAds flurryAds = getInstance();
        if (map == null || map.size() <= 0) {
            return;
        }
        for (Map.Entry<String, String> entry : map.entrySet()) {
            if (entry.getKey() == null || entry.getValue() == null) {
                com.flurry.android.db.g(d, "User cookie keys and values may not be null.");
            } else {
                flurryAds.cF.put(entry.getKey(), entry.getValue());
            }
        }
    }

    public static void clearUserCookies() {
        getInstance().cF.clear();
    }

    public static void setTargetingKeywords(Map<String, String> map) {
        if (map == null) {
            com.flurry.android.db.d(d, "targetingKeywords Map passed to setTargetingKeywords was null.");
        } else if (map != null) {
            getInstance().cX = map;
        }
    }

    public static void clearTargetingKeywords() {
        getInstance().cX = null;
    }

    public static void setAdServerUrl(String str) {
        getInstance().cB = str;
    }

    public static void setAdLogUrl(String str) {
        getInstance().cC = str;
    }

    final void a(Context context, long j, long j2) {
        this.de = new FlurryUserIdProvider(context);
        this.bb = j;
        this.bc = j2;
        this.cI = 0L;
    }

    final void J() {
        this.cM.ap();
    }

    final void K() {
        P();
    }

    final void b(String str, boolean z) {
        this.cR++;
        if (1 == this.cR && this.cQ != null) {
            this.cQ.onAdOpened(str);
        }
        if (z && this.cQ != null) {
            this.cQ.onApplicationExit(str);
        }
    }

    final void j(String str) {
        this.cR--;
        if (this.cR == 0 && this.cQ != null) {
            this.cQ.onAdClosed(str);
        }
    }

    final long L() {
        return this.bb;
    }

    private static boolean h(Context context) {
        return ((KeyguardManager) context.getSystemService("keyguard")).inKeyguardRestrictedInputMode();
    }

    private static boolean i(Context context) {
        if (context.checkCallingOrSelfPermission("android.permission.ACCESS_NETWORK_STATE") != 0) {
            return true;
        }
        NetworkInfo activeNetworkInfo = ((ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE)).getActiveNetworkInfo();
        boolean z = activeNetworkInfo != null && (activeNetworkInfo.isConnected() || activeNetworkInfo.isRoaming());
        if (!z) {
            com.flurry.android.db.g(d, "No connectivity found.");
            return z;
        }
        return z;
    }

    static String w() {
        return FlurryAgent.w();
    }

    final synchronized long M() {
        long jElapsedRealtime = SystemClock.elapsedRealtime() - this.bc;
        if (jElapsedRealtime <= this.cI) {
            jElapsedRealtime = this.cI + 1;
            this.cI = jElapsedRealtime;
        }
        this.cI = jElapsedRealtime;
        return this.cI;
    }

    final void k(String str) {
        this.aW = str;
    }

    final void b(Map<Integer, ByteBuffer> map) {
        this.aX = map;
    }

    final void d(List<cz> list) {
        this.cU = list;
    }

    final String getPhoneId() {
        return this.aW;
    }

    private Map<CharSequence, CharSequence> N() {
        HashMap map = new HashMap();
        for (Map.Entry<String, String> entry : this.cX.entrySet()) {
            String key = entry.getKey();
            String value = entry.getValue();
            if (key == null) {
                key = "";
            }
            if (value == null) {
                value = "";
            }
            map.put(key, value);
        }
        return map;
    }

    public static void enableTestAds(boolean z) {
        getInstance().cW = z;
    }

    final synchronized void a(cz czVar) {
        if (this.cS.size() < 32767) {
            this.cS.add(czVar);
            this.cT.put(czVar.at(), czVar);
        }
    }

    final boolean a(Context context, String str, FlurryAdSize flurryAdSize, ViewGroup viewGroup, long j) {
        if (!i(str)) {
            if (i(context) && !h(context)) {
                bw bwVar = new bw(this, context, str, flurryAdSize, viewGroup, j == 0, j == 0);
                bwVar.execute(new Void[0]);
                if (j > 0) {
                    try {
                        bwVar.get(j, TimeUnit.MILLISECONDS);
                        if (i(str)) {
                            return a(context, str, viewGroup);
                        }
                    } catch (InterruptedException e) {
                        e.printStackTrace();
                        return false;
                    } catch (ExecutionException e2) {
                        e2.printStackTrace();
                        return false;
                    } catch (TimeoutException e3) {
                        return false;
                    }
                }
            } else if (!i(context) && this.cQ != null) {
                this.cQ.spaceDidFailToReceiveAd(str.toString());
            }
            return false;
        }
        if (!h(context)) {
            return a(context, str, viewGroup);
        }
        return false;
    }

    final void c(Context context, String str) {
        AdUnit adUnitL = l(str);
        if (adUnitL == null) {
            if (this.cQ != null) {
                this.cQ.spaceDidFailToReceiveAd(str.toString());
            }
        } else {
            this.cZ = null;
            this.cL.a(str, a(context, adUnitL));
            if (this.cQ != null) {
                this.cQ.spaceDidReceiveAd(str.toString());
            }
        }
    }

    final boolean a(Context context, String str, ViewGroup viewGroup) {
        c(context, str);
        if (n(str) == null) {
            return false;
        }
        displayAd(context, str, viewGroup);
        return true;
    }

    final void d(Context context, String str) {
        String str2 = "_removeAd(context = " + context + ", adSpaceName = " + str + ")";
        ac acVarA = this.cL.A(str);
        if (acVarA == null) {
            o(str);
            return;
        }
        acVarA.stop();
        ViewGroup viewGroupH = acVarA.h();
        if (viewGroupH != null) {
            acVarA.removeAllViews();
            viewGroupH.removeView(acVarA);
        }
        o(str);
        this.cL.B(str);
    }

    static boolean a(Context context, String str, String str2) {
        Intent intent = new Intent(str2);
        intent.setData(Uri.parse(str));
        return bd.a(context, intent);
    }

    final boolean a(Context context, Intent intent, String str) {
        boolean zEquals;
        Intent intent2;
        if (context == null || intent == null || str == null || !bd.a(context, intent)) {
            return false;
        }
        if (context == null || intent == null) {
            zEquals = false;
        } else {
            zEquals = context.getPackageName().equals(intent.resolveActivity(context.getPackageManager()).getPackageName());
        }
        if (zEquals) {
            intent2 = new Intent(intent);
        } else {
            intent2 = new Intent(context, FlurryFullscreenTakeoverActivity.class);
            intent2.putExtra("targetIntent", intent);
        }
        if (intent2 != null) {
            intent2.putExtra("adSpaceName", str);
        }
        try {
            context.startActivity(intent2);
            return true;
        } catch (ActivityNotFoundException e) {
            com.flurry.android.db.b(d, "Cannot launch Activity", e);
            return false;
        }
    }

    final boolean b(Context context, String str, String str2) {
        return a(context, new Intent("android.intent.action.VIEW").setData(Uri.parse(str)), str2);
    }

    final Map<String, String> O() {
        Map<String, String> map = this.cF;
        if (this.de != null) {
            FlurryUserIdProvider flurryUserIdProvider = this.de;
            String string = flurryUserIdProvider.mContext == null ? "" : flurryUserIdProvider.mContext.getSharedPreferences("FLURRY_SHARED_PREFERENCES", 0).getString("flurry_last_user_id", "");
            if (!TextUtils.isEmpty(string)) {
                map.put("appCloudUserId", string);
            }
        }
        return map;
    }

    final void a(Context context, String str, AdUnit adUnit) {
        if (str.startsWith("market://details?id=")) {
            String string = adUnit.getAdSpace().toString();
            if (this.cA) {
                if (!b(context, str, string)) {
                    com.flurry.android.db.d(d, "Cannot launch Google Play url " + str);
                    return;
                }
                return;
            } else {
                b(context, "https://market.android.com/details?id=" + str.substring("market://details?id=".length()), string);
                return;
            }
        }
        com.flurry.android.db.g(d, "Unexpected Google Play url scheme: " + str);
    }

    private void a(Context context, String str, boolean z, AdUnit adUnit) {
        this.cK.post(new cu(this, str, adUnit, context, z));
    }

    static boolean e(Context context, String str) {
        for (int i = 0; i < 5; i++) {
            if (i(context) && !h(context)) {
                HttpResponse httpResponseA = bd.a(str, 10000, 15000, true);
                if (httpResponseA != null && httpResponseA.getStatusLine().getStatusCode() == 200) {
                    String str2 = "URL hit succeeded for: " + str;
                    return true;
                }
            } else {
                try {
                    Thread.sleep(100L);
                } catch (InterruptedException e) {
                    e.getMessage();
                }
            }
        }
        return false;
    }

    private String a(cz czVar, AdUnit adUnit, af afVar, String str) {
        Pattern patternCompile = Pattern.compile(".*?(%\\{\\w+\\}).*?");
        Matcher matcher = patternCompile.matcher(str);
        while (matcher.matches()) {
            str = this.cu.a(czVar, adUnit, str, matcher.group(1));
            matcher = patternCompile.matcher(str);
        }
        return str;
    }

    private synchronized void a(SdkLogResponse sdkLogResponse) {
        if (sdkLogResponse.getResult().toString().equals("success")) {
            this.cS.removeAll(this.cU);
        }
    }

    private boolean a(Context context, String str, FlurryAdSize flurryAdSize, long j) {
        if (i(str)) {
            return true;
        }
        bw bwVar = new bw(this, context, str, flurryAdSize, null, false, false);
        bwVar.execute(new Void[0]);
        try {
            bwVar.get(j, TimeUnit.MILLISECONDS);
            return i(str);
        } catch (InterruptedException e) {
            e.printStackTrace();
            return false;
        } catch (ExecutionException e2) {
            e2.printStackTrace();
            return false;
        } catch (TimeoutException e3) {
            return false;
        }
    }

    private AdUnit l(String str) {
        return this.cJ.h(str);
    }

    private synchronized void P() {
        this.cK.post(new cq(this));
    }

    final void m(String str) {
        byte[] bArrQ = Q();
        if (bArrQ != null) {
            b(bArrQ, str);
        }
    }

    private byte[] Q() {
        List<AdReportedId> listR = R();
        synchronized (this.cS) {
            List<SdkAdLog> listA = ct.a(this.cS);
            if (listA.size() == 0) {
                return null;
            }
            SdkLogRequest sdkLogRequestBuild = SdkLogRequest.aa().setApiKey(FlurryAgent.w()).setAdReportedIds(listR).setSdkAdLogs(listA).setTestDevice(false).setAgentTimestamp(System.currentTimeMillis()).build();
            String str = "Got ad log request:" + sdkLogRequestBuild.toString();
            SpecificDatumWriter specificDatumWriter = new SpecificDatumWriter(SdkLogRequest.class);
            ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
            BinaryEncoder binaryEncoderDirectBinaryEncoder = EncoderFactory.get().directBinaryEncoder(byteArrayOutputStream, null);
            try {
                specificDatumWriter.write(sdkLogRequestBuild, binaryEncoderDirectBinaryEncoder);
                binaryEncoderDirectBinaryEncoder.flush();
                return byteArrayOutputStream.toByteArray();
            } catch (IOException e) {
                String str2 = "Error generating adlog request" + e.getMessage();
                return null;
            }
        }
    }

    private List<AdReportedId> R() {
        ArrayList arrayList = new ArrayList();
        arrayList.add(AdReportedId.aq().setId(ByteBuffer.wrap(this.aW.getBytes())).setType(0).build());
        for (Map.Entry<Integer, ByteBuffer> entry : this.aX.entrySet()) {
            arrayList.add(AdReportedId.aq().setId(entry.getValue()).setType(entry.getKey().intValue()).build());
        }
        return arrayList;
    }

    private byte[] a(String str, int i, int i2, int i3, int i4, boolean z, FlurryAdSize flurryAdSize) {
        List<AdReportedId> listR = R();
        ArrayList arrayList = new ArrayList();
        for (FlurryFreqCapInfo flurryFreqCapInfo : this.cM.ao()) {
            arrayList.add(FrequencyCapInfo.ak().setIdHash(flurryFreqCapInfo.getIdHash()).setExpirationTime(flurryFreqCapInfo.getExpirationTime()).setNewCap(flurryFreqCapInfo.getNewCap()).setPreviousCap(flurryFreqCapInfo.getPreviousCap()).setPreviousCapType(flurryFreqCapInfo.getPreviousCapType()).setServeTime(flurryFreqCapInfo.getServeTime()).setViews(flurryFreqCapInfo.getViews()).build());
        }
        AdRequest adRequestBuild = AdRequest.ab().setApiKey(FlurryAgent.w()).setAdSpaceName("").setBindings(cr).setAdReportedIds(listR).setLocation(Location.as().setLat(this.cD).setLon(this.cE).build()).setTestDevice(this.cW).setAgentVersion(Integer.toString(FlurryAgent.getAgentVersion())).setSessionId(this.bb).setAdViewContainer(AdViewContainer.A().setScreenHeight(i4).setScreenWidth(i3).setViewHeight(i2).setViewWidth(i).build()).setLocale(FlurryAgent.getLocale()).setTimezone(FlurryAgent.x()).setOsVersion(this.aS).setDevicePlatform(this.cz).setCanDoSKAppStore(false).setNetworkStatus(1).setFrequencyCapInfos(arrayList).build();
        if (z) {
            adRequestBuild.a(Boolean.valueOf(z));
        } else {
            adRequestBuild.b(str);
        }
        if (flurryAdSize != null) {
            adRequestBuild.a(TestAds.al().setAdspacePlacement(flurryAdSize.getValue()).build());
        }
        if (this.cX != null) {
            adRequestBuild.c(N());
        }
        String str2 = "Got ad request: " + adRequestBuild;
        SpecificDatumWriter specificDatumWriter = new SpecificDatumWriter(AdRequest.class);
        ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
        BinaryEncoder binaryEncoderDirectBinaryEncoder = EncoderFactory.get().directBinaryEncoder(byteArrayOutputStream, null);
        try {
            specificDatumWriter.write(adRequestBuild, binaryEncoderDirectBinaryEncoder);
            binaryEncoderDirectBinaryEncoder.flush();
            return byteArrayOutputStream.toByteArray();
        } catch (IOException e) {
            e.getMessage();
            return new byte[0];
        }
    }

    private boolean b(byte[] bArr, String str) {
        String str2;
        String string;
        String str3;
        if (str == null) {
            return false;
        }
        if (str.equals("/v5/getAds.do")) {
            StringBuilder sb = new StringBuilder();
            if (this.cB != null) {
                str3 = this.cB;
            } else {
                str3 = FlurryAgent.getUseHttps() ? "https://ads.flurry.com" : "http://ads.flurry.com";
            }
            string = sb.append(str3).append(str).toString();
        } else {
            StringBuilder sb2 = new StringBuilder();
            if (this.cC != null) {
                str2 = this.cC;
            } else {
                str2 = FlurryAgent.getUseHttps() ? "https://adlog.flurry.com" : "http://adlog.flurry.com";
            }
            string = sb2.append(str2).append(str).toString();
        }
        byte[] bArrC = c(bArr, string);
        if (bArrC != null) {
            try {
                if (str.equals("/postAdLog.do")) {
                    c(bArrC);
                }
            } catch (IOException e) {
                com.flurry.android.db.d(d, "IOException: " + e.toString());
            }
        }
        return true;
    }

    private byte[] c(byte[] bArr, String str) {
        ByteArrayEntity byteArrayEntity = new ByteArrayEntity(bArr);
        byteArrayEntity.setContentType("avro/binary");
        HttpPost httpPost = new HttpPost(str);
        httpPost.setEntity(byteArrayEntity);
        httpPost.setHeader("accept", "avro/binary");
        httpPost.setHeader("FM-Checksum", Integer.toString(b(bArr)));
        BasicHttpParams basicHttpParams = new BasicHttpParams();
        HttpConnectionParams.setConnectionTimeout(basicHttpParams, 10000);
        HttpConnectionParams.setSoTimeout(basicHttpParams, 15000);
        httpPost.getParams().setBooleanParameter("http.protocol.expect-continue", false);
        try {
            HttpResponse httpResponseExecute = cn.a(basicHttpParams).execute(httpPost);
            int statusCode = httpResponseExecute.getStatusLine().getStatusCode();
            if (statusCode == 200 && httpResponseExecute.getEntity() != null && httpResponseExecute.getEntity().getContentLength() != 0) {
                com.flurry.android.db.e(d, "Request successful");
                byte[] bArrA = a(httpResponseExecute.getEntity().getContent());
                byteArrayEntity.consumeContent();
                String string = Integer.toString(b(bArrA));
                if (!httpResponseExecute.containsHeader("FM-Checksum") || httpResponseExecute.getFirstHeader("FM-Checksum").getValue().equals(string)) {
                    return bArrA;
                }
            } else {
                com.flurry.android.db.d(d, "Request to url = " + str + " failed with HTTP = " + statusCode);
            }
        } catch (IOException e) {
            com.flurry.android.db.b(d, "Request to url = " + str + " failed with IOException = " + e.toString(), e);
        }
        return null;
    }

    private static byte[] a(InputStream inputStream) throws IOException {
        ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
        byte[] bArr = new byte[128];
        while (true) {
            int i = inputStream.read(bArr);
            if (i != -1) {
                byteArrayOutputStream.write(bArr, 0, i);
            } else {
                return byteArrayOutputStream.toByteArray();
            }
        }
    }

    private static <A extends SpecificRecordBase> A a(byte[] bArr, Class<A> cls) {
        try {
            return (A) new SpecificDatumReader(cls).read(null, cs.binaryDecoder(new ByteArrayInputStream(bArr), (BinaryDecoder) null));
        } catch (IOException e) {
            String str = "IOException in parseAvroBinary:" + e.getMessage();
            String str2 = "IOException in parseAvroBinary: bytes = " + bArr + " type = " + cls.getSimpleName();
            return null;
        } catch (ClassCastException e2) {
            String str3 = "ClassCastException in parseAvroBinary:" + e2.getMessage();
            String str4 = "ClassCastException in parseAvroBinary: bytes = " + bArr + " type = " + cls.getSimpleName();
            return null;
        }
    }

    private static int b(byte[] bArr) {
        CrcMessageDigest crcMessageDigest = new CrcMessageDigest();
        crcMessageDigest.update(bArr);
        return crcMessageDigest.getChecksum();
    }

    private void c(byte[] bArr) throws IOException {
        SdkLogResponse sdkLogResponse = (SdkLogResponse) a(bArr, SdkLogResponse.class);
        if (sdkLogResponse != null) {
            String str = "Got ad log response: " + sdkLogResponse;
            if (sdkLogResponse.getResult().toString().equals("success")) {
                a(sdkLogResponse);
                return;
            }
            Iterator<CharSequence> it = sdkLogResponse.getErrors().iterator();
            while (it.hasNext()) {
                com.flurry.android.db.d(d, it.next().toString());
            }
        }
    }

    final synchronized void S() {
        DataOutputStream dataOutputStream = null;
        try {
            if (!com.flurry.android.bc.b(this.cx)) {
                return;
            }
            dataOutputStream = new DataOutputStream(new FileOutputStream(this.cx));
            dataOutputStream.writeShort(46586);
            synchronized (this.cS) {
                a(this.cS, dataOutputStream);
            }
            dataOutputStream.writeShort(0);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        } finally {
            bd.a(dataOutputStream);
        }
    }

    private synchronized void T() {
        new cm(this).execute(new Void[0]);
    }

    final synchronized void b(DataInputStream dataInputStream) throws IOException {
        while (dataInputStream.readUnsignedShort() != 0) {
            synchronized (this.cS) {
                this.cS.add(new cz(dataInputStream));
            }
        }
        this.cv = true;
    }

    private synchronized void a(List<cz> list, DataOutputStream dataOutputStream) {
        int size = list.size();
        for (int i = 0; i < size; i++) {
            try {
                list.get(i).a(dataOutputStream);
            } catch (IOException e) {
                com.flurry.android.db.c(d, "unable to convert adLog to byte[]: " + list.get(i).at());
            }
        }
    }

    final synchronized void U() {
        this.cM.ap();
        DataOutputStream dataOutputStream = null;
        try {
            if (!com.flurry.android.bc.b(this.cy)) {
                return;
            }
            dataOutputStream = new DataOutputStream(new FileOutputStream(this.cy));
            synchronized (this.cM) {
                a(this.cM, dataOutputStream);
            }
            dataOutputStream.writeShort(0);
        } catch (Throwable th) {
            com.flurry.android.db.b(d, "", th);
        } finally {
            bd.a(dataOutputStream);
        }
    }

    private synchronized void V() {
        new co(this).execute(new Void[0]);
    }

    final synchronized void c(DataInputStream dataInputStream) throws IOException {
        while (dataInputStream.readShort() != 0) {
            synchronized (this.cM) {
                this.cM.a(new FlurryFreqCapInfo(dataInputStream));
            }
        }
        this.cw = true;
    }

    private synchronized void a(FlurryFreqCapManager flurryFreqCapManager, DataOutputStream dataOutputStream) {
        for (FlurryFreqCapInfo flurryFreqCapInfo : flurryFreqCapManager.ao()) {
            try {
                dataOutputStream.writeShort(1);
                flurryFreqCapInfo.a(dataOutputStream);
            } catch (IOException e) {
                com.flurry.android.db.c(d, "unable to convert freqCap to byte[]: " + flurryFreqCapInfo.getIdHash());
            }
        }
    }

    final synchronized cz a(cz czVar, String str, boolean z, Map<String, String> map) {
        String str2 = "changeAdState(" + czVar + ", " + str + ", " + z + ", " + map + ")";
        synchronized (czVar) {
            if (!this.cS.contains(czVar)) {
                this.cS.add(czVar);
                String str3 = "changeAdState added adLog = " + czVar;
            }
            czVar.a(a(str, z, map));
        }
        return czVar;
    }

    private synchronized bu a(String str, boolean z, Map<String, String> map) {
        return new bu(str, z, M(), map);
    }

    final void b(cz czVar) {
        this.cG = czVar;
    }

    final cz W() {
        return this.cG;
    }

    final void a(AdUnit adUnit) {
        this.cH = adUnit;
    }

    final AdUnit X() {
        return this.cH;
    }

    private static List<af> a(AdFrame adFrame, cw cwVar) {
        ArrayList arrayList = new ArrayList();
        List<Callback> callbacks = adFrame.getCallbacks();
        String str = cwVar.eW;
        for (Callback callback : callbacks) {
            if (callback.getEvent().toString().equals(str)) {
                for (CharSequence charSequence : callback.getActions()) {
                    HashMap map = new HashMap();
                    String string = charSequence.toString();
                    int iIndexOf = string.indexOf(63);
                    if (iIndexOf != -1) {
                        String strSubstring = string.substring(0, iIndexOf);
                        String strSubstring2 = string.substring(iIndexOf + 1);
                        if (strSubstring2.contains("%{eventParams}")) {
                            strSubstring2 = strSubstring2.replace("%{eventParams}", "");
                            map.putAll(cwVar.bv);
                        }
                        map.putAll(bd.t(strSubstring2));
                        string = strSubstring;
                    }
                    arrayList.add(new af(string, map, cwVar));
                }
            }
        }
        return arrayList;
    }

    public void onEvent(cw cwVar, bm bmVar, int i) {
        af afVar;
        boolean z;
        String str = "onEvent:event=" + cwVar.eW + ",params=" + cwVar.bv;
        List<af> listA = a(cwVar.M.getAdFrames().get(cwVar.eX), cwVar);
        if (listA.isEmpty()) {
            for (Map.Entry<String, String> entry : this.da.entrySet()) {
                if (entry.getKey().equals(cwVar.eW)) {
                    listA.add(new af(entry.getValue(), cwVar.bv, cwVar));
                }
            }
        }
        if (cwVar.eW.equals("adWillClose")) {
            Iterator<af> it = listA.iterator();
            while (true) {
                if (!it.hasNext()) {
                    z = false;
                    break;
                }
                if (this.db.contains(it.next().bu)) {
                    z = true;
                    break;
                }
            }
            if (!z) {
                listA.add(new af("closeAd", Collections.emptyMap(), cwVar));
            }
        }
        if (cwVar.eW.equals("renderFailed") && this.cQ != null) {
            this.cQ.onRenderFailed(cwVar.M.getAdSpace().toString());
        }
        if (cwVar.eW.equals("clicked") && this.cQ != null) {
            this.cQ.onAdClicked(cwVar.M.getAdSpace().toString());
        }
        if (cwVar.eW.equals("videoCompleted") && this.cQ != null) {
            this.cQ.onVideoCompleted(cwVar.M.getAdSpace().toString());
        }
        af afVar2 = null;
        for (af afVar3 : listA) {
            if (afVar3.bu.equals("logEvent")) {
                afVar3.bv.put("__sendToServer", "true");
                afVar = afVar3;
            } else {
                afVar = afVar2;
            }
            if (afVar3.bu.equals("loadAdComponents")) {
                for (Map.Entry<String, String> entry2 : afVar3.bw.bv.entrySet()) {
                    afVar3.bv.put(entry2.getKey().toString(), entry2.getValue().toString());
                }
            }
            com.flurry.android.db.f(d, afVar3.toString());
            bmVar.performAction$3deb3ec3(afVar3, this, i + 1);
            afVar2 = afVar;
        }
        if (afVar2 == null) {
            HashMap map = new HashMap();
            map.put("__sendToServer", "false");
            af afVar4 = new af("logEvent", map, cwVar);
            bmVar.performAction$3deb3ec3(afVar4, this, i + 1);
            com.flurry.android.db.f(d, afVar4.toString());
        }
    }

    @Override
    public void performAction$3deb3ec3(af afVar, FlurryAds flurryAds, int i) {
        long j;
        String str;
        int i2;
        boolean zEquals = false;
        String str2 = "performAction:action=" + afVar.bu + ",params=" + afVar.bv + ",triggering event=" + afVar.bw.eW;
        String str3 = afVar.bu;
        Context context = afVar.bw.J;
        cz czVar = afVar.bw.L;
        AdUnit adUnit = afVar.bw.M;
        String string = adUnit.getAdSpace().toString();
        if (i > 10) {
            String str4 = "Maximum depth for event/action loop exceeded when performing action:" + str3 + "," + afVar.bv + ",triggered by:" + afVar.bw.eW;
            return;
        }
        if (str3.equals("directOpen")) {
            if (afVar.bv.containsKey("url")) {
                String str5 = afVar.bv.get("url");
                if (str5.startsWith("market://")) {
                    a(context, str5, adUnit);
                    return;
                }
                if ("true".equals(afVar.bv.get("native"))) {
                    b(context, a(czVar, adUnit, afVar, str5), string);
                    return;
                }
                Intent intent = new Intent(context, FlurryFullscreenTakeoverActivity.class);
                intent.putExtra("url", str5);
                if (bd.a(context, intent)) {
                    a(context, intent, string);
                    return;
                } else {
                    com.flurry.android.db.g(d, "Can't start FlurryFullscreenTakeoverActivity, was it declared in the manifest? Falling back to default browser");
                    b(context, str5, string);
                    return;
                }
            }
            com.flurry.android.db.d(d, "failed to perform directOpen action: no url in " + afVar.bw.eW);
            return;
        }
        if (str3.equals("delete")) {
            if (afVar.bv.containsKey("count")) {
                String str6 = afVar.bv.get("count");
                try {
                    i2 = Integer.parseInt(str6);
                } catch (NumberFormatException e) {
                    String str7 = "caught NumberFormatException with count parameter in deleteAds:" + str6;
                    i2 = -1;
                }
                this.cJ.a(string, i2);
                return;
            }
            if (afVar.bv.containsKey("groupId")) {
                this.cJ.b(string, afVar.bv.get("groupId"));
                return;
            }
            return;
        }
        if (str3.equals("processRedirect")) {
            if (afVar.bv.containsKey("url")) {
                String str8 = afVar.bv.get("url");
                if ("true".equals(afVar.bv.get("native"))) {
                    b(context, a(czVar, adUnit, afVar, str8), string);
                    return;
                }
                if (str8.startsWith("http")) {
                    String strA = a(czVar, adUnit, afVar, str8);
                    try {
                        str = (String) new ab(this, context, strA).execute(new Void[0]).get();
                    } catch (InterruptedException e2) {
                        e2.printStackTrace();
                        str = "";
                    } catch (ExecutionException e3) {
                        e3.printStackTrace();
                        str = "";
                    }
                    if (str != null) {
                        a(context, str, true, adUnit);
                        return;
                    } else {
                        com.flurry.android.db.g(d, "Redirect URL could not be found for: " + strA);
                        return;
                    }
                }
                a(context, str8, false, adUnit);
                return;
            }
            return;
        }
        if (str3.equals("verifyUrl")) {
            if (afVar.bv.containsKey("url")) {
                Intent launchIntentForPackage = context.getPackageManager().getLaunchIntentForPackage(afVar.bv.get("url"));
                flurryAds.onEvent(new cw(launchIntentForPackage != null && bd.a(context, launchIntentForPackage) ? "urlVerified" : "urlNotVerified", Collections.emptyMap(), afVar.bw.J, adUnit, czVar, afVar.bw.eX), this, i + 1);
                return;
            }
            return;
        }
        if (str3.equals("launchPackage")) {
            if (afVar.bv.containsKey("package")) {
                String str9 = afVar.bv.get("package");
                Intent launchIntentForPackage2 = context.getPackageManager().getLaunchIntentForPackage(str9);
                if (launchIntentForPackage2 == null || !bd.a(context, launchIntentForPackage2)) {
                    a(context, "https://play.google.com/store/apps/details?id=" + str9, false, adUnit);
                    return;
                } else {
                    a(context, launchIntentForPackage2, adUnit.getAdSpace().toString());
                    return;
                }
            }
            return;
        }
        if (str3.equals("sendUrlAsync")) {
            if (afVar.bv.containsKey("url")) {
                String strA2 = a(czVar, adUnit, afVar, afVar.bv.get("url"));
                String str10 = "url after is: " + strA2;
                this.cK.post(new ct(this, context, strA2));
                return;
            }
            return;
        }
        if (str3.equals("sendAdLogs")) {
            P();
            return;
        }
        if (str3.equals("logEvent")) {
            boolean z = afVar.bv.containsKey("__sendToServer") && afVar.bv.get("__sendToServer").equals("true");
            afVar.bv.remove("__sendToServer");
            a(afVar.bw.L, afVar.bw.eW, z, afVar.bv);
            return;
        }
        if (!str3.equals("nextFrame")) {
            if (str3.equals("nextAdUnit")) {
                ac acVarA = this.cL.A(string);
                if (acVarA != null && afVar.bv.containsKey("delay")) {
                    int i3 = afVar.bw.eX;
                    if (adUnit != null && adUnit.getAdFrames().size() > 0) {
                        zEquals = adUnit.getAdFrames().get(i3).getAdSpaceLayout().getFormat().toString().equals("banner");
                    }
                    if (zEquals) {
                        try {
                            j = Long.parseLong(afVar.bv.get("delay"));
                        } catch (NumberFormatException e4) {
                            String str11 = "caught NumberFormatException with delay parameter in nextAdUnit:" + afVar.bv.get("delay");
                            j = 30;
                        }
                        acVarA.a(j * 1000);
                        return;
                    }
                }
                if (acVarA != null) {
                    acVarA.post(new cp(this, context, string, acVarA));
                    return;
                } else if (afVar.bw.eW.equals("renderFailed")) {
                    c(context, string);
                    return;
                } else {
                    this.cY = l(string);
                    a(context, this.cY);
                    return;
                }
            }
            if (str3.equals("checkCap")) {
                if (afVar.bv.containsKey("idHash")) {
                    String str12 = afVar.bv.get("idHash");
                    FlurryFreqCapInfo flurryFreqCapInfoY = this.cM.y(str12);
                    String str13 = "capNotExhausted";
                    if (flurryFreqCapInfoY != null && FlurryFreqCapManager.d(flurryFreqCapInfoY.getExpirationTime())) {
                        com.flurry.android.db.f(d, "Discarding expired frequency cap info for idHash=" + str12);
                        this.cM.z(str12);
                        flurryFreqCapInfoY = null;
                    }
                    if (flurryFreqCapInfoY != null && flurryFreqCapInfoY.getViews() >= flurryFreqCapInfoY.getNewCap()) {
                        com.flurry.android.db.f(d, "Frequency cap exhausted for idHash=" + str12);
                        str13 = "capExhausted";
                    }
                    flurryAds.onEvent(new cw(str13, Collections.emptyMap(), afVar.bw.J, adUnit, czVar, afVar.bw.eX), this, i + 1);
                    return;
                }
                return;
            }
            if (str3.equals("updateViewCount")) {
                if (afVar.bv.containsKey("idHash")) {
                    FlurryFreqCapInfo flurryFreqCapInfoY2 = this.cM.y(afVar.bv.get("idHash"));
                    if (flurryFreqCapInfoY2 != null) {
                        flurryFreqCapInfoY2.updateViews();
                        com.flurry.android.db.f(d, "updateViewCount:idHash=" + flurryFreqCapInfoY2.getIdHash() + ",newCap=" + flurryFreqCapInfoY2.getNewCap() + ",prevCap=" + flurryFreqCapInfoY2.getPreviousCap() + ",views=" + flurryFreqCapInfoY2.getViews());
                        if (flurryFreqCapInfoY2.getViews() > flurryFreqCapInfoY2.getNewCap()) {
                            String str14 = "FlurryAdAction: !! rendering a capped object: " + flurryFreqCapInfoY2.getIdHash();
                            return;
                        }
                        return;
                    }
                    return;
                }
                return;
            }
            String str15 = "Unknown action:" + str3 + ",triggered by:" + afVar.bw.eW;
        }
    }

    private bf a(Context context, AdUnit adUnit) {
        AdNetworkView adFromNetwork;
        this.cY = adUnit;
        if (adUnit == null) {
            return null;
        }
        List<AdFrame> adFrames = adUnit.getAdFrames();
        if (adFrames.size() <= 0) {
            return null;
        }
        AdFrame adFrame = adFrames.get(0);
        int iIntValue = adFrame.getBinding().intValue();
        String string = adFrame.getContent().toString();
        String string2 = adFrame.getAdSpaceLayout().getFormat().toString();
        String string3 = adFrame.getAdGuid().toString();
        cz czVarA = this.cT.get(string3);
        if (czVarA == null) {
            czVarA = com.flurry.android.cx.a(this, string3);
        }
        cz czVarA2 = a(czVarA, "requested", true, (Map<String, String>) null);
        onEvent(new cw("filled", Collections.emptyMap(), context, adUnit, czVarA2, 0), this, 1);
        AdCreative adCreativeB = com.flurry.android.cx.b(adFrame.getAdSpaceLayout());
        if (this.cY != null && this.cY == adUnit) {
            this.cZ = null;
            ICustomAdNetworkHandler iCustomAdNetworkHandler = this.cN;
            if (iIntValue == 4 && iCustomAdNetworkHandler != null && (adFromNetwork = iCustomAdNetworkHandler.getAdFromNetwork(context, adCreativeB, string)) != null) {
                adFromNetwork.K = this;
                adFromNetwork.L = czVarA2;
                adFromNetwork.N = 0;
                adFromNetwork.M = adUnit;
                this.cZ = new at(adFromNetwork, adUnit);
            } else if (string2.equals("takeover")) {
                this.cG = czVarA2;
                this.cH = adUnit;
                ao aoVarA = this.cP.a(context, this, czVarA2, adUnit);
                if (aoVarA != null) {
                    this.cZ = new cb(aoVarA, adUnit);
                }
            } else {
                p pVarB = this.cO.b(context, this, czVarA2, adUnit);
                if (pVarB != null) {
                    this.cZ = new at(pVarB, adUnit);
                }
            }
        }
        return this.cZ;
    }

    final List<AdUnit> a(Context context, String str, ViewGroup viewGroup, boolean z, FlurryAdSize flurryAdSize) {
        Pair pairCreate;
        String str2;
        this.cM.ap();
        int iN = bd.n(context);
        int iO = bd.o(context);
        switch (context.getResources().getConfiguration().orientation) {
            case 2:
                pairCreate = Pair.create(Integer.valueOf(iO), Integer.valueOf(iN));
                break;
            default:
                pairCreate = Pair.create(Integer.valueOf(iN), Integer.valueOf(iO));
                break;
        }
        int iIntValue = ((Integer) pairCreate.first).intValue();
        int iIntValue2 = ((Integer) pairCreate.second).intValue();
        Pair pairCreate2 = Pair.create(Integer.valueOf(bd.n(context)), Integer.valueOf(bd.o(context)));
        int iIntValue3 = ((Integer) pairCreate2.first).intValue();
        int iIntValue4 = ((Integer) pairCreate2.second).intValue();
        if (flurryAdSize.equals(FlurryAdSize.BANNER_BOTTOM) || flurryAdSize.equals(FlurryAdSize.BANNER_TOP)) {
            if (viewGroup != null && viewGroup.getHeight() > 0) {
                iIntValue4 = bd.a(context, viewGroup.getHeight());
            }
            if (viewGroup != null && viewGroup.getWidth() > 0) {
                iIntValue3 = bd.a(context, viewGroup.getWidth());
            }
        }
        byte[] bArrA = a(str, iIntValue3, iIntValue4, iIntValue, iIntValue2, z, flurryAdSize);
        if (bArrA == null || bArrA.length < 1) {
            return Collections.emptyList();
        }
        if (this.cB != null) {
            str2 = this.cB + "/v5/getAds.do";
        } else {
            str2 = FlurryAgent.getUseHttps() ? "https://ads.flurry.com/v5/getAds.do" : "http://ads.flurry.com/v5/getAds.do";
        }
        byte[] bArrC = c(bArrA, str2);
        if (bArrC == null || bArrC.length < 1) {
            return Collections.emptyList();
        }
        AdResponse adResponse = (AdResponse) a(bArrC, AdResponse.class);
        if (adResponse == null) {
            return Collections.emptyList();
        }
        String str3 = "Got ad response: " + adResponse;
        if (adResponse.getErrors().size() > 0) {
            com.flurry.android.db.d(d, "Ad server responded with the following error(s):");
            Iterator<CharSequence> it = adResponse.getErrors().iterator();
            while (it.hasNext()) {
                com.flurry.android.db.d(d, it.next().toString());
            }
            return Collections.emptyList();
        }
        if (!TextUtils.isEmpty(str) && (adResponse.getAdUnits() == null || adResponse.getAdUnits().size() == 0)) {
            com.flurry.android.db.d(d, "Ad server responded but sent no ad units.");
            return Collections.emptyList();
        }
        return adResponse.getAdUnits();
    }

    final void e(List<AdUnit> list) {
        this.cJ.b(list);
    }

    private boolean i(String str) {
        return this.cJ.i(str);
    }

    private bf n(String str) {
        return this.cL.n(str);
    }

    private void o(String str) {
        this.cL.o(str);
    }
}
