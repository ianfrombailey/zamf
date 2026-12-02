package com.glu.plugins.aads.sessionm;

import android.view.ViewGroup;
import android.widget.LinearLayout;
import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.sessionm.api.PortalButton;

public class PortalButtonGlu {
    AAdsPlatformEnvironment platformEnvironment;
    private PortalButton portalButton;
    private LinearLayout linearLayout = null;
    private int PADDING_LEFT = 0;
    private int PADDING_TOP = 0;
    private int PADDING_RIGHT = 5;
    private int PADDING_BOTTOM = 0;

    public PortalButtonGlu(AAdsPlatformEnvironment platformEnvironment) {
        this.platformEnvironment = null;
        this.platformEnvironment = platformEnvironment;
    }

    public PortalButtonGlu(AAdsPlatformEnvironment platformEnvironment, int enabledResourceID, int disabledResourceID) {
        this.platformEnvironment = null;
        this.platformEnvironment = platformEnvironment;
        setResources(enabledResourceID, disabledResourceID);
    }

    public void setResources(int enabledResourceID, int disabledResourceID) {
        if (enabledResourceID != 0) {
            this.portalButton = new PortalButton(this.platformEnvironment.getCurrentActivity());
            this.portalButton.setEnabledResourceId(enabledResourceID);
            this.portalButton.setBadgePosition(2);
            int heightDim = (int) (this.platformEnvironment.getCurrentActivity().getResources().getDisplayMetrics().heightPixels * 0.1f);
            this.portalButton.setLayoutParams(new ViewGroup.LayoutParams(heightDim, heightDim));
            this.portalButton.setMinimumHeight(heightDim);
            this.portalButton.setMinimumWidth(heightDim);
            this.PADDING_TOP = heightDim;
        }
        if (this.portalButton != null && disabledResourceID != 0) {
            this.portalButton.setDisabledResourceId(disabledResourceID);
        }
    }

    public void showPortalButton(final int gravity) {
        if (this.portalButton != null) {
            this.platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (PortalButtonGlu.this.linearLayout != null) {
                        PortalButtonGlu.this.linearLayout.removeAllViews();
                    }
                    PortalButtonGlu.this.linearLayout = new LinearLayout(PortalButtonGlu.this.platformEnvironment.getCurrentActivity());
                    PortalButtonGlu.this.linearLayout.setLayoutParams(new ViewGroup.LayoutParams(AAds.GetScreenWidth(), AAds.GetScreenHeight()));
                    PortalButtonGlu.this.linearLayout.setPadding(PortalButtonGlu.this.PADDING_LEFT, PortalButtonGlu.this.PADDING_TOP, PortalButtonGlu.this.PADDING_RIGHT, PortalButtonGlu.this.PADDING_BOTTOM);
                    PortalButtonGlu.this.linearLayout.setGravity(gravity);
                    PortalButtonGlu.this.linearLayout.addView(PortalButtonGlu.this.portalButton);
                    PortalButtonGlu.this.platformEnvironment.getCurrentActivity().getWindow().addContentView(PortalButtonGlu.this.linearLayout, new ViewGroup.LayoutParams(AAds.GetScreenWidth(), AAds.GetScreenHeight()));
                }
            });
        }
    }

    public void hidePortalButton() {
        if (this.platformEnvironment.getCurrentActivity() != null) {
            this.platformEnvironment.getCurrentActivity().runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    if (PortalButtonGlu.this.linearLayout != null) {
                        PortalButtonGlu.this.linearLayout.removeAllViews();
                    }
                    PortalButtonGlu.this.linearLayout = null;
                }
            });
        }
    }
}
