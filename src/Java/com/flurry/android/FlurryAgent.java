package com.flurry.android;

import android.app.Activity;
import android.content.Context;
import android.content.pm.PackageInfo;
import android.location.Criteria;
import android.location.LocationListener;
import android.location.LocationManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.Settings;
import android.telephony.TelephonyManager;
import android.util.Log;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.URLDecoder;
import java.nio.ByteBuffer;
import java.security.DigestOutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Date;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.TimeZone;
import java.util.WeakHashMap;
import java.util.concurrent.atomic.AtomicInteger;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.entity.ByteArrayEntity;
import org.apache.http.params.BasicHttpParams;
import org.apache.http.params.HttpConnectionParams;

public final class FlurryAgent implements LocationListener {
    private final Handler aG;
    private File aJ;
    private long aO;
    private String aQ;
    private String aR;
    private String aS;
    private List<byte[]> aU;
    private LocationManager aV;
    private String aW;
    private boolean aY;
    private long aZ;
    private long bb;
    private long bc;
    private long bd;
    private Long bj;
    private int bk;
    private android.location.Location bl;
    private boolean bo;
    private int bp;
    private int br;
    private Map<String, List<String>> bs;
    private Map<String, List<String>> bt;
    private static final String[] av = {"9774d56d682e549c", "dead00beef"};
    private static volatile String aw = null;
    private static volatile String ax = "http://data.flurry.com/aap.do";
    private static volatile String ay = "https://data.flurry.com/aap.do";
    static FlurryAgent az = new FlurryAgent();
    private static long aA = 10000;
    private static boolean aB = true;
    private static boolean aC = false;
    private static boolean aD = false;
    private static boolean aE = true;
    private static Criteria aF = null;
    private static AtomicInteger aH = new AtomicInteger(0);
    private static AtomicInteger aI = new AtomicInteger(0);
    private File aK = null;
    private File aL = null;
    private volatile boolean aM = false;
    private volatile boolean aN = false;
    private Map<Context, Context> aP = new WeakHashMap();
    private boolean aT = true;
    private Map<Integer, ByteBuffer> aX = new HashMap();
    private List<byte[]> ba = new ArrayList();
    private String be = "";
    private String bf = "";
    private byte bg = -1;
    private String bh = "";
    private byte bi = -1;
    private Map<String, i> bm = new HashMap();
    private List<bs> bn = new ArrayList();
    private List<ci> bq = new ArrayList();
    FlurryAds Q = FlurryAds.getInstance();

    static void a(FlurryAgent flurryAgent, Context context) {
        flurryAgent.b(context);
    }

    static void a(FlurryAgent flurryAgent, Context context, boolean z) {
        android.location.Location locationE = null;
        if (z) {
            try {
                locationE = flurryAgent.e(context);
            } catch (Throwable th) {
                com.flurry.android.db.b("FlurryAgent", "", th);
                return;
            }
        }
        synchronized (flurryAgent) {
            flurryAgent.bl = locationE;
        }
        byte[] bArrF = f(context);
        if (bArrF != null) {
            flurryAgent.aX.put(5, ByteBuffer.wrap(bArrF));
        }
        flurryAgent.s();
    }

    static boolean a(FlurryAgent flurryAgent) {
        return flurryAgent.aN;
    }

    static void b(FlurryAgent flurryAgent) {
        flurryAgent.o();
    }

    static void b(FlurryAgent flurryAgent, Context context) {
        boolean z;
        try {
            synchronized (flurryAgent) {
                z = !flurryAgent.aM && SystemClock.elapsedRealtime() - flurryAgent.aO > aA && flurryAgent.ba.size() > 0;
            }
            if (z) {
                flurryAgent.s();
            }
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    static void c(FlurryAgent flurryAgent) {
        flurryAgent.u();
    }

    static Handler d(FlurryAgent flurryAgent) {
        return flurryAgent.aG;
    }

    static long y() {
        return aA;
    }

    static boolean m() {
        return az.aN && az.aM;
    }

    public static class FlurryDefaultExceptionHandler implements Thread.UncaughtExceptionHandler {
        private Thread.UncaughtExceptionHandler bH = Thread.getDefaultUncaughtExceptionHandler();

        FlurryDefaultExceptionHandler() {
        }

        @Override
        public void uncaughtException(Thread thread, Throwable th) {
            try {
                FlurryAgent.az.a(th);
            } catch (Throwable th2) {
                com.flurry.android.db.b("FlurryAgent", "", th2);
            }
            if (this.bH != null) {
                this.bH.uncaughtException(thread, th);
            }
        }
    }

    final void a(Throwable th) {
        th.printStackTrace();
        String message = "";
        StackTraceElement[] stackTrace = th.getStackTrace();
        if (stackTrace != null && stackTrace.length > 0) {
            StringBuilder sb = new StringBuilder();
            if (th.getMessage() != null) {
                sb.append(" (" + th.getMessage() + ")\n");
            }
            message = sb.toString();
        } else if (th.getMessage() != null) {
            message = th.getMessage();
        }
        onError("uncaught", message, th);
        this.aP.clear();
        a((Context) null, true);
    }

    private FlurryAgent() {
        HandlerThread handlerThread = new HandlerThread("FlurryAgent");
        handlerThread.start();
        this.aG = new Handler(handlerThread.getLooper());
    }

    public static void setVersionName(String str) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String versionName passed to setVersionName was null.");
            return;
        }
        synchronized (az) {
            az.aS = str;
        }
    }

