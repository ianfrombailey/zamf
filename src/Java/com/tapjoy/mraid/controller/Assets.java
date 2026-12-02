package com.tapjoy.mraid.controller;

import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.res.AssetManager;
import android.os.Environment;
import android.os.StatFs;
import android.util.Log;
import android.webkit.JavascriptInterface;
import com.tapjoy.TapjoyLog;
import com.tapjoy.mraid.view.MraidView;
import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import java.net.URLConnection;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.jar.JarEntry;
import java.util.jar.JarFile;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.client.methods.HttpGet;
import org.apache.http.impl.client.DefaultHttpClient;
import org.apache.http.util.ByteArrayBuffer;

public class Assets extends Abstract {
    private static final char[] HEX_CHARS = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    private static final String TAG = "MRAID Assets";
    private int imageNameCounter;

    public Assets(MraidView adView, Context c) {
        super(adView, c);
        this.imageNameCounter = 0;
    }

    @JavascriptInterface
    public void storePictureInit(final String uri) {
        AlertDialog.Builder myDialog = new AlertDialog.Builder(this.mContext);
        myDialog.setMessage("Are you sure you want to save file from " + uri + " to your SD card?");
        myDialog.setCancelable(false);
        myDialog.setPositiveButton("Yes", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface dialog, int id) {
                Assets.this.storePicture(uri);
            }
        });
        myDialog.setNegativeButton("No", (DialogInterface.OnClickListener) null);
        myDialog.show();
    }

    public void storePicture(String URI) {
        TapjoyLog.d(TAG, "Storing media from " + URI + " to device photo album.  Output directory: " + Environment.getExternalStorageDirectory() + " state: " + Environment.getExternalStorageState());
        this.imageNameCounter++;
        try {
            URL url = new URL(URI);
            String fileName = "MraidMedia" + this.imageNameCounter + ".jpg";
            File file = new File(Environment.getExternalStorageDirectory().toString() + "/" + fileName);
            long startTime = System.currentTimeMillis();
            Log.d(TAG, "download beginning");
            Log.d(TAG, "download url:" + url);
            Log.d(TAG, "downloaded file name:" + fileName);
            URLConnection ucon = url.openConnection();
            InputStream is = ucon.getInputStream();
            BufferedInputStream bis = new BufferedInputStream(is);
            ByteArrayBuffer baf = new ByteArrayBuffer(50);
            while (true) {
                int current = bis.read();
                if (current != -1) {
                    baf.append((byte) current);
                } else {
                    FileOutputStream fos = new FileOutputStream(file);
                    fos.write(baf.toByteArray());
                    fos.close();
                    Log.d(TAG, "download ready in" + ((System.currentTimeMillis() - startTime) / 1000) + " sec");
                    return;
                }
            }
        } catch (IOException e) {
            Log.d(TAG, "Error: " + e);
        }
    }

    public String copyTextFromJarIntoAssetDir(String alias, String source) {
        InputStream in = null;
        try {
            URL url = Assets.class.getClassLoader().getResource(source);
            if (url == null) {
                AssetManager am = this.mContext.getAssets();
                in = am.open(source);
            } else {
                String file = url.getFile();
                if (file.startsWith("jar:")) {
                    file = file.substring(4);
                }
                if (file.startsWith("file:")) {
                    file = file.substring(5);
                }
                int pos = file.indexOf("!");
                if (pos > 0) {
                    file = file.substring(0, pos);
                }
                JarFile jf = new JarFile(file);
                JarEntry entry = jf.getJarEntry(source);
                in = jf.getInputStream(entry);
            }
            String name = writeToDisk(in, alias, false);
            return name;
        } catch (Exception e) {
            TapjoyLog.e(TAG, "copyTextFromJarIntoAssetDir: " + e.toString());
            return null;
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (Exception e2) {
                }
            }
        }
    }

    public String copyTextFromJarIntoString(String source) {
        byte[] buff = new byte[1024];
        StringBuffer buffer = new StringBuffer();
        InputStream in = null;
        try {
            URL url = Assets.class.getClassLoader().getResource(source);
            if (url == null) {
                AssetManager am = this.mContext.getAssets();
                in = am.open(source);
            } else {
                String file = url.getFile();
                if (file.startsWith("jar:")) {
                    file = file.substring(4);
                }
                if (file.startsWith("file:")) {
                    file = file.substring(5);
                }
                int pos = file.indexOf("!");
                if (pos > 0) {
                    file = file.substring(0, pos);
                }
                JarFile jf = new JarFile(file);
                JarEntry entry = jf.getJarEntry(source);
                in = jf.getInputStream(entry);
            }
            while (true) {
                int numread = in.read(buff);
                if (numread <= 0) {
                    break;
                }
                String bstring = new String(buff);
                buffer.append(bstring.substring(0, numread));
            }
            return buffer.toString();
        } catch (Exception e2) {
            TapjoyLog.d(TAG, "file exception: " + e2.toString());
            e2.printStackTrace();
            return null;
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (Exception e3) {
                }
            }
        }
    }

    public void addAsset(String alias, String url) {
        HttpEntity entity = getHttpEntity(url);
        InputStream in = null;
        try {
            in = entity.getContent();
            writeToDisk(in, alias, false);
            String str = "MraidAdController.addedAsset('" + alias + "' )";
            this.mMraidView.injectMraidJavaScript(str);
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            if (in != null) {
                try {
                    in.close();
                } catch (Exception e2) {
                }
            }
        }
        try {
            entity.consumeContent();
        } catch (Exception e3) {
            e3.printStackTrace();
        }
    }

    private HttpEntity getHttpEntity(String url) {
        try {
            DefaultHttpClient httpclient = new DefaultHttpClient();
            HttpGet httpget = new HttpGet(url);
            HttpResponse response = httpclient.execute(httpget);
            HttpEntity entity = response.getEntity();
            return entity;
        } catch (Exception e) {
            e.printStackTrace();
            return null;
        }
    }

    public int cacheRemaining() {
        File filesDir = this.mContext.getFilesDir();
        StatFs stats = new StatFs(filesDir.getPath());
        int free = stats.getFreeBlocks() * stats.getBlockSize();
        return free;
    }

    public String writeToDisk(InputStream in, String file, boolean storeInHashedDirectory) throws IllegalStateException, IOException {
        int i = 0;
        byte[] buff = new byte[1024];
        MessageDigest digest = null;
        if (storeInHashedDirectory) {
            try {
                digest = MessageDigest.getInstance("MD5");
            } catch (NoSuchAlgorithmException e) {
                e.printStackTrace();
            }
        }
        FileOutputStream out = null;
        try {
            out = getAssetOutputString(file);
            while (true) {
                int numread = in.read(buff);
                if (numread <= 0) {
                    break;
                }
                if (storeInHashedDirectory && digest != null) {
                    digest.update(buff);
                }
                out.write(buff, 0, numread);
                i++;
            }
            out.flush();
            if (out != null) {
                try {
                    out.close();
                } catch (Exception e2) {
                }
            }
            String filesDir = getFilesDir();
            if (storeInHashedDirectory && digest != null) {
                filesDir = moveToAdDirectory(file, filesDir, asHex(digest));
            }
            return filesDir + file;
        } catch (Throwable th) {
            if (out != null) {
                try {
                    out.close();
                } catch (Exception e3) {
                }
            }
            throw th;
        }
    }

    public String writeToDiskWrap(InputStream in, String file, boolean storeInHashedDirectory, String injection, String bridgePath) throws IllegalStateException, IOException {
        byte[] buff = new byte[1024];
        MessageDigest digest = null;
        if (storeInHashedDirectory) {
            try {
                digest = MessageDigest.getInstance("MD5");
            } catch (NoSuchAlgorithmException e) {
                e.printStackTrace();
            }
        }
        ByteArrayOutputStream fromFile = new ByteArrayOutputStream();
        FileOutputStream out = null;
        try {
            while (true) {
                int numread = in.read(buff);
                if (numread <= 0) {
                    break;
                }
                if (storeInHashedDirectory && digest != null) {
                    digest.update(buff);
                }
                fromFile.write(buff, 0, numread);
            }
            String wholeHTML = fromFile.toString();
            boolean hasHTMLWrap = wholeHTML.indexOf("</html>") >= 0;
            StringBuffer wholeHTMLBuffer = new StringBuffer(wholeHTML);
            if (hasHTMLWrap) {
                if (contains(wholeHTMLBuffer, "mraid.js")) {
                    replace(wholeHTMLBuffer, "mraid.js", bridgePath);
                } else if (contains(wholeHTMLBuffer, "ormma.js")) {
                    replace(wholeHTMLBuffer, "ormma.js", bridgePath);
                } else if (contains(wholeHTMLBuffer, "ormma_bridge.js")) {
                    replace(wholeHTMLBuffer, "ormma_bridge.js", bridgePath);
                }
            }
            out = getAssetOutputString(file);
            if (!hasHTMLWrap) {
                out.write("<html>".getBytes());
                out.write("<head>".getBytes());
                out.write("<meta name='viewport' content='user-scalable=no initial-scale=1.0' />".getBytes());
                out.write("<title>Advertisement</title> ".getBytes());
                out.write(("<script src=\"file://" + bridgePath + "\" type=\"text/javascript\"></script>").getBytes());
                if (injection != null) {
                    out.write("<script type=\"text/javascript\">".getBytes());
                    out.write(injection.getBytes());
                    out.write("</script>".getBytes());
                }
                out.write("</head>".getBytes());
                out.write("<body style=\"margin:0; padding:0; overflow:hidden; background-color:transparent;\">".getBytes());
                out.write("<div align=\"center\"> ".getBytes());
            }
            if (!hasHTMLWrap) {
                out.write(fromFile.toByteArray());
            } else {
                out.write(wholeHTMLBuffer.toString().getBytes());
            }
            if (!hasHTMLWrap) {
                out.write("</div> ".getBytes());
                out.write("</body> ".getBytes());
                out.write("</html> ".getBytes());
            }
            out.flush();
        } finally {
            if (fromFile != null) {
                try {
                    fromFile.close();
                } catch (Exception e) {
                }
            }
            if (out != null) {
                try {
                    out.close();
                } catch (Exception e) {
                }
            }
        }
        String filesDir = getFilesDir();
        if (storeInHashedDirectory && digest != null) {
            return moveToAdDirectory(file, filesDir, asHex(digest));
        }
        return filesDir;
    }

    private boolean contains(StringBuffer buffer, String lookForMe) {
        try {
            if (buffer.indexOf(lookForMe) >= 0) {
                return true;
            }
        } catch (Exception e) {
            TapjoyLog.d("contains", "html file does not contain " + lookForMe);
        }
        return false;
    }

    private void replace(StringBuffer buffer, String toReplace, String bridgePath) {
        int start = buffer.indexOf(toReplace);
        TapjoyLog.d("replace ", bridgePath);
        buffer.replace(start, toReplace.length() + start, "file://" + bridgePath);
    }

    private String moveToAdDirectory(String fn, String filesDir, String subDir) {
        File file = new File(filesDir + File.separator + fn);
        File adDir = new File(filesDir + File.separator + "ad");
        adDir.mkdir();
        File dir = new File(filesDir + File.separator + "ad" + File.separator + subDir);
        dir.mkdir();
        file.renameTo(new File(dir, file.getName()));
        return dir.getPath() + File.separator;
    }

    private String asHex(MessageDigest digest) {
        byte[] hash = digest.digest();
        char[] buf = new char[hash.length * 2];
        int x = 0;
        for (int i = 0; i < hash.length; i++) {
            int x2 = x + 1;
            buf[x] = HEX_CHARS[(hash[i] >>> 4) & 15];
            x = x2 + 1;
            buf[x2] = HEX_CHARS[hash[i] & 15];
        }
        return new String(buf);
    }

    private String getFilesDir() {
        return this.mContext.getFilesDir().getPath();
    }

    public FileOutputStream getAssetOutputString(String asset) throws FileNotFoundException {
        File dir = getAssetDir(getAssetPath(asset));
        dir.mkdirs();
        File file = new File(dir, getAssetName(asset));
        return new FileOutputStream(file);
    }

    public void removeAsset(String asset) {
        File dir = getAssetDir(getAssetPath(asset));
        dir.mkdirs();
        File file = new File(dir, getAssetName(asset));
        file.delete();
        String str = "MraidAdController.assetRemoved('" + asset + "' )";
        this.mMraidView.injectMraidJavaScript(str);
    }

    private File getAssetDir(String path) {
        File filesDir = this.mContext.getFilesDir();
        File newDir = new File(filesDir.getPath() + File.separator + path);
        return newDir;
    }

    private String getAssetPath(String asset) {
        int lastSep = asset.lastIndexOf(File.separatorChar);
        if (lastSep < 0) {
            return "/";
        }
        String path = asset.substring(0, asset.lastIndexOf(File.separatorChar));
        return path;
    }

    private String getAssetName(String asset) {
        int lastSep = asset.lastIndexOf(File.separatorChar);
        if (lastSep < 0) {
            return asset;
        }
        String name = asset.substring(asset.lastIndexOf(File.separatorChar) + 1);
        return name;
    }

    public String getAssetPath() {
        return "file://" + this.mContext.getFilesDir() + "/";
    }

    public static boolean deleteDirectory(String path) {
        if (path != null) {
            return deleteDirectory(new File(path));
        }
        return false;
    }

    public static boolean deleteDirectory(File path) {
        if (path.exists()) {
            File[] files = path.listFiles();
            for (int i = 0; i < files.length; i++) {
                if (files[i].isDirectory()) {
                    deleteDirectory(files[i]);
                } else {
                    files[i].delete();
                }
            }
        }
        return path.delete();
    }

    public void deleteOldAds() {
        String filesDir = getFilesDir();
        File adDir = new File(filesDir + File.separator + "ad");
        deleteDirectory(adDir);
    }

    @Override
    public void stopAllListeners() {
    }
}
