package com.glu.plugins.aads.playhaven;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.view.KeyEvent;
import com.glu.plugins.aads.AAds;
import com.glu.plugins.aads.AAdsPlatformEnvironment;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import com.google.common.base.Preconditions;
import com.google.common.base.Strings;
import com.playhaven.src.common.PHConfig;
import com.playhaven.src.common.PHSession;
import com.playhaven.src.publishersdk.content.PHPublisherContentRequest;
import com.playhaven.src.publishersdk.content.PHPurchase;
import com.playhaven.src.publishersdk.open.PHPublisherOpenRequest;
import com.playhaven.src.publishersdk.purchases.PHPublisherIAPTrackingRequest;
import org.slf4j.ext.XLogger;
import org.slf4j.ext.XLoggerFactory;

public class PlayHavenGlu {
    private static final String SHAREDPREF_KEY_VGP_CALLBACK = "phvgp_product";
    private static final String SHAREDPREF_KEY_VGP_INTENT = "phvgp_intent";
    private static final String SHAREDPREF_KEY_VGP_NAME = "phvgp_name";
    private static final String SHAREDPREF_KEY_VGP_PRODUCT = "phvgp_product";
    private static final String SHAREDPREF_KEY_VGP_QUANTITY = "phvgp_product";
    private static final String SHAREDPREF_KEY_VGP_RECEIPT = "phvgp_product";
    private static PHPurchase activePurchase;
    private static PlayHavenCallbacks callbacks;
    private static AAdsPlatformEnvironment platformEnvironment;
    private static SynchronousShowRequest syncShowRequest;
    private static final XLogger log = XLoggerFactory.getXLogger(PlayHavenGlu.class);
    private static final Object syncShowRequestGuard = new Object();
    private static boolean didInit = false;

    public static void init(AAdsPlatformEnvironment environment, PlayHavenCallbacks callbacks2, String token, String secret) {
        log.entry(environment, callbacks2, token, secret);
        Preconditions.checkNotNull(environment, "environment");
        Preconditions.checkNotNull(callbacks2, "callbacks");
        if (Strings.isNullOrEmpty(token) || Strings.isNullOrEmpty(secret)) {
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("**********                WARNING                **********");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("PlayHaven is disabled, because no keys were passed in.");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            log.warn("***********************************************************");
            return;
        }
        log.info("PlayHaven Version: {}", PHConfig.sdk_version);
        PHConfig.token = token;
        PHConfig.secret = secret;
        platformEnvironment = environment;
        callbacks = callbacks2;
        onResumeImpl(environment.getCurrentActivity());
        didInit = true;
    }

    public static void show(String placement) {
        log.entry(placement);
        if (didInit) {
            if (PHPublisherContentRequest.didDismissContentWithin(10000L)) {
                log.debug("Just dismissed a placement, rejecting new request");
            } else {
                PHPublisherContentRequest request = createRequest(placement);
                request.send();
            }
        }
    }

    public static void showSync(String placement) {
        log.entry(placement);
        if (didInit) {
            synchronized (syncShowRequestGuard) {
                if (syncShowRequest != null && !syncShowRequest.isCompleted()) {
                    log.debug("Running request - ignore");
                } else {
                    syncShowRequest = SynchronousShowRequest.send(platformEnvironment.getCurrentActivity(), createRequest(placement));
                }
            }
        }
    }

