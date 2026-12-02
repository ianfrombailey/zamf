package com.tapjoy;

import android.content.Context;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.os.Environment;
import android.util.Log;
import java.io.BufferedInputStream;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.SocketTimeoutException;
import java.net.URL;
import java.net.URLConnection;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Map;
import java.util.Set;
import java.util.Vector;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

public class TapjoyVideo {
    private static final String TAG = "TapjoyVideo";
    private static TapjoyVideo tapjoyVideo = null;
    private static TapjoyVideoNotifier tapjoyVideoNotifier;
    private static Bitmap watermarkImage;
    private static final String watermarkURL = "https://s3.amazonaws.com/tapjoy/videos/assets/watermark.png";
    private Hashtable<String, TapjoyVideoObject> cachedVideos;
    Context context;
    private String imageCacheDir;
    private Hashtable<String, TapjoyVideoObject> uncachedVideos;
    private String videoCacheDir;
    private Vector<String> videoQueue;
    private TapjoyVideoObject videoToPlay;
    private int videoCacheLimit = 5;
    private boolean cacheAuto = false;
    private boolean initialized = false;
    private boolean cacheWifi = false;
    private boolean cache3g = false;

    public TapjoyVideo(Context applicationContext) {
        this.videoCacheDir = null;
        this.imageCacheDir = null;
        this.context = applicationContext;
        tapjoyVideo = this;
        if (Environment.getExternalStorageDirectory() != null) {
            this.videoCacheDir = Environment.getExternalStorageDirectory().toString() + "/tjcache/data/";
            this.imageCacheDir = Environment.getExternalStorageDirectory().toString() + "/tjcache/tmp/";
            TapjoyUtil.deleteFileOrDirectory(new File(Environment.getExternalStorageDirectory().toString() + "/tapjoy/"));
            TapjoyUtil.deleteFileOrDirectory(new File(this.imageCacheDir));
        }
        this.videoQueue = new Vector<>();
        this.uncachedVideos = new Hashtable<>();
        this.cachedVideos = new Hashtable<>();
        if (TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.VIDEO_CACHE_COUNT) != null && TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.VIDEO_CACHE_COUNT).length() > 0) {
            try {
                TapjoyLog.i(TAG, "Setting video cache count to: " + TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.VIDEO_CACHE_COUNT));
                int count = Integer.parseInt(TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.VIDEO_CACHE_COUNT));
                setVideoCacheCount(count);
            } catch (Exception e) {
                TapjoyLog.e(TAG, "Error, invalid value for video_cache_count: " + TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.VIDEO_CACHE_COUNT));
            }
        }
        init();
    }

    public static TapjoyVideo getInstance() {
        return tapjoyVideo;
    }

    public void setVideoCacheCount(int count) {
        this.videoCacheLimit = count;
    }

    public void enableVideoCache(boolean enable) {
    }

    public void initVideoAd(TapjoyVideoNotifier notifier) {
        initVideoAd(notifier, false);
    }

    public void initVideoAd(TapjoyVideoNotifier notifier, boolean skipCaching) {
        tapjoyVideoNotifier = notifier;
        if (notifier == null) {
            Log.e(TAG, "Error during initVideoAd -- TapjoyVideoNotifier is null");
        } else {
            cacheVideos();
        }
    }

    public void init() {
        TapjoyLog.i(TAG, "initVideoAd");
        if (TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.DISABLE_VIDEOS) != null && TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.DISABLE_VIDEOS).equals("true")) {
            TapjoyLog.i(TAG, "disable_videos: " + TapjoyConnectCore.getFlagValue(TapjoyConnectFlag.DISABLE_VIDEOS) + ". Aborting video initializing... ");
            TapjoyConnectCore.setVideoEnabled(false);
        } else {
            setVideoIDs();
            new Thread(new Runnable() {
                @Override
                public void run() {
                    boolean returnValue = false;
                    TapjoyHttpURLResponse response = new TapjoyURLConnection().getResponseFromURL(TapjoyConnectCore.getHostURL() + TapjoyConstants.TJC_GET_VIDEOS_URL_PATH, TapjoyConnectCore.getURLParams());
                    if (response.response != null && response.response.length() > 0) {
                        returnValue = TapjoyVideo.this.handleGetVideosResponse(response.response);
                    }
                    if (returnValue) {
                        TapjoyVideo.this.validateCachedVideos();
                        if (TapjoyVideo.watermarkURL != null && TapjoyVideo.watermarkURL.length() > 0) {
                            try {
                                URL fileURL = new URL(TapjoyVideo.watermarkURL);
                                URLConnection connection = fileURL.openConnection();
                                connection.setConnectTimeout(15000);
                                connection.setReadTimeout(25000);
                                connection.connect();
                                TapjoyVideo.watermarkImage = BitmapFactory.decodeStream(fileURL.openConnection().getInputStream());
                                connection.getInputStream().close();
                            } catch (Exception e) {
                                TapjoyLog.e(TapjoyVideo.TAG, "e: " + e.toString());
                            }
                        }
                        TapjoyVideo.this.setVideoIDs();
                        TapjoyVideo.this.initialized = true;
                        if (TapjoyVideo.this.cacheAuto) {
                            TapjoyLog.i(TapjoyVideo.TAG, "trying to cache because of cache_auto flag...");
                            TapjoyVideo.this.cacheVideos();
                        }
                        TapjoyLog.i(TapjoyVideo.TAG, "------------------------------");
                        TapjoyLog.i(TapjoyVideo.TAG, "------------------------------");
                        TapjoyLog.i(TapjoyVideo.TAG, "INIT DONE!");
                        TapjoyLog.i(TapjoyVideo.TAG, "------------------------------");
                        return;
                    }
                    TapjoyVideo.videoNotifierError(2);
                }
            }).start();
            TapjoyConnectCore.setVideoEnabled(true);
        }
    }

    private boolean handleGetVideosResponse(String response) {
        DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
        TapjoyLog.i(TAG, "========================================");
        try {
            InputStream is = new ByteArrayInputStream(response.getBytes("UTF-8"));
            DocumentBuilder documentBuilder = factory.newDocumentBuilder();
            Document document = documentBuilder.parse(is);
            document.getDocumentElement().normalize();
            NodeList nodelistParent = document.getElementsByTagName("TapjoyVideos");
            NodeList nodelist = nodelistParent.item(0).getChildNodes();
            NamedNodeMap nodeMap = nodelistParent.item(0).getAttributes();
            if (nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_AUTO) != null && nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_AUTO).getNodeValue() != null) {
                this.cacheAuto = Boolean.valueOf(nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_AUTO).getNodeValue()).booleanValue();
            }
            if (nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_WIFI) != null && nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_WIFI).getNodeValue() != null) {
                this.cacheWifi = Boolean.valueOf(nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_WIFI).getNodeValue()).booleanValue();
            }
            if (nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_MOBILE) != null && nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_MOBILE).getNodeValue() != null) {
                this.cache3g = Boolean.valueOf(nodeMap.getNamedItem(TapjoyConstants.VIDEO_ATTRIBUTE_CACHE_MOBILE).getNodeValue()).booleanValue();
            }
            TapjoyLog.i(TAG, "cacheAuto: " + this.cacheAuto);
            TapjoyLog.i(TAG, "cacheWifi: " + this.cacheWifi);
            TapjoyLog.i(TAG, "cache3g: " + this.cache3g);
            TapjoyLog.i(TAG, "nodelistParent length: " + nodelistParent.getLength());
            TapjoyLog.i(TAG, "nodelist length: " + nodelist.getLength());
            for (int i = 0; i < nodelist.getLength(); i++) {
                Node node = nodelist.item(i);
                TapjoyVideoObject videoObject = new TapjoyVideoObject();
                if (node != null && node.getNodeType() == 1) {
                    Element element = (Element) node;
                    String value = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("ClickURL"));
                    if (value != null && !value.equals("")) {
                        videoObject.clickURL = value;
                    }
                    String value2 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("OfferID"));
                    if (value2 != null && !value2.equals("")) {
                        videoObject.offerID = value2;
                    }
                    String value3 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("Name"));
                    if (value3 != null && !value3.equals("")) {
                        videoObject.videoAdName = value3;
                    }
                    String value4 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("Amount"));
                    if (value4 != null && !value4.equals("")) {
                        videoObject.currencyAmount = value4;
                    }
                    String value5 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("CurrencyName"));
                    if (value5 != null && !value5.equals("")) {
                        videoObject.currencyName = value5;
                    }
                    String value6 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("VideoURL"));
                    if (value6 != null && !value6.equals("")) {
                        videoObject.videoURL = value6;
                    }
                    String value7 = TapjoyUtil.getNodeTrimValue(element.getElementsByTagName("IconURL"));
                    if (value7 != null && !value7.equals("")) {
                        videoObject.iconURL = value7;
                    }
                    TapjoyLog.i(TAG, "-----");
                    TapjoyLog.i(TAG, "videoObject.offerID: " + videoObject.offerID);
                    TapjoyLog.i(TAG, "videoObject.videoAdName: " + videoObject.videoAdName);
                    TapjoyLog.i(TAG, "videoObject.videoURL: " + videoObject.videoURL);
                    NodeList buttonData = element.getElementsByTagName("Buttons");
                    NodeList itemNodeList = buttonData.item(0).getChildNodes();
                    for (int j = 0; j < itemNodeList.getLength(); j++) {
                        NodeList child = itemNodeList.item(j).getChildNodes();
                        if (child.getLength() != 0) {
                            String name = "";
                            String url = "";
                            for (int k = 0; k < child.getLength(); k++) {
                                if (((Element) child.item(k)) != null) {
                                    String tagName = ((Element) child.item(k)).getTagName();
                                    if (tagName.equals("Name") && child.item(k).getFirstChild() != null) {
                                        name = child.item(k).getFirstChild().getNodeValue();
                                    } else if (tagName.equals("URL") && child.item(k).getFirstChild() != null) {
                                        url = child.item(k).getFirstChild().getNodeValue();
                                    }
                                }
                            }
                            TapjoyLog.i(TAG, "name: " + name + ", url: " + url);
                            videoObject.addButton(name, url);
                        }
                    }
                    this.videoQueue.addElement(videoObject.offerID);
                    this.uncachedVideos.put(videoObject.offerID, videoObject);
                }
            }
            TapjoyLog.i(TAG, "========================================");
            return true;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Error parsing XML: " + e.toString());
            return false;
        }
    }

    public TapjoyVideoObject getCurrentVideoData() {
        return this.videoToPlay;
    }

    public boolean startVideo(String videoID, String currencyName, String currencyAmount, String clickURL, String webviewURL, String videoURL) {
        File video;
        boolean cachedVideo = true;
        TapjoyLog.i(TAG, "Starting video activity with video: " + videoID);
        if (videoID == null || clickURL == null || webviewURL == null || videoID.length() == 0 || clickURL.length() == 0 || webviewURL.length() == 0) {
            TapjoyLog.i(TAG, "aborting video playback... invalid or missing parameter");
            return false;
        }
        this.videoToPlay = this.cachedVideos.get(videoID);
        if (this.videoToPlay == null) {
            TapjoyLog.i(TAG, "video not cached... checking uncached videos");
            this.videoToPlay = this.uncachedVideos.get(videoID);
            if (this.videoToPlay == null) {
                if (videoURL != null && videoURL.length() > 0) {
                    TapjoyVideoObject newVideo = new TapjoyVideoObject();
                    newVideo.offerID = videoID;
                    newVideo.currencyName = currencyName;
                    newVideo.currencyAmount = currencyAmount;
                    newVideo.clickURL = clickURL;
                    newVideo.webviewURL = webviewURL;
                    newVideo.videoURL = videoURL;
                    this.uncachedVideos.put(videoID, newVideo);
                    this.videoToPlay = this.uncachedVideos.get(videoID);
                } else {
                    TapjoyLog.e(TAG, "no video data and no video url - aborting playback...");
                    return false;
                }
            }
            cachedVideo = false;
        }
        this.videoToPlay.currencyName = currencyName;
        this.videoToPlay.currencyAmount = currencyAmount;
        this.videoToPlay.clickURL = clickURL;
        this.videoToPlay.webviewURL = webviewURL;
        this.videoToPlay.videoURL = videoURL;
        TapjoyLog.i(TAG, "videoToPlay: " + this.videoToPlay.offerID);
        TapjoyLog.i(TAG, "amount: " + this.videoToPlay.currencyAmount);
        TapjoyLog.i(TAG, "currency: " + this.videoToPlay.currencyName);
        TapjoyLog.i(TAG, "clickURL: " + this.videoToPlay.clickURL);
        TapjoyLog.i(TAG, "location: " + this.videoToPlay.dataLocation);
        TapjoyLog.i(TAG, "webviewURL: " + this.videoToPlay.webviewURL);
        TapjoyLog.i(TAG, "videoURL: " + this.videoToPlay.videoURL);
        if (cachedVideo && this.videoToPlay.dataLocation != null && ((video = new File(this.videoToPlay.dataLocation)) == null || !video.exists())) {
            TapjoyLog.e(TAG, "video file does not exist.");
            return false;
        }
        Intent videoIntent = new Intent(this.context, TapjoyVideoView.class);
        videoIntent.setFlags(268435456);
        videoIntent.putExtra(TapjoyConstants.EXTRA_VIDEO_DATA, this.videoToPlay);
        this.context.startActivity(videoIntent);
        return true;
    }

    public void cacheVideos() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                TapjoyLog.i(TapjoyVideo.TAG, "--- cacheAllVideos called ---");
                int elapsed = 0;
                while (!TapjoyVideo.this.initialized) {
                    try {
                        Thread.sleep(500L);
                        elapsed += 500L;
                        if (elapsed > 10000L) {
                            TapjoyLog.e(TapjoyVideo.TAG, "Error during cacheVideos.  Timeout while waiting for initVideos to finish.");
                            return;
                        }
                        continue;
                    } catch (Exception e) {
                        TapjoyLog.e(TapjoyVideo.TAG, "Exception in cacheAllVideos: " + e.toString());
                    }
                }
                TapjoyLog.i(TapjoyVideo.TAG, "cacheVideos connection_type: " + TapjoyConnectCore.getConnectionType());
                TapjoyLog.i(TapjoyVideo.TAG, "cache3g: " + TapjoyVideo.this.cache3g);
                TapjoyLog.i(TapjoyVideo.TAG, "cacheWifi: " + TapjoyVideo.this.cacheWifi);
                if ((TapjoyVideo.this.cache3g && TapjoyConnectCore.getConnectionType().equals(TapjoyConstants.TJC_CONNECTION_TYPE_MOBILE)) || (TapjoyVideo.this.cacheWifi && TapjoyConnectCore.getConnectionType().equals(TapjoyConstants.TJC_CONNECTION_TYPE_WIFI))) {
                    String state = Environment.getExternalStorageState();
                    if ("mounted".equals(state)) {
                        while (TapjoyVideo.this.cachedVideos.size() < TapjoyVideo.this.videoCacheLimit && TapjoyVideo.this.videoQueue.size() > 0) {
                            String url = ((TapjoyVideoObject) TapjoyVideo.this.uncachedVideos.get(TapjoyVideo.this.videoQueue.elementAt(0))).videoURL;
                            TapjoyVideo.this.cacheVideoFromURL(url);
                        }
                    } else {
                        TapjoyLog.i(TapjoyVideo.TAG, "Media storage unavailable.  Aborting caching videos.");
                        TapjoyVideo.videoNotifierError(1);
                        return;
                    }
                } else {
                    TapjoyLog.i(TapjoyVideo.TAG, " * Skipping caching videos because of video flags and connection_type...");
                }
                TapjoyVideo.this.printCachedVideos();
            }
        }).start();
    }

    private void printCachedVideos() {
        TapjoyLog.i(TAG, "cachedVideos size: " + this.cachedVideos.size());
        Set<Map.Entry<String, TapjoyVideoObject>> entries = this.cachedVideos.entrySet();
        for (Map.Entry<String, TapjoyVideoObject> item : entries) {
            TapjoyLog.i(TAG, "key: " + item.getKey() + ", name: " + item.getValue().videoAdName);
        }
    }

    private void cacheVideoFromURL(String url) {
        TapjoyLog.i(TAG, "download and cache video from: " + url);
        long time = System.currentTimeMillis();
        boolean networkTimeout = false;
        boolean downloadError = false;
        BufferedInputStream inputStream = null;
        OutputStream out = null;
        File savedFile = null;
        try {
            URL fileURL = new URL(url);
            URLConnection connection = fileURL.openConnection();
            connection.setConnectTimeout(15000);
            connection.setReadTimeout(30000);
            connection.connect();
            inputStream = new BufferedInputStream(connection.getInputStream());
            File fileDir = new File(this.videoCacheDir);
            String path = url.substring(0, url.lastIndexOf("/") + 1);
            String fileName = url.substring(url.lastIndexOf("/") + 1);
            fileName = fileName.substring(0, fileName.indexOf(46));
            TapjoyLog.i(TAG, "fileDir: " + fileDir);
            TapjoyLog.i(TAG, "path: " + path);
            TapjoyLog.i(TAG, "file name: " + fileName);
            if (fileDir.mkdirs()) {
                TapjoyLog.i(TAG, "created directory at: " + fileDir.getPath());
            }
            savedFile = new File(this.videoCacheDir, fileName);
            out = new FileOutputStream(savedFile);
            TapjoyLog.i(TAG, "downloading video file to: " + savedFile.toString());
            byte[] buf = new byte[1024];
            while (true) {
                int len = inputStream.read(buf);
                if (len == -1) {
                    break;
                }
                out.write(buf, 0, len);
            }
            out.close();
            inputStream.close();
            TapjoyLog.i(TAG, "FILE SIZE: " + savedFile.length());
            if (savedFile.length() == 0) {
                networkTimeout = true;
            }
        } catch (SocketTimeoutException e) {
            TapjoyLog.e(TAG, "Network timeout: " + e.toString());
            networkTimeout = true;
            downloadError = true;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "Error caching video file: " + e.toString());
            downloadError = true;
        }
        if (networkTimeout) {
            TapjoyLog.i(TAG, "Network timeout");
            try {
                inputStream.close();
                out.close();
            } catch (Exception e9) {
            }
        }
        if (!networkTimeout && !downloadError) {
            try {
                String key = this.videoQueue.elementAt(0);
                TapjoyVideoObject newVideo = this.uncachedVideos.get(key);
                newVideo.dataLocation = savedFile.getAbsolutePath();
                this.cachedVideos.put(key, newVideo);
                this.uncachedVideos.remove(key);
                this.videoQueue.removeElementAt(0);
                setVideoIDs();
                TapjoyLog.i(TAG, "video cached in: " + (System.currentTimeMillis() - time) + "ms");
                return;
            } catch (Exception e10) {
                TapjoyLog.e(TAG, "error caching video ???: " + e10.toString());
                return;
            }
        }
        videoNotifierError(2);
    }

    private void setVideoIDs() {
        String videoIDs = "";
        if (this.cachedVideos != null && this.cachedVideos.size() > 0) {
            Enumeration<String> keys = this.cachedVideos.keys();
            while (keys.hasMoreElements()) {
                String key = keys.nextElement();
                videoIDs = videoIDs + key;
                if (keys.hasMoreElements()) {
                    videoIDs = videoIDs + ",";
                }
            }
            TapjoyLog.i(TAG, "cachedVideos size: " + this.cachedVideos.size());
        }
        TapjoyLog.i(TAG, "videoIDs: [" + videoIDs + "]");
        TapjoyConnectCore.setVideoIDs(videoIDs);
    }

    private boolean validateCachedVideos() {
        boolean proceed = true;
        File[] cachedFilesOnDisk = new File(this.videoCacheDir).listFiles();
        if (this.uncachedVideos == null) {
            TapjoyLog.e(TAG, "Error: uncachedVideos is null");
            proceed = false;
        }
        if (this.cachedVideos == null) {
            TapjoyLog.e(TAG, "Error: cachedVideos is null");
            proceed = false;
        }
        if (this.videoQueue == null) {
            TapjoyLog.e(TAG, "Error: videoQueue is null");
            proceed = false;
        }
        if (!proceed || cachedFilesOnDisk == null) {
            return false;
        }
        for (int i = 0; i < cachedFilesOnDisk.length; i++) {
            String key = cachedFilesOnDisk[i].getName();
            TapjoyLog.i(TAG, "-----");
            TapjoyLog.i(TAG, "Examining cached file[" + i + "]: " + cachedFilesOnDisk[i].getAbsolutePath() + " --- " + cachedFilesOnDisk[i].getName());
            if (this.uncachedVideos.containsKey(key)) {
                TapjoyLog.i(TAG, "Local file found");
                TapjoyVideoObject videoObject = this.uncachedVideos.get(key);
                if (videoObject != null) {
                    String contentLength = new TapjoyURLConnection().getContentLength(videoObject.videoURL);
                    TapjoyLog.i(TAG, "local file size: " + cachedFilesOnDisk[i].length() + " vs. target: " + contentLength);
                    if (contentLength != null && Integer.parseInt(contentLength) == cachedFilesOnDisk[i].length()) {
                        videoObject.dataLocation = cachedFilesOnDisk[i].getAbsolutePath();
                        this.cachedVideos.put(key, videoObject);
                        this.uncachedVideos.remove(key);
                        this.videoQueue.remove(key);
                        TapjoyLog.i(TAG, "VIDEO PREVIOUSLY CACHED -- " + key + ", location: " + videoObject.dataLocation);
                    } else {
                        TapjoyLog.i(TAG, "file size mismatch --- deleting video: " + cachedFilesOnDisk[i].getAbsolutePath());
                        TapjoyUtil.deleteFileOrDirectory(cachedFilesOnDisk[i]);
                    }
                }
            } else {
                TapjoyLog.i(TAG, "VIDEO EXPIRED? removing video from cache: " + key + " --- " + cachedFilesOnDisk[i].getAbsolutePath());
                TapjoyUtil.deleteFileOrDirectory(cachedFilesOnDisk[i]);
            }
        }
        return true;
    }

    public void setVideoNotifier(TapjoyVideoNotifier notifier) {
        tapjoyVideoNotifier = notifier;
    }

    public static void videoNotifierError(int error) {
        if (tapjoyVideoNotifier != null) {
            tapjoyVideoNotifier.videoError(error);
        }
    }

    public static void videoNotifierStart() {
        if (tapjoyVideoNotifier != null) {
            tapjoyVideoNotifier.videoStart();
        }
    }

    public static void videoNotifierComplete() {
        if (tapjoyVideoNotifier != null) {
            tapjoyVideoNotifier.videoComplete();
        }
    }

    public static Bitmap getWatermarkImage() {
        return watermarkImage;
    }
}