    public static int getAgentVersion() {
        return 148;
    }

    public static void setReportLocation(boolean z) {
        synchronized (az) {
            az.aT = z;
        }
    }

    public static void setLogEnabled(boolean z) {
        synchronized (az) {
            try {
                if (z) {
                    db.ax();
                } else {
                    db.aw();
                }
            } catch (Throwable th) {
                throw th;
            }
        }
    }

    public static void setLogLevel(int i) {
        synchronized (az) {
            db.setLogLevel(i);
        }
    }

    public static void setContinueSessionMillis(long j) {
        if (j < 5000) {
            com.flurry.android.db.d("FlurryAgent", "Invalid time set for session resumption: " + j);
            return;
        }
        synchronized (az) {
            aA = j;
        }
    }

    public static void setLogEvents(boolean z) {
        synchronized (az) {
            aB = z;
        }
    }

    public static void setUseHttps(boolean z) {
        aC = z;
    }

    public static void setCaptureUncaughtExceptions(boolean z) {
        synchronized (az) {
            if (az.aM) {
                com.flurry.android.db.d("FlurryAgent", "Cannot setCaptureUncaughtExceptions after onStartSession");
            } else {
                aE = z;
            }
        }
    }

    public static void onStartSession(Context context, String str) {
        if (context == null) {
            throw new NullPointerException("Null context");
        }
        if (str == null || str.length() == 0) {
            throw new IllegalArgumentException("Api key not specified");
        }
        try {
            az.a(context, str);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    public static void onEndSession(Context context) {
        if (context == null) {
            throw new NullPointerException("Null context");
        }
        try {
            az.a(context, false);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    public static void logEvent(String str) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to logEvent was null.");
            return;
        }
        try {
            az.a(str, (Map<String, String>) null, false);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to log event: " + str, th);
        }
    }

    public static void logEvent(String str, Map<String, String> map) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to logEvent was null.");
            return;
        }
        if (map == null) {
            com.flurry.android.db.d("FlurryAgent", "String parameters passed to logEvent was null.");
            return;
        }
        try {
            az.a(str, map, false);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to log event: " + str, th);
        }
    }

