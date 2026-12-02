package com.jirbo.adcolony;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;

public class DataDownloader implements Runnable {
    public byte[] data;
    public String filepath;
    public String sha1_hash;
    public boolean success;
    public long timestamp;
    public boolean tracking_only;
    public String url;

    public static byte[] download(String url) {
        DataDownloader downloader = new DataDownloader(url, null, 0L, null);
        downloader.run();
        return downloader.data;
    }

    public static byte[] download(String url, boolean tracking_only) {
        DataDownloader downloader = new DataDownloader(url, null, 0L, null);
        downloader.tracking_only = tracking_only;
        downloader.run();
        return downloader.data;
    }

    public DataDownloader(String url, String filepath, long timestamp, String sha1_hash) {
        this.url = url;
        this.filepath = filepath;
        this.timestamp = timestamp;
        this.sha1_hash = sha1_hash;
    }

    @Override
    public void run() {
        for (int tries = 1; tries <= 3; tries++) {
            HttpURLConnection connection = null;
            try {
                long start_ms = System.currentTimeMillis();
                connection = (HttpURLConnection) new URL(this.url).openConnection();
                connection.setReadTimeout(30000);
                if (this.tracking_only) {
                    connection.setInstanceFollowRedirects(false);
                }
                if (this.filepath != null) {
                    File file = new File(this.filepath);
                    long last_modified = connection.getLastModified();
                    if (file.exists() && ((this.timestamp != 0 && this.timestamp == last_modified) || last_modified == 0)) {
                        this.success = true;
                        return;
                    }
                    this.timestamp = connection.getLastModified();
                    boolean using_wifi = NetworkStatus.usingWiFiNetwork();
                    MessageDigest sha1_calculator;
                    try {
                        sha1_calculator = MessageDigest.getInstance("SHA1");
                    } catch (Exception not_likely) {
                        AdColony.logError(not_likely.toString());
                        return;
                    }
                    String temp_filepath = this.filepath + "-" + System.currentTimeMillis() + ".tmp";
                    OutputStream out = new FileOutputStream(temp_filepath);
                    InputStream in = connection.getInputStream();
                    int content_length = connection.getContentLength();
                    byte[] buffer = new byte[1024];
                    int count = in.read(buffer, 0, 1024);
                    while (count != -1) {
                        if (content_length > 0) {
                            if (count > content_length) {
                                count = content_length;
                            }
                            content_length -= count;
                        }
                        out.write(buffer, 0, count);
                        sha1_calculator.update(buffer, 0, count);
                        count = in.read(buffer, 0, 1024);
                        if (content_length == 0) {
                            break;
                        }
                    }
                    in.close();
                    out.flush();
                    out.close();
                    long elapsed_ms = System.currentTimeMillis() - start_ms;
                    AdColony.logInfo("Downloaded " + this.url + " to " + temp_filepath + " in " + ((elapsed_ms / 100) / 10.0d) + "s");
                    File file2 = new File(temp_filepath);
                    if (this.sha1_hash != null && using_wifi) {
                        byte[] digest_bytes = sha1_calculator.digest();
                        StringBuilder hash_buffer = new StringBuilder(digest_bytes.length * 2);
                        for (byte b : digest_bytes) {
                            int left = (b >> 4) & 15;
                            int right = b & 15;
                            if (left < 10) {
                                hash_buffer.append((char) (left + 48));
                            } else {
                                hash_buffer.append((char) ((left - 10) + 97));
                            }
                            if (right < 10) {
                                hash_buffer.append((char) (right + 48));
                            } else {
                                hash_buffer.append((char) ((right - 10) + 97));
                            }
                        }
                        String current_sha1_hash = hash_buffer.toString();
                        if (!current_sha1_hash.equals(this.sha1_hash)) {
                            AdColony.logError("Incorrect hash.");
                            AdColony.logError("  Expected: " + this.sha1_hash);
                            AdColony.logError("  Current:  " + current_sha1_hash);
                            file2.delete();
                        }
                    }
                    if (file2.renameTo(new File(this.filepath))) {
                        AdColony.logDebug("Renamed to " + this.filepath);
                    } else {
                        file2.delete();
                        AdColony.logError("Error renaming " + temp_filepath + ".");
                        return;
                    }
                } else {
                    if (this.tracking_only) {
                        int code = connection.getResponseCode();
                        if (code > 0) {
                            this.data = new byte[0];
                            this.success = true;
                            return;
                        }
                    }
                    InputStream in2 = connection.getInputStream();
                    ByteArrayOutputStream out2 = new ByteArrayOutputStream();
                    byte[] buffer2 = new byte[1024];
                    for (int count2 = in2.read(buffer2, 0, 1024); count2 != -1; count2 = in2.read(buffer2, 0, 1024)) {
                        out2.write(buffer2, 0, count2);
                    }
                    out2.close();
                    this.data = out2.toByteArray();
                    in2.close();
                    long elapsed_ms2 = System.currentTimeMillis() - start_ms;
                    AdColony.logInfo("Downloaded " + this.url + " in " + ((elapsed_ms2 / 100) / 10.0d) + "s");
                }
                this.success = true;
                return;
            } catch (IOException err2) {
                if (this.tracking_only && connection != null && !connection.getURL().toString().contains(this.url)) {
                    this.data = new byte[0];
                    this.success = true;
                    return;
                }
                AdColony.logError("Download of " + this.url + " failed:\n" + err2.toString());
            } catch (Exception err) {
                System.out.println("[ADC] other error: " + err.toString());
            }
            if (tries != 3) {
                AdColony.logInfo("Trying again (" + (tries + 1) + "/3)");
            }
        }
    }
}
