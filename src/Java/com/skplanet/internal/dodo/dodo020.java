package com.skplanet.internal.dodo;

import android.content.Context;
import com.skplanet.internal.dodo.util.dodo027;
import java.util.concurrent.Callable;

public class dodo020 implements Callable<dodo043> {
    private final Object _o;
    private final Object _r;
    private final dodo056 mPluginMode = dodo056.getInstance();

    @Override
    public native dodo043 call() throws Exception;

    public native String iapQuery(Context context, String str, String str2);

    public dodo020(Context o, dodo027 ro) {
        this._r = ro;
        this._o = o;
    }
}
