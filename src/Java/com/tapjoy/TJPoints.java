package com.tapjoy;

import android.content.Context;
import android.content.SharedPreferences;
import java.util.Map;
import java.util.UUID;
import org.w3c.dom.Document;

public class TJPoints {
    private static final String TAG = "TapjoyPoints";
    private static TapjoyAwardPointsNotifier tapjoyAwardPointsNotifier;
    private static TapjoyEarnedPointsNotifier tapjoyEarnedPointsNotifier;
    private static TapjoyNotifier tapjoyNotifier;
    private static TapjoySpendPointsNotifier tapjoySpendPointsNotifier;
    Context context;
    String spendTapPoints = null;
    int awardTapPoints = 0;

    public TJPoints(Context applicationContext) {
        this.context = applicationContext;
    }

    public void saveTapPointsTotal(int total) {
        SharedPreferences settings = this.context.getSharedPreferences(TapjoyConstants.TJC_PREFERENCE, 0);
        SharedPreferences.Editor editor = settings.edit();
        editor.putInt(TapjoyConstants.PREF_LAST_TAP_POINTS, total);
        editor.commit();
    }

    public int getLocalTapPointsTotal() {
        SharedPreferences settings = this.context.getSharedPreferences(TapjoyConstants.TJC_PREFERENCE, 0);
        int total = settings.getInt(TapjoyConstants.PREF_LAST_TAP_POINTS, -9999);
        return total;
    }