    public static void reportResolution(String sku, int quantity, String resolution) {
        PHPurchase.Resolution r;
        log.entry(sku, Integer.valueOf(quantity), resolution);
        if (didInit) {
            SharedPreferences sp = platformEnvironment.getCurrentActivity().getSharedPreferences(AAds.SHAREDPREF_NAME, 0);
            if (resolution.equals("buy")) {
                r = PHPurchase.Resolution.Buy;
            } else if (resolution.equals(AInAppPurchase.IAP.IAP_RESPONSE_USER_CANCELED)) {
                r = PHPurchase.Resolution.Cancel;
            } else if (resolution.equals(AInAppPurchase.IAP.IAP_RESPONSE_ERROR)) {
                r = PHPurchase.Resolution.Error;
            } else {
                log.error("Invalid Resolution: {}\nUse: buy, cancel, or error", resolution);
                return;
            }
            if (activePurchase == null && !sp.contains("phvgp_product")) {
                log.debug("Sending standard IAP tracking");
                PHPublisherIAPTrackingRequest trackingRequest = new PHPublisherIAPTrackingRequest(platformEnvironment.getCurrentActivity(), sku, quantity, r);
                trackingRequest.send();
                return;
            }
            log.debug("Sending VGP IAP tracking");
            if (activePurchase == null) {
                activePurchase = new PHPurchase("");
                activePurchase.product = sp.getString("phvgp_product", null);
                activePurchase.contentview_intent = sp.getString(SHAREDPREF_KEY_VGP_INTENT, null);
                activePurchase.name = sp.getString(SHAREDPREF_KEY_VGP_NAME, null);
                activePurchase.quantity = sp.getInt("phvgp_product", 1);
                activePurchase.receipt = sp.getString("phvgp_product", null);
                activePurchase.callback = sp.getString("phvgp_product", null);
            }
            activePurchase.reportResolution(r, platformEnvironment.getCurrentActivity());
            PHPublisherIAPTrackingRequest trackingRequest2 = new PHPublisherIAPTrackingRequest(platformEnvironment.getCurrentActivity(), activePurchase);
            trackingRequest2.send();
            activePurchase = null;
            SharedPreferences.Editor edit = sp.edit();
            edit.remove("phvgp_product");
            edit.remove(SHAREDPREF_KEY_VGP_INTENT);
            edit.remove(SHAREDPREF_KEY_VGP_NAME);
            edit.remove("phvgp_product");
            edit.remove("phvgp_product");
            edit.remove("phvgp_product");
            edit.commit();
        }
    }

    public static boolean onKeyDown(Activity activity, int keyCode, KeyEvent keyEvent) {
        SynchronousShowRequest request;
        if (didInit && (request = syncShowRequest) != null) {
            return request.onKeyDown(activity, keyCode, keyEvent);
        }
        return false;
    }

    public static boolean onKeyUp(Activity activity, int keyCode, KeyEvent keyEvent) {
        SynchronousShowRequest request;
        if (didInit && (request = syncShowRequest) != null) {
            return request.onKeyUp(activity, keyCode, keyEvent);
        }
        return false;
    }

    public static void onResume(Activity activity) {
        if (didInit) {
            onResumeImpl(activity);
        }
    }

    public static void onPause(Activity activity) {
        if (didInit) {
            PHSession.unregister(activity);
        }
    }

    private static PHPublisherContentRequest createRequest(String placement) {
        PHPublisherContentRequest request = new PHPublisherContentRequest(platformEnvironment.getCurrentActivity(), placement);
        request.setOnPurchaseListener(new PHPublisherContentRequest.PurchaseDelegate() {
            @Override
            public void shouldMakePurchase(PHPublisherContentRequest request2, PHPurchase purchase) {
                SharedPreferences sp = PlayHavenGlu.platformEnvironment.getCurrentActivity().getSharedPreferences(AAds.SHAREDPREF_NAME, 0);
                SharedPreferences.Editor edit = sp.edit();
                edit.putString("phvgp_product", purchase.product);
                edit.putString(PlayHavenGlu.SHAREDPREF_KEY_VGP_INTENT, purchase.contentview_intent);
                edit.putString(PlayHavenGlu.SHAREDPREF_KEY_VGP_NAME, purchase.name);
                edit.putInt("phvgp_product", purchase.quantity);
                edit.putString("phvgp_product", purchase.receipt);
                edit.putString("phvgp_product", purchase.callback);
                edit.commit();
                PlayHavenGlu.activePurchase = purchase;
                PlayHavenGlu.callbacks.onPlayHavenShouldMakePurchase(purchase.product);
            }
        });
        return request;
    }

    private static void sendOpenRequestImpl(Context context) {
        PHPublisherOpenRequest request = new PHPublisherOpenRequest(context);
        request.send();
    }

    private static void onResumeImpl(Activity activity) {
        PHSession.register(activity);
        sendOpenRequestImpl(activity);
    }
}
