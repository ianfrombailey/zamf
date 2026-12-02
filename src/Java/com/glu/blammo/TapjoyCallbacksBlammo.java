package com.glu.blammo;

import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.tapjoy.TapjoyCallbacks;

public class TapjoyCallbacksBlammo implements TapjoyCallbacks {
    @Override
    public void onTapjoyPointsReceived(int points) {
        AAds.Log("Blammo titles award currency on the back-end. This should not be called");
    }
}