    public void getTapPoints(TapjoyNotifier notifier) {
        tapjoyNotifier = notifier;
        new Thread(new Runnable() {
            @Override
            public void run() {
                boolean returnValue = false;
                TapjoyHttpURLResponse response = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_USERDATA_URL_PATH, TapjoyConnectCore.getURLParams());
                if (response.response != null) {
                    returnValue = TJPoints.this.handleGetPointsResponse(response.response);
                }
                if (!returnValue) {
                    TJPoints.tapjoyNotifier.getUpdatePointsFailed("Failed to retrieve points from server");
                }
            }
        }).start();
    }

    public void spendTapPoints(int amount, TapjoySpendPointsNotifier notifier) {
        if (amount < 0) {
            TapjoyLog.e(TAG, "spendTapPoints error: amount must be a positive number");
            return;
        }
        this.spendTapPoints = "" + amount;
        tapjoySpendPointsNotifier = notifier;
        new Thread(new Runnable() {
            @Override
            public void run() {
                boolean returnValue = false;
                Map<String, String> urlParams = TapjoyConnectCore.getURLParams();
                TapjoyUtil.safePut(urlParams, TapjoyConstants.TJC_TAP_POINTS, TJPoints.this.spendTapPoints, true);
                TapjoyHttpURLResponse response = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_SPEND_POINTS_URL_PATH, urlParams);
                if (response.response != null) {
                    returnValue = TJPoints.this.handleSpendPointsResponse(response.response);
                }
                if (!returnValue) {
                    TJPoints.tapjoySpendPointsNotifier.getSpendPointsResponseFailed("Failed to spend points.");
                }
            }
        }).start();
    }

    public void awardTapPoints(int amount, TapjoyAwardPointsNotifier notifier) {
        if (amount < 0) {
            TapjoyLog.e(TAG, "spendTapPoints error: amount must be a positive number");
            return;
        }
        this.awardTapPoints = amount;
        tapjoyAwardPointsNotifier = notifier;
        new Thread(new Runnable() {
            @Override
            public void run() {
                boolean returnValue = false;
                String guid = UUID.randomUUID().toString();
                long time = System.currentTimeMillis() / 1000;
                Map<String, String> urlParams = TapjoyConnectCore.getGenericURLParams();
                TapjoyUtil.safePut(urlParams, TapjoyConstants.TJC_TAP_POINTS, String.valueOf(TJPoints.this.awardTapPoints), true);
                TapjoyUtil.safePut(urlParams, TapjoyConstants.TJC_GUID, guid, true);
                TapjoyUtil.safePut(urlParams, "timestamp", String.valueOf(time), true);
                TapjoyUtil.safePut(urlParams, TapjoyConstants.TJC_VERIFIER, TapjoyConnectCore.getAwardPointsVerifier(time, TJPoints.this.awardTapPoints, guid), true);
                TapjoyHttpURLResponse response = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_AWARD_POINTS_URL_PATH, urlParams);
                if (response.response != null) {
                    returnValue = TJPoints.this.handleAwardPointsResponse(response.response);
                }
                if (!returnValue) {
                    TJPoints.tapjoyAwardPointsNotifier.getAwardPointsResponseFailed("Failed to award points.");
                }
            }
        }).start();
    }

    public void setEarnedPointsNotifier(TapjoyEarnedPointsNotifier notifier) {
        tapjoyEarnedPointsNotifier = notifier;
    }

    private synchronized boolean handleGetPointsResponse(String response) {
        boolean z;
        Document document = TapjoyUtil.buildDocument(response);
        if (document != null) {
            String nodeValue = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Success"));
            if (nodeValue != null && nodeValue.equals("true")) {
                String points = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("TapPoints"));
                String name = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("CurrencyName"));
                if (points != null && name != null) {
                    try {
                        int pointTotal = Integer.parseInt(points);
                        int lastLocalPointTotal = getLocalTapPointsTotal();
                        if (tapjoyEarnedPointsNotifier != null && lastLocalPointTotal != -9999 && pointTotal > lastLocalPointTotal) {
                            TapjoyLog.i(TAG, "earned: " + (pointTotal - lastLocalPointTotal));
                            tapjoyEarnedPointsNotifier.earnedTapPoints(pointTotal - lastLocalPointTotal);
                        }
                        saveTapPointsTotal(Integer.parseInt(points));
                        tapjoyNotifier.getUpdatePoints(name, Integer.parseInt(points));
                        z = true;
                    } catch (Exception e) {
                        TapjoyLog.e(TAG, "Error parsing XML and calling notifier: " + e.toString());
                        z = false;
                    }
                } else {
                    TapjoyLog.e(TAG, "Invalid XML: Missing tags.");
                }
            } else {
                TapjoyLog.e(TAG, "Invalid XML: Missing <Success> tag.");
            }
            z = false;
        } else {
            z = false;
        }
        return z;
    }

    private boolean handleSpendPointsResponse(String response) {
        Document document = TapjoyUtil.buildDocument(response);
        if (document != null) {
            String nodeValue = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Success"));
            if (nodeValue != null && nodeValue.equals("true")) {
                String pointsTotal = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("TapPoints"));
                String currencyName = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("CurrencyName"));
                if (pointsTotal != null && currencyName != null) {
                    saveTapPointsTotal(Integer.parseInt(pointsTotal));
                    tapjoySpendPointsNotifier.getSpendPointsResponse(currencyName, Integer.parseInt(pointsTotal));
                    return true;
                }
                TapjoyLog.e(TAG, "Invalid XML: Missing tags.");
            } else {
                if (nodeValue != null && nodeValue.endsWith("false")) {
                    String message = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Message"));
                    TapjoyLog.i(TAG, message);
                    tapjoySpendPointsNotifier.getSpendPointsResponseFailed(message);
                    return true;
                }
                TapjoyLog.e(TAG, "Invalid XML: Missing <Success> tag.");
            }
        }
        return false;
    }

    private boolean handleAwardPointsResponse(String response) {
        Document document = TapjoyUtil.buildDocument(response);
        if (document != null) {
            String nodeValue = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Success"));
            if (nodeValue != null && nodeValue.equals("true")) {
                String pointsTotal = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("TapPoints"));
                String currencyName = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("CurrencyName"));
                if (pointsTotal != null && currencyName != null) {
                    saveTapPointsTotal(Integer.parseInt(pointsTotal));
                    tapjoyAwardPointsNotifier.getAwardPointsResponse(currencyName, Integer.parseInt(pointsTotal));
                    return true;
                }
                TapjoyLog.e(TAG, "Invalid XML: Missing tags.");
            } else {
                if (nodeValue != null && nodeValue.endsWith("false")) {
                    String message = TapjoyUtil.getNodeTrimValue(document.getElementsByTagName("Message"));
                    TapjoyLog.i(TAG, message);
                    tapjoyAwardPointsNotifier.getAwardPointsResponseFailed(message);
                    return true;
                }
                TapjoyLog.e(TAG, "Invalid XML: Missing <Success> tag.");
            }
        }
        return false;
    }
}
