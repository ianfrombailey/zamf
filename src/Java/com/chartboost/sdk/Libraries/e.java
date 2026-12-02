package com.chartboost.sdk.Libraries;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.Drawable;
import android.os.AsyncTask;
import android.os.Bundle;
import android.os.Environment;
import android.util.Log;
import android.widget.ImageView;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.impl.j;
import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FilterInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.lang.ref.WeakReference;
import org.apache.http.HttpEntity;
import org.apache.http.HttpResponse;
import org.apache.http.client.HttpClient;
import org.apache.http.client.methods.HttpGet;

public class e {
    private static e a = null;
    private d b = new d(Chartboost.sharedChartboost().getContext());
    private com.chartboost.sdk.Libraries.a c = new com.chartboost.sdk.Libraries.a();

    public interface b {
        void a(com.chartboost.sdk.Libraries.a$a c0000a, Bundle bundle);
    }

    public static synchronized e a() {
        if (a == null) {
            a = new e();
        }
        return a;
    }

    static com.chartboost.sdk.Libraries.a a(e eVar) {
        return eVar.c;
    }

    private e() {
    }

    public void b() {
        this.b.a();
        this.c.a();
    }

    public void a(String str, String str2, b bVar, ImageView imageView, Bundle bundle) {
        com.chartboost.sdk.Libraries.a$a c0000aA = null;
        boolean z = bundle != null ? bundle.getBoolean("paramNoMemoryCache") : false;
        // memory cache first, then the disk cache (which goes into the memory cache unless asked not to)
        try {
            if (!z) {
                c0000aA = this.c.a(str2);
            }
            if (c0000aA == null) {
                c0000aA = a(str2);
                if (c0000aA != null) {
                    c0000aA.a(!z);
                    if (!z) {
                        this.c.a(str2, c0000aA);
                    }
                }
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
        if (c0000aA != null) {
            if (imageView != null) {
                imageView.setImageBitmap(c0000aA.b());
            }
            if (bVar != null) {
                bVar.a(c0000aA, bundle);
            }
            return;
        }
        new a(this, imageView, bVar, str2, bundle).execute(new String[]{str});
    }

    static class a extends AsyncTask {
        final e a;

        private String b;
        private final WeakReference<ImageView> c;
        private b d;
        private String e;
        private Bundle f;

        @Override
        protected Object doInBackground(Object... objArr) {
            return a((String[]) objArr);
        }

        @Override
        protected void onPostExecute(Object obj) {
            a((com.chartboost.sdk.Libraries.a$a) obj);
        }

        public a(e a, ImageView imageView, b bVar, String str, Bundle bundle) {
            this.a = a;
            this.c = new WeakReference<>(imageView);
            c cVar = new c(this);
            if (imageView != null) {
                imageView.setImageDrawable(cVar);
            }
            this.e = str;
            this.d = bVar;
            this.f = bundle;
        }

        // the disk cache first, then a download saved to disk and read back (android's ImageDownloader sample)
        protected com.chartboost.sdk.Libraries.a$a a(String... strArr) {
            this.b = strArr[0];
            boolean z = this.f != null ? this.f.getBoolean("paramNoMemoryCache") : false;
            com.chartboost.sdk.Libraries.a$a c0000aA = null;
            try {
                c0000aA = this.a.a(this.e);
                if (c0000aA != null) {
                    c0000aA.a(!z);
                }
            } catch (Exception e) {
                e.printStackTrace();
            }
            if (c0000aA != null) {
                return c0000aA;
            }
            HttpClient httpClientB = j.b();
            HttpGet httpGet = new HttpGet(this.b);
            try {
                HttpResponse httpResponseExecute = httpClientB.execute(httpGet);
                int statusCode = httpResponseExecute.getStatusLine().getStatusCode();
                if (statusCode != 200) {
                    Log.w("ImageDownloader", "Error " + statusCode + " while retrieving bitmap from " + this.b);
                    return null;
                }
                HttpEntity entity = httpResponseExecute.getEntity();
                if (entity != null) {
                    InputStream content = null;
                    try {
                        content = entity.getContent();
                        this.a.a(this.e, new e$e(content));
                        com.chartboost.sdk.Libraries.a$a c0000aA2 = null;
                        try {
                            c0000aA2 = this.a.a(this.e);
                            if (c0000aA2 != null) {
                                c0000aA2.a(!z);
                                if (!z) {
                                    com.chartboost.sdk.Libraries.e.a(this.a).a(this.e, c0000aA2);
                                }
                            }
                        } catch (Exception e5) {
                            e5.printStackTrace();
                        }
                        return c0000aA2;
                    } finally {
                        if (content != null) {
                            content.close();
                        }
                        entity.consumeContent();
                    }
                }
            } catch (IOException e2) {
                httpGet.abort();
                Log.w("CBWebImageCache", "I/O error while retrieving bitmap from " + this.b, e2);
            } catch (IllegalStateException e3) {
                httpGet.abort();
                Log.w("CBWebImageCache", "Incorrect URL: " + this.b);
            } catch (Exception e4) {
                httpGet.abort();
                Log.w("CBWebImageCache", "Error while retrieving bitmap from " + this.b, e4);
            }
            return null;
        }

        protected void a(com.chartboost.sdk.Libraries.a$a c0000a) {
            if (!isCancelled()) {
                if (c0000a != null) {
                    try {
                        com.chartboost.sdk.Libraries.e.a(this.a).a(this.e, c0000a);
                    } catch (Exception e) {
                        e.printStackTrace();
                    }
                }
                if (this.c != null) {
                    ImageView imageView = this.c.get();
                    if (this == com.chartboost.sdk.Libraries.e.a(imageView)) {
                        imageView.setImageBitmap(c0000a.b());
                    }
                }
                if (this.d != null) {
                    this.d.a(c0000a, this.f);
                }
            }
        }
    }

    static a a(ImageView imageView) {
        return b(imageView);
    }

    private static a b(ImageView imageView) {
        if (imageView != null) {
            Drawable drawable = imageView.getDrawable();
            if (drawable instanceof c) {
                return ((c) drawable).a();
            }
        }
        return null;
    }

    static class c extends BitmapDrawable {
        private final WeakReference<a> a;

        public c(a aVar) {
            this.a = new WeakReference<>(aVar);
        }

        public a a() {
            return this.a.get();
        }
    }

    protected com.chartboost.sdk.Libraries.a$a a(String str) throws IOException {
        Bitmap bitmapDecodeByteArray = null;
        File fileA = this.b.a(String.valueOf(str) + ".png");
        if (!fileA.exists()) {
            return null;
        }
        BufferedInputStream bufferedInputStream = new BufferedInputStream(new FileInputStream(fileA));
        long length = fileA.length();
        if (length > 2147483647L) {
            throw new IOException("Cannot read files larger than 2147483647 bytes");
        }
        int i = (int) length;
        byte[] bArr = new byte[i];
        bufferedInputStream.read(bArr, 0, i);
        bufferedInputStream.close();
        BitmapFactory.Options options = new BitmapFactory.Options();
        options.inJustDecodeBounds = true;
        BitmapFactory.decodeByteArray(bArr, 0, bArr.length, options);
        BitmapFactory.Options options2 = new BitmapFactory.Options();
        options2.inJustDecodeBounds = false;
        options2.inDither = false;
        options2.inPurgeable = true;
        options2.inInputShareable = true;
        options2.inTempStorage = new byte[32768];
        options2.inSampleSize = 1;
        while (options2.inSampleSize < 64) {
            // halve the size until it fits in memory
            try {
                bitmapDecodeByteArray = BitmapFactory.decodeByteArray(bArr, 0, bArr.length, options2);
                break;
            } catch (OutOfMemoryError e2) {
                options2.inSampleSize *= 2;
            } catch (Exception e) {
                return null;
            }
        }
        return new com.chartboost.sdk.Libraries.a$a(bitmapDecodeByteArray, options2.inSampleSize);
    }

    protected boolean a(String str, e$e c0001e) {
        FileOutputStream fileOutputStream = null;
        try {
            fileOutputStream = new FileOutputStream(this.b.a(String.valueOf(str) + ".png"));
            byte[] bArr = new byte[4096];
            while (true) {
                int i = c0001e.read(bArr);
                if (i == -1) {
                    break;
                }
                fileOutputStream.write(bArr, 0, i);
            }
            return true;
        } catch (Exception e2) {
            return false;
        } finally {
            if (fileOutputStream != null) {
                try {
                    fileOutputStream.close();
                } catch (Exception e) {
                }
            }
        }
    }

    private static class d {
        private File a;

        public d(Context context) {
            this.a = null;
            try {
                boolean z = context.checkCallingOrSelfPermission("android.permission.WRITE_EXTERNAL_STORAGE") == 0;
                if (z && Environment.getExternalStorageState().equals("mounted")) {
                    this.a = context.getExternalFilesDir("cache");
                }
                if (this.a != null && !this.a.exists()) {
                    this.a.mkdirs();
                }
            } catch (Exception e) {
                this.a = null;
            }
            if (this.a == null) {
                this.a = context.getCacheDir();
                if (!this.a.exists()) {
                    this.a.mkdirs();
                }
            }
        }

        public File a(String str) {
            return new File(this.a, str);
        }

        public void a() {
            try {
                File[] fileArrListFiles = this.a.listFiles();
                if (fileArrListFiles != null) {
                    for (File file : fileArrListFiles) {
                        file.delete();
                    }
                }
            } catch (Exception e) {
            }
        }
    }
}