    public static void logEvent(String str, boolean z) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to logEvent was null.");
            return;
        }
        try {
            az.a(str, (Map<String, String>) null, z);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to log event: " + str, th);
        }
    }

    public static void logEvent(String str, Map<String, String> map, boolean z) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to logEvent was null.");
            return;
        }
        if (map == null) {
            com.flurry.android.db.d("FlurryAgent", "String parameters passed to logEvent was null.");
            return;
        }
        try {
            az.a(str, map, z);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to log event: " + str, th);
        }
    }

    public static void endTimedEvent(String str) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to endTimedEvent was null.");
            return;
        }
        try {
            az.b(str, (Map<String, String>) null);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to signify the end of event: " + str, th);
        }
    }

    public static void endTimedEvent(String str, Map<String, String> map) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to endTimedEvent was null.");
            return;
        }
        if (map == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to endTimedEvent was null.");
            return;
        }
        try {
            az.b(str, map);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Failed to signify the end of event: " + str, th);
        }
    }

    public static void onError(String str, String str2, String str3) {
        StackTraceElement[] stackTraceElementArr;
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String errorId passed to onError was null.");
            return;
        }
        if (str2 == null) {
            com.flurry.android.db.d("FlurryAgent", "String message passed to onError was null.");
            return;
        }
        if (str3 == null) {
            com.flurry.android.db.d("FlurryAgent", "String errorClass passed to onError was null.");
            return;
        }
        try {
            StackTraceElement[] stackTrace = Thread.currentThread().getStackTrace();
            if (stackTrace == null || stackTrace.length <= 2) {
                stackTraceElementArr = stackTrace;
            } else {
                stackTraceElementArr = new StackTraceElement[stackTrace.length - 2];
                System.arraycopy(stackTrace, 2, stackTraceElementArr, 0, stackTraceElementArr.length);
            }
            Throwable th = new Throwable(str2);
            th.setStackTrace(stackTraceElementArr);
            az.a(str, str2, str3, th);
        } catch (Throwable th2) {
            com.flurry.android.db.b("FlurryAgent", "", th2);
        }
    }

    public static void onError(String str, String str2, Throwable th) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String errorId passed to onError was null.");
            return;
        }
        if (str2 == null) {
            com.flurry.android.db.d("FlurryAgent", "String message passed to onError was null.");
            return;
        }
        if (th == null) {
            com.flurry.android.db.d("FlurryAgent", "Throwable passed to onError was null.");
            return;
        }
        try {
            az.a(str, str2, th.getClass().getName(), th);
        } catch (Throwable th2) {
            com.flurry.android.db.b("FlurryAgent", "", th2);
        }
    }

    public static void onEvent(String str) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to onEvent was null.");
            return;
        }
        try {
            az.a(str, (Map<String, String>) null, false);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    public static void onEvent(String str, Map<String, String> map) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String eventId passed to onEvent was null.");
            return;
        }
        if (map == null) {
            com.flurry.android.db.d("FlurryAgent", "Parameters Map passed to onEvent was null.");
            return;
        }
        try {
            az.a(str, map, false);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    public static void onPageView() {
        try {
            az.p();
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    public static boolean getUseHttps() {
        return aC;
    }

    public static void setReportUrl(String str) {
        if (str != null) {
            str.endsWith(".do");
        }
        aw = str;
    }

    public static void setLocationCriteria(Criteria criteria) {
        synchronized (az) {
            aF = criteria;
        }
    }

    public static void setAge(int i) {
        if (i > 0 && i < 110) {
            Date date = new Date(new Date(System.currentTimeMillis() - (((long) i) * 31449600000L)).getYear(), 1, 1);
            az.bj = Long.valueOf(date.getTime());
        }
    }

    public static void setGender(byte b) {
        switch (b) {
            case 0:
            case 1:
                az.bi = b;
                break;
            default:
                az.bi = (byte) -1;
                break;
        }
    }

    public static void setUserId(String str) {
        if (str == null) {
            com.flurry.android.db.d("FlurryAgent", "String userId passed to setUserId was null.");
            return;
        }
        synchronized (az) {
            az.bh = com.flurry.android.bd.sanitize(str);
        }
    }

    public static boolean getForbidPlaintextFallback() {
        return false;
    }

    protected static boolean isCaptureUncaughtExceptions() {
        return aE;
    }

    static boolean n() {
        if (az != null && az.Q != null) {
            return true;
        }
        try {
            return Class.forName("com.flurry.android.FlurryAds") != null;
        } catch (Throwable th) {
            String str = "isAppSpotEnabled caught:" + th.toString();
            return false;
        }
    }

    private synchronized void a(Context context, String str) {
        Bundle extras;
        if (this.aQ != null && !this.aQ.equals(str)) {
            com.flurry.android.db.d("FlurryAgent", "onStartSession called with different api keys: " + this.aQ + " and " + str);
        }
        if (this.aP.put(context, context) != null) {
            com.flurry.android.db.g("FlurryAgent", "onStartSession called with duplicate context, use a specific Activity or Service as context instead of using a global context");
        }
        if (!this.aM) {
            com.flurry.android.db.c("FlurryAgent", "Initializing Flurry session");
            this.aQ = str;
            this.aK = context.getFileStreamPath(".flurryagent." + Integer.toString(this.aQ.hashCode(), 16));
            this.aJ = context.getFileStreamPath(".flurryb.");
            this.aL = context.getFileStreamPath(".flurryinstallreceiver.");
            if (aE) {
                Thread.setDefaultUncaughtExceptionHandler(new FlurryDefaultExceptionHandler());
            }
            Context applicationContext = context.getApplicationContext();
            if (this.aS == null) {
                this.aS = d(applicationContext);
            }
            String packageName = applicationContext.getPackageName();
            if (this.aR != null && !this.aR.equals(packageName)) {
                com.flurry.android.db.d("FlurryAgent", "onStartSession called from different application packages: " + this.aR + " and " + packageName);
            }
            this.aR = packageName;
            long jElapsedRealtime = SystemClock.elapsedRealtime();
            if (jElapsedRealtime - this.aO > aA) {
                com.flurry.android.db.c("FlurryAgent", "New session");
                this.bb = System.currentTimeMillis();
                this.bc = jElapsedRealtime;
                this.bd = -1L;
                this.bh = "";
                this.bk = 0;
                this.bl = null;
                this.bf = TimeZone.getDefault().getID();
                this.be = Locale.getDefault().getLanguage() + "_" + Locale.getDefault().getCountry();
                this.bm = new HashMap();
                this.bn = new ArrayList();
                this.bo = true;
                this.bq = new ArrayList();
                this.bp = 0;
                this.br = 0;
                aH.set(0);
                aI.set(0);
                if (n()) {
                    this.Q.a(context, this.bb, this.bc);
                }
                a(new d(this, applicationContext, this.aT));
                if ((context instanceof Activity) && (extras = ((Activity) context).getIntent().getExtras()) != null) {
                    String str2 = "Launch Options Bundle is present " + extras.toString();
                    this.bt = new HashMap();
                    for (String str3 : extras.keySet()) {
                        if (str3 != null) {
                            Object obj = extras.get(str3);
                            String string = obj != null ? obj.toString() : "null";
                            this.bt.put(str3, new ArrayList(Arrays.asList(string)));
                            String str4 = "Launch options Key: " + str3 + ". Its value: " + string;
                        }
                    }
                }
            } else {
                com.flurry.android.db.c("FlurryAgent", "Continuing previous session");
                if (!this.ba.isEmpty()) {
                    this.ba.remove(this.ba.size() - 1);
                }
                if (n()) {
                    this.Q.J();
                }
            }
            this.aM = true;
        }
    }

    // onEndSession: the session ends when its last context is gone.
    private synchronized void a(Context context, boolean z) {
        if (context != null && this.aP.remove(context) == null) {
            com.flurry.android.db.g("FlurryAgent", "onEndSession called without context from corresponding onStartSession");
        }
        if (this.aM && this.aP.isEmpty()) {
            com.flurry.android.db.c("FlurryAgent", "Ending session");
            v();
            Context applicationContext = context == null ? null : context.getApplicationContext();
            if (context != null) {
                String packageName = applicationContext.getPackageName();
                if (!this.aR.equals(packageName)) {
                    com.flurry.android.db.d("FlurryAgent", "onEndSession called from different application package, expected: " + this.aR + " actual: " + packageName);
                }
            }
            long jElapsedRealtime = SystemClock.elapsedRealtime();
            this.aO = jElapsedRealtime;
            this.bd = jElapsedRealtime - this.bc;
            if (id() == null) {
                com.flurry.android.db.d("FlurryAgent", "Not creating report because of bad Android ID or generated ID is null");
            }
            a(new a(this, z, applicationContext));
            if (n()) {
                this.Q.K();
            }
            this.aM = false;
        }
    }

    private synchronized void o() {
        DataOutputStream dataOutputStream = null;
        try {
            ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
            dataOutputStream = new DataOutputStream(byteArrayOutputStream);
            dataOutputStream.writeShort(1);
            dataOutputStream.writeUTF(this.aS);
            dataOutputStream.writeLong(this.bb);
            dataOutputStream.writeLong(this.bd);
            dataOutputStream.writeLong(0L);
            dataOutputStream.writeUTF(this.be);
            dataOutputStream.writeUTF(this.bf);
            dataOutputStream.writeByte(this.bg);
            dataOutputStream.writeUTF(this.bh == null ? "" : this.bh);
            if (this.bl == null) {
                dataOutputStream.writeBoolean(false);
            } else {
                dataOutputStream.writeBoolean(true);
                dataOutputStream.writeDouble(a(this.bl.getLatitude()));
                dataOutputStream.writeDouble(a(this.bl.getLongitude()));
                dataOutputStream.writeFloat(this.bl.getAccuracy());
            }
            dataOutputStream.writeInt(this.br);
            dataOutputStream.writeByte(-1);
            dataOutputStream.writeByte(-1);
            dataOutputStream.writeByte(this.bi);
            if (this.bj == null) {
                dataOutputStream.writeBoolean(false);
            } else {
                dataOutputStream.writeBoolean(true);
                dataOutputStream.writeLong(this.bj.longValue());
            }
            dataOutputStream.writeShort(this.bm.size());
            for (Map.Entry<String, i> entry : this.bm.entrySet()) {
                dataOutputStream.writeUTF(entry.getKey());
                dataOutputStream.writeInt(entry.getValue().value);
            }
            dataOutputStream.writeShort(this.bn.size());
            Iterator<bs> it = this.bn.iterator();
            while (it.hasNext()) {
                dataOutputStream.write(it.next().getBytes());
            }
            dataOutputStream.writeBoolean(this.bo);
            int i = 0;
            int length = 0;
            for (int i2 = 0; i2 < this.bq.size(); i2++) {
                length += this.bq.get(i2).getBytes().length;
                if (length > 160000) {
                    com.flurry.android.db.g("FlurryAgent", "Error Log size exceeded. No more event details logged.");
                    break;
                }
                i++;
            }
            dataOutputStream.writeInt(this.bk);
            dataOutputStream.writeShort(i);
            for (int i3 = 0; i3 < i; i3++) {
                dataOutputStream.write(this.bq.get(i3).getBytes());
            }
            dataOutputStream.writeShort(0);
            dataOutputStream.writeShort(0);
            this.ba.add(byteArrayOutputStream.toByteArray());
        } catch (IOException e) {
            com.flurry.android.db.b("FlurryAgent", "", e);
        } finally {
            com.flurry.android.bd.a(dataOutputStream);
        }
    }

    private static double a(double d) {
        return Math.round(d * 1000.0d) / 1000.0d;
    }

    private void a(bk bkVar) {
        this.aG.post(bkVar);
    }

    private synchronized void p() {
        this.br++;
    }

    private synchronized void a(String str, Map<String, String> map, boolean z) {
        if (this.bn == null) {
            com.flurry.android.db.d("FlurryAgent", "onEvent called before onStartSession.  Event: " + str);
        } else {
            long jElapsedRealtime = SystemClock.elapsedRealtime() - this.bc;
            String strSanitize = com.flurry.android.bd.sanitize(str);
            if (strSanitize.length() != 0) {
                i iVar = this.bm.get(strSanitize);
                if (iVar == null) {
                    if (this.bm.size() < 100) {
                        i iVar2 = new i();
                        iVar2.value = 1;
                        this.bm.put(strSanitize, iVar2);
                        com.flurry.android.db.c("FlurryAgent", "Event count incremented: " + strSanitize);
                    } else {
                        com.flurry.android.db.g("FlurryAgent", "Too many different events. Event not counted: " + strSanitize);
                    }
                } else {
                    iVar.value++;
                }
                if (aB && this.bn.size() < 1000 && this.bp < 160000) {
                    Map<String, String> mapEmptyMap = map == null ? Collections.emptyMap() : map;
                    if (mapEmptyMap.size() > 10) {
                        com.flurry.android.db.g("FlurryAgent", "MaxEventParams exceeded: " + mapEmptyMap.size());
                    } else {
                        bs bsVar = new bs(aH.incrementAndGet(), strSanitize, mapEmptyMap, jElapsedRealtime, z);
                        if (bsVar.getBytes().length + this.bp <= 160000) {
                            this.bn.add(bsVar);
                            this.bp = bsVar.getBytes().length + this.bp;
                        } else {
                            this.bp = 160000;
                            this.bo = false;
                            com.flurry.android.db.g("FlurryAgent", "Event Log size exceeded. No more event details logged.");
                        }
                    }
                } else {
                    this.bo = false;
                }
            }
        }
    }

    private synchronized void b(String str, Map<String, String> map) {
        for (bs bsVar : this.bn) {
            if (bsVar.w(str)) {
                long jElapsedRealtime = SystemClock.elapsedRealtime() - this.bc;
                if (map != null && map.size() > 0 && this.bp < 160000) {
                    int length = this.bp - bsVar.getBytes().length;
                    HashMap map2 = new HashMap(bsVar.getParameters());
                    bsVar.d(map);
                    if (bsVar.getBytes().length + length <= 160000) {
                        if (bsVar.getParameters().size() > 10) {
                            com.flurry.android.db.g("FlurryAgent", "MaxEventParams exceeded on endEvent: " + bsVar.getParameters().size());
                            bsVar.e(map2);
                        } else {
                            this.bp = length + bsVar.getBytes().length;
                        }
                    } else {
                        bsVar.e(map2);
                        this.bo = false;
                        this.bp = 160000;
                        com.flurry.android.db.g("FlurryAgent", "Event Log size exceeded. No more event details logged.");
                    }
                }
                bsVar.c(jElapsedRealtime);
                break;
            }
        }
    }

    private synchronized void a(String str, String str2, String str3, Throwable th) {
        if (this.bq == null) {
            com.flurry.android.db.d("FlurryAgent", "onError called before onStartSession.  Error: " + str);
        } else {
            boolean z = str != null && "uncaught".equals(str);
            this.bk++;
            if (this.bq.size() < 50) {
                ci ciVar = new ci(aI.incrementAndGet(), Long.valueOf(System.currentTimeMillis()).longValue(), str, str2, str3, th);
                this.bq.add(ciVar);
                com.flurry.android.db.c("FlurryAgent", "Error logged: " + ciVar.am());
            } else if (z) {
                for (int i = 0; i < this.bq.size(); i++) {
                    ci ciVar2 = this.bq.get(i);
                    if (ciVar2.am() != null && !"uncaught".equals(ciVar2.am())) {
                        this.bq.set(i, new ci(aI.incrementAndGet(), Long.valueOf(System.currentTimeMillis()).longValue(), str, str2, str3, th));
                        break;
                    }
                }
            } else {
                com.flurry.android.db.c("FlurryAgent", "Max errors logged. No more errors logged.");
            }
        }
    }

    private synchronized byte[] q() {
        DataOutputStream dataOutputStream = null;
        byte[] byteArray;
        try {
            CrcMessageDigest crcMessageDigest = new CrcMessageDigest();
            ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
            DigestOutputStream digestOutputStream = new DigestOutputStream(byteArrayOutputStream, crcMessageDigest);
            dataOutputStream = new DataOutputStream(digestOutputStream);
            dataOutputStream.writeShort(26);
            dataOutputStream.writeShort(0);
            dataOutputStream.writeLong(0L);
            dataOutputStream.writeShort(0);
            dataOutputStream.writeShort(3);
            dataOutputStream.writeShort(148);
            dataOutputStream.writeLong(System.currentTimeMillis());
            dataOutputStream.writeUTF(this.aQ);
            dataOutputStream.writeUTF(this.aS);
            dataOutputStream.writeShort(this.aX.size() + 1);
            dataOutputStream.writeShort(0);
            dataOutputStream.writeUTF(id());
            if (!this.aX.isEmpty()) {
                for (Map.Entry<Integer, ByteBuffer> entry : this.aX.entrySet()) {
                    dataOutputStream.writeShort(entry.getKey().intValue());
                    byte[] bArrArray = entry.getValue().array();
                    dataOutputStream.writeShort(bArrArray.length);
                    dataOutputStream.write(bArrArray);
                }
            }
            dataOutputStream.writeByte(0);
            dataOutputStream.writeLong(this.aZ);
            dataOutputStream.writeLong(this.bb);
            dataOutputStream.writeShort(6);
            dataOutputStream.writeUTF("device.model");
            dataOutputStream.writeUTF(Build.MODEL);
            dataOutputStream.writeUTF("build.brand");
            dataOutputStream.writeUTF(Build.BRAND);
            dataOutputStream.writeUTF("build.id");
            dataOutputStream.writeUTF(Build.ID);
            dataOutputStream.writeUTF("version.release");
            dataOutputStream.writeUTF(Build.VERSION.RELEASE);
            dataOutputStream.writeUTF("build.device");
            dataOutputStream.writeUTF(Build.DEVICE);
            dataOutputStream.writeUTF("build.product");
            dataOutputStream.writeUTF(Build.PRODUCT);
            int size = this.bs != null ? this.bs.keySet().size() : 0;
            String str = "refMapSize is:  " + size;
            if (size == 0) {
                String str2 = "Referrer file Name if it exists:  " + this.aL;
                t();
            }
            dataOutputStream.writeShort(size);
            if (this.bs != null) {
                for (Map.Entry<String, List<String>> entry2 : this.bs.entrySet()) {
                    String str3 = "Referrer Entry:  " + entry2.getKey() + "=" + entry2.getValue();
                    dataOutputStream.writeUTF(entry2.getKey());
                    String str4 = "referrer key is :" + entry2.getKey();
                    dataOutputStream.writeShort(entry2.getValue().size());
                    for (String str5 : entry2.getValue()) {
                        dataOutputStream.writeUTF(str5);
                        String str6 = "referrer value is :" + str5;
                    }
                }
            }
            dataOutputStream.writeBoolean(false);
            int size2 = this.bt != null ? this.bt.keySet().size() : 0;
            String str7 = "optionsMapSize is:  " + size2;
            dataOutputStream.writeShort(size2);
            if (this.bt != null) {
                for (Map.Entry<String, List<String>> entry3 : this.bt.entrySet()) {
                    String str8 = "Launch Options Key:  " + entry3.getKey();
                    dataOutputStream.writeUTF(entry3.getKey());
                    dataOutputStream.writeShort(entry3.getValue().size());
                    for (String str9 : entry3.getValue()) {
                        dataOutputStream.writeUTF(str9);
                        String str10 = "Launch Options value is :" + str9;
                    }
                }
            }
            int size3 = this.ba.size();
            dataOutputStream.writeShort(size3);
            for (int i = 0; i < size3; i++) {
                dataOutputStream.write(this.ba.get(i));
            }
            this.aU = new ArrayList(this.ba);
            digestOutputStream.on(false);
            dataOutputStream.write(crcMessageDigest.getDigest());
            dataOutputStream.close();
            byteArray = byteArrayOutputStream.toByteArray();
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Error when generating report", th);
            byteArray = null;
        } finally {
            com.flurry.android.bd.a(dataOutputStream);
        }
        return byteArray;
    }

    private static String r() {
        if (aw != null) {
            return aw;
        }
        if (aD) {
            return ax;
        }
        if (aC) {
            return ay;
        }
        return ax;
    }

    private boolean a(byte[] bArr) throws IOException {
        boolean zA;
        String strR = r();
        if (strR == null) {
            return false;
        }
        try {
            zA = a(bArr, strR);
        } catch (Exception e) {
            com.flurry.android.db.c("FlurryAgent", "Sending report exception: " + e.getMessage());
            zA = false;
        }
        if (!zA && aw == null && aC && !aD) {
            synchronized (az) {
                aD = true;
                String strR2 = r();
                if (strR2 == null) {
                    zA = false;
                } else {
                    try {
                        zA = a(bArr, strR2);
                    } catch (Exception e2) {
                    }
                }
            }
            return zA;
        }
        return zA;
    }

    private boolean a(byte[] bArr, String str) throws IOException {
        boolean z = true;
        if (!"local".equals(str)) {
            com.flurry.android.db.c("FlurryAgent", "Sending report to: " + str);
            ByteArrayEntity byteArrayEntity = new ByteArrayEntity(bArr);
            byteArrayEntity.setContentType("application/octet-stream");
            HttpPost httpPost = new HttpPost(str);
            httpPost.setEntity(byteArrayEntity);
            BasicHttpParams basicHttpParams = new BasicHttpParams();
            HttpConnectionParams.setConnectionTimeout(basicHttpParams, 10000);
            HttpConnectionParams.setSoTimeout(basicHttpParams, 15000);
            httpPost.getParams().setBooleanParameter("http.protocol.expect-continue", false);
            int statusCode = cn.a(basicHttpParams).execute(httpPost).getStatusLine().getStatusCode();
            synchronized (this) {
                try {
                    if (statusCode == 200) {
                        com.flurry.android.db.c("FlurryAgent", "Report successful");
                        this.aY = true;
                        this.ba.removeAll(this.aU);
                    } else {
                        com.flurry.android.db.c("FlurryAgent", "Report failed. HTTP response: " + statusCode);
                        z = false;
                    }
                    this.aU = null;
                } catch (Throwable th) {
                    throw th;
                }
            }
        }
        return z;
    }

    private void s() {
        try {
            com.flurry.android.db.c("FlurryAgent", "generating report");
            byte[] bArrQ = q();
            if (bArrQ != null) {
                if (a(bArrQ)) {
                    com.flurry.android.db.c("FlurryAgent", "Done sending " + (this.aM ? "initial " : "") + "agent report");
                    u();
                }
            } else {
                com.flurry.android.db.c("FlurryAgent", "Error generating report");
            }
        } catch (IOException e) {
            com.flurry.android.db.a("FlurryAgent", "", e);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    private synchronized void b(Context context) {
        String str;
        String strC = c(context);
        if (this.aK.exists()) {
            com.flurry.android.db.e("FlurryAgent", "loading persistent data: " + this.aK.getAbsolutePath());
            DataInputStream dataInputStream = null;
            try {
                dataInputStream = new DataInputStream(new FileInputStream(this.aK));
                if (dataInputStream.readUnsignedShort() == 46586) {
                    a(dataInputStream);
                } else {
                    com.flurry.android.db.c("FlurryAgent", "Unexpected file type");
                }
            } catch (Throwable th) {
                com.flurry.android.db.b("FlurryAgent", "Error when loading persistent file", th);
            } finally {
                com.flurry.android.bd.a(dataInputStream);
            }
            try {
                if (!this.aN) {
                    if (this.aK.delete()) {
                        com.flurry.android.db.c("FlurryAgent", "Deleted persistence file");
                    } else {
                        com.flurry.android.db.d("FlurryAgent", "Cannot delete persistence file");
                    }
                }
            } catch (Throwable th4) {
                com.flurry.android.db.b("FlurryAgent", "", th4);
            }
        } else {
            com.flurry.android.db.e("FlurryAgent", "Agent cache file doesn't exist.");
        }
        if (!this.aN) {
            this.aY = false;
            this.aZ = this.bb;
            this.aN = true;
        }
        if (strC == null) {
            str = "ID" + Long.toString(Double.doubleToLongBits(Math.random()) + (37 * (System.nanoTime() + ((long) (this.aQ.hashCode() * 37)))), 16);
            com.flurry.android.db.e("FlurryAgent", "Generated id");
        } else {
            str = strC;
        }
        g(str);
        if (n()) {
            this.Q.k(this.aW);
            this.Q.b(this.aX);
        }
        if (!str.startsWith("AND") && !this.aJ.exists()) {
            b(context, str);
        }
        t();
    }

    private void t() {
        if (this.aL.exists()) {
            com.flurry.android.db.e("FlurryAgent", "Loading referrer info from file:  " + this.aL.getAbsolutePath());
            String strA = a(this.aL);
            if (strA != null) {
                this.bs = e(strA);
            }
        }
    }

    private static String a(File file) {
        FileInputStream fileInputStream = null;
        StringBuffer stringBuffer = null;
        try {
            fileInputStream = new FileInputStream(file);
            stringBuffer = new StringBuffer();
            byte[] bArr = new byte[1024];
            while (true) {
                int i = fileInputStream.read(bArr);
                if (i <= 0) {
                    break;
                }
                stringBuffer.append(new String(bArr, 0, i));
            }
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "Error when loading persistent file", th);
        } finally {
            com.flurry.android.bd.a(fileInputStream);
        }
        if (stringBuffer != null) {
            return stringBuffer.toString();
        }
        return null;
    }

    private static Map<String, List<String>> e(String str) {
        HashMap map = new HashMap();
        String[] strArrSplit = str.split("&");
        int length = strArrSplit.length;
        for (int i = 0; i < length; i++) {
            String[] strArrSplit2 = strArrSplit[i].split("=");
            if (strArrSplit2.length != 2) {
                com.flurry.android.db.c("FlurryAgent", "Invalid referrer Element: " + strArrSplit[i] + " in referrer tag " + str);
            } else {
                String strDecode = URLDecoder.decode(strArrSplit2[0]);
                String strDecode2 = URLDecoder.decode(strArrSplit2[1]);
                if (map.get(strDecode) == null) {
                    map.put(strDecode, new ArrayList());
                }
                ((List) map.get(strDecode)).add(strDecode2);
            }
        }
        StringBuilder sb = new StringBuilder();
        if (map.get("utm_source") == null) {
            sb.append("Campaign Source is missing.\n");
        }
        if (map.get("utm_medium") == null) {
            sb.append("Campaign Medium is missing.\n");
        }
        if (map.get("utm_campaign") == null) {
            sb.append("Campaign Name is missing.\n");
        }
        if (sb.length() > 0) {
            Log.w("Detected missing referrer keys", sb.toString());
        }
        return map;
    }

    private synchronized void a(DataInputStream dataInputStream) throws IOException {
        int i = 0;
        synchronized (this) {
            int unsignedShort = dataInputStream.readUnsignedShort();
            if (unsignedShort > 2) {
                com.flurry.android.db.d("FlurryAgent", "Unknown agent file version: " + unsignedShort);
                throw new IOException("Unknown agent file version: " + unsignedShort);
            }
            if (unsignedShort >= 2) {
                String utf = dataInputStream.readUTF();
                com.flurry.android.db.c("FlurryAgent", "Loading API key: " + f(this.aQ));
                if (utf.equals(this.aQ)) {
                    String utf2 = dataInputStream.readUTF();
                    if (id() == null) {
                        com.flurry.android.db.c("FlurryAgent", "Loading phoneId: " + utf2);
                    }
                    g(utf2);
                    this.aY = dataInputStream.readBoolean();
                    this.aZ = dataInputStream.readLong();
                    com.flurry.android.db.c("FlurryAgent", "Loading session reports");
                    while (true) {
                        int unsignedShort2 = dataInputStream.readUnsignedShort();
                        if (unsignedShort2 == 0) {
                            break;
                        }
                        byte[] bArr = new byte[unsignedShort2];
                        dataInputStream.readFully(bArr);
                        this.ba.add(0, bArr);
                        i++;
                        com.flurry.android.db.c("FlurryAgent", "Session report added: " + i);
                    }
                    com.flurry.android.db.c("FlurryAgent", "Persistent file loaded");
                    this.aN = true;
                } else {
                    com.flurry.android.db.c("FlurryAgent", "Api keys do not match, old: " + f(utf) + ", new: " + f(this.aQ));
                }
            } else {
                com.flurry.android.db.g("FlurryAgent", "Deleting old file version: " + unsignedShort);
            }
        }
    }

    private static String f(String str) {
        if (str != null && str.length() > 4) {
            StringBuilder sb = new StringBuilder();
            for (int i = 0; i < str.length() - 4; i++) {
                sb.append('*');
            }
            sb.append(str.substring(str.length() - 4));
            return sb.toString();
        }
        return str;
    }

    private synchronized void u() {
        DataOutputStream dataOutputStream = null;
        try {
            if (!com.flurry.android.bc.b(this.aK)) {
                return;
            }
            dataOutputStream = new DataOutputStream(new FileOutputStream(this.aK));
            dataOutputStream.writeShort(46586);
            dataOutputStream.writeShort(2);
            dataOutputStream.writeUTF(this.aQ);
            dataOutputStream.writeUTF(id());
            dataOutputStream.writeBoolean(this.aY);
            dataOutputStream.writeLong(this.aZ);
            for (int size = this.ba.size() - 1; size >= 0; size--) {
                byte[] bArr = this.ba.get(size);
                int length = bArr.length;
                if (length + 2 + dataOutputStream.size() > 50000) {
                    com.flurry.android.db.c("FlurryAgent", "discarded sessions: " + size);
                    break;
                } else {
                    dataOutputStream.writeShort(length);
                    dataOutputStream.write(bArr);
                }
            }
            dataOutputStream.writeShort(0);
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        } finally {
            com.flurry.android.bd.a(dataOutputStream);
        }
    }

    private synchronized void b(Context context, String str) {
        this.aJ = context.getFileStreamPath(".flurryb.");
        if (com.flurry.android.bc.b(this.aJ)) {
            DataOutputStream dataOutputStream = null;
            try {
                dataOutputStream = new DataOutputStream(new FileOutputStream(this.aJ));
                dataOutputStream.writeInt(1);
                dataOutputStream.writeUTF(str);
            } catch (Throwable th) {
                com.flurry.android.db.b("FlurryAgent", "Error when saving b file", th);
            } finally {
                com.flurry.android.bd.a(dataOutputStream);
            }
        }
    }

    private String c(Context context) {
        boolean z = false;
        String strId = id();
        if (strId == null) {
            String string = Settings.Secure.getString(context.getContentResolver(), "android_id");
            if (string != null && string.length() > 0 && !string.equals("null")) {
                String[] strArr = av;
                int length = strArr.length;
                int i = 0;
                while (true) {
                    if (i >= length) {
                        z = true;
                        break;
                    }
                    if (string.equals(strArr[i])) {
                        break;
                    }
                    i++;
                }
            }
            if (z) {
                return "AND" + string;
            }
            File fileStreamPath = context.getFileStreamPath(".flurryb.");
            if (fileStreamPath.exists()) {
                DataInputStream dataInputStream = null;
                try {
                    dataInputStream = new DataInputStream(new FileInputStream(fileStreamPath));
                    dataInputStream.readInt();
                    strId = dataInputStream.readUTF();
                } catch (Throwable th) {
                    com.flurry.android.db.b("FlurryAgent", "Error when loading b file", th);
                } finally {
                    com.flurry.android.bd.a(dataInputStream);
                }
            }
        }
        return strId;
    }

    // the version name, else the version code, else "Unknown".
    private static String d(Context context) {
        try {
            PackageInfo packageInfo = context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
            if (packageInfo.versionName != null) {
                return packageInfo.versionName;
            }
            if (packageInfo.versionCode != 0) {
                return Integer.toString(packageInfo.versionCode);
            }
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
        return "Unknown";
    }

    private android.location.Location e(Context context) {
        if (context.checkCallingOrSelfPermission("android.permission.ACCESS_FINE_LOCATION") == 0 || context.checkCallingOrSelfPermission("android.permission.ACCESS_COARSE_LOCATION") == 0) {
            LocationManager locationManager = (LocationManager) context.getSystemService(Context.LOCATION_SERVICE);
            synchronized (this) {
                if (this.aV == null) {
                    this.aV = locationManager;
                } else {
                    locationManager = this.aV;
                }
            }
            Criteria criteria = aF;
            if (criteria == null) {
                criteria = new Criteria();
            }
            String bestProvider = locationManager.getBestProvider(criteria, true);
            if (bestProvider != null) {
                locationManager.requestLocationUpdates(bestProvider, 0L, 0.0f, this, Looper.getMainLooper());
                return locationManager.getLastKnownLocation(bestProvider);
            }
        }
        return null;
    }

    private static byte[] f(Context context) {
        TelephonyManager telephonyManager;
        String deviceId;
        if (context.checkCallingOrSelfPermission("android.permission.READ_PHONE_STATE") == 0 && (telephonyManager = (TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE)) != null && (deviceId = telephonyManager.getDeviceId()) != null && deviceId.trim().length() > 0) {
            try {
                byte[] bArrR = com.flurry.android.bd.r(deviceId);
                if (bArrR == null || bArrR.length != 20) {
                    com.flurry.android.db.d("FlurryAgent", "sha1 is not 20 bytes long: " + Arrays.toString(bArrR));
                } else {
                    return bArrR;
                }
            } catch (Exception e) {
            }
        }
        return null;
    }

    private synchronized void v() {
        if (this.aV != null) {
            this.aV.removeUpdates(this);
        }
    }

    static String w() {
        return az.aQ;
    }

    static String getLocale() {
        return az.be;
    }

    static String x() {
        return az.bf;
    }

    private synchronized String id() {
        return this.aW;
    }

    private synchronized void g(String str) {
        if (str != null) {
            this.aW = str;
        }
    }

    public static String getPhoneId() {
        return az.id();
    }

    @Override
    public final synchronized void onLocationChanged(android.location.Location location) {
        try {
            this.bl = location;
            v();
        } catch (Throwable th) {
            com.flurry.android.db.b("FlurryAgent", "", th);
        }
    }

    @Override
    public final void onProviderDisabled(String str) {
    }

    @Override
    public final void onProviderEnabled(String str) {
    }

    @Override
    public final void onStatusChanged(String str, int i, Bundle bundle) {
    }
}
