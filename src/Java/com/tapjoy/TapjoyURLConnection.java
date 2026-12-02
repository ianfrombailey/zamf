package com.tapjoy;

import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.Map;
import org.apache.http.HttpResponse;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.client.methods.HttpPost;
import org.apache.http.impl.client.DefaultHttpClient;

public class TapjoyURLConnection {
    private static final String TAG = "TapjoyURLConnection";
    public static final int TYPE_GET = 0;
    public static final int TYPE_POST = 1;
    public static boolean unitTestMode = false;

    public TapjoyHttpURLResponse getRedirectFromURL(String url) {
        return getResponseFromURL(url, "", 0, true);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url, Map<String, String> params) {
        return getResponseFromURL(url, TapjoyUtil.convertURLParams(params, false), 0);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url, Map<String, String> params, int type) {
        return getResponseFromURL(url, TapjoyUtil.convertURLParams(params, false), type);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url) {
        return getResponseFromURL(url, "", 0);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url, String params) {
        return getResponseFromURL(url, params, 0);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url, String params, int type) {
        return getResponseFromURL(url, params, 0, false);
    }

    public TapjoyHttpURLResponse getResponseFromURL(String url, String params, int type, boolean getRedirectOnly) {
        TapjoyHttpURLResponse tapjoyResponse = new TapjoyHttpURLResponse();
        HttpURLConnection connection = null;
        BufferedReader rd = null;
        try {
            String requestURL = url + params;
            TapjoyLog.i(TAG, "http " + (type == 0 ? "get" : "post") + ": " + requestURL);
            if (unitTestMode) {
                HttpClient client = new DefaultHttpClient();
                HttpResponse response;
                if (type == 1) {
                    HttpPost request = new HttpPost(requestURL);
                    response = client.execute(request);
                } else {
                    HttpGet request = new HttpGet(requestURL);
                    response = client.execute(request);
                }
                tapjoyResponse.statusCode = response.getStatusLine().getStatusCode();
                rd = new BufferedReader(new InputStreamReader(response.getEntity().getContent()));
            } else {
                URL httpURL = new URL(requestURL);
                connection = (HttpURLConnection) httpURL.openConnection();
                if (getRedirectOnly) {
                    connection.setInstanceFollowRedirects(false);
                }
                connection.setConnectTimeout(15000);
                connection.setReadTimeout(30000);
                if (type == 1) {
                    connection.setRequestMethod("POST");
                }
                connection.connect();
                tapjoyResponse.statusCode = connection.getResponseCode();
                if (!getRedirectOnly) {
                    rd = new BufferedReader(new InputStreamReader(connection.getInputStream()));
                }
            }
            if (!getRedirectOnly) {
                StringBuilder sb = new StringBuilder();
                while (true) {
                    String line = rd.readLine();
                    if (line == null) {
                        break;
                    }
                    sb.append(line + '\n');
                }
                tapjoyResponse.response = sb.toString();
            }
            if (tapjoyResponse.statusCode == 302) {
                tapjoyResponse.redirectURL = connection.getHeaderField("Location");
            }
            String contentLength = connection.getHeaderField("content-length");
            if (contentLength != null) {
                try {
                    tapjoyResponse.contentLength = Integer.valueOf(contentLength).intValue();
                } catch (Exception e) {
                    TapjoyLog.e(TAG, "Exception: " + e.toString());
                }
            }
            if (rd != null) {
                rd.close();
                rd = null;
            }
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Exception: " + e.toString());
            if (connection != null && tapjoyResponse.response == null) {
                try {
                    BufferedReader rd2 = new BufferedReader(new InputStreamReader(connection.getErrorStream()));
                    StringBuilder sb = new StringBuilder();
                    while (true) {
                        String line = rd2.readLine();
                        if (line == null) {
                            break;
                        }
                        sb.append(line + '\n');
                    }
                    tapjoyResponse.response = sb.toString();
                } catch (Exception ex) {
                    TapjoyLog.e(TAG, "Exception trying to get error code/content: " + ex.toString());
                }
            }
        }
        TapjoyLog.i(TAG, "--------------------");
        TapjoyLog.i(TAG, "response status: " + tapjoyResponse.statusCode);
        TapjoyLog.i(TAG, "response size: " + tapjoyResponse.contentLength);
        TapjoyLog.v(TAG, "response: ");
        TapjoyLog.v(TAG, "" + tapjoyResponse.response);
        if (tapjoyResponse.redirectURL != null && tapjoyResponse.redirectURL.length() > 0) {
            TapjoyLog.i(TAG, "redirectURL: " + tapjoyResponse.redirectURL);
        }
        TapjoyLog.i(TAG, "--------------------");
        return tapjoyResponse;
    }

    public String getContentLength(String url) {
        String contentLength = null;
        try {
            String requestURL = url.replaceAll(" ", "%20");
            TapjoyLog.i(TAG, "requestURL: " + requestURL);
            URL httpURL = new URL(requestURL);
            HttpURLConnection connection = (HttpURLConnection) httpURL.openConnection();
            connection.setConnectTimeout(15000);
            connection.setReadTimeout(30000);
            contentLength = connection.getHeaderField("content-length");
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Exception: " + e.toString());
        }
        TapjoyLog.i(TAG, "content-length: " + contentLength);
        return contentLength;
    }
}
