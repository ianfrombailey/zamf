package com.google.android.gms.internal;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.util.Log;
import android.widget.ImageView;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.plus.PlusClient;
import java.io.IOException;

public class dt extends ImageView implements GooglePlayServicesClient.ConnectionCallbacks, PlusClient.a {
    private int gU;
    private boolean gV;
    private boolean gW;
    private Bitmap gX;
    private PlusClient gY;
    private Uri mUri;

    static class a extends AsyncTask {
        final dt gZ;

        private final int gU;

        a(dt gZ, int i) {
            this.gZ = gZ;
            this.gU = i;
        }

        protected Bitmap a(ParcelFileDescriptor... parcelFileDescriptorArr) {
            ParcelFileDescriptor parcelFileDescriptor = parcelFileDescriptorArr[0];
            try {
                Bitmap bitmapDecodeFileDescriptor = BitmapFactory.decodeFileDescriptor(parcelFileDescriptor.getFileDescriptor());
                if (this.gU > 0) {
                    bitmapDecodeFileDescriptor = dt.b(bitmapDecodeFileDescriptor, this.gU);
                }
                return bitmapDecodeFileDescriptor;
            } finally {
                try {
                    parcelFileDescriptor.close();
                } catch (IOException e) {
                    Log.e("PlusImageView", "closed failed", e);
                }
            }
        }

        protected void b(Bitmap bitmap) {
            dt.a(this.gZ, bitmap);
            if (dt.a(this.gZ)) {
                this.gZ.setImageBitmap(dt.b(this.gZ));
            }
        }

        @Override
        protected Object doInBackground(Object[] parcelFileDescriptorArr) {
            return a((ParcelFileDescriptor[]) parcelFileDescriptorArr);
        }

        @Override
        protected void onPostExecute(Object bitmap) {
            b((Bitmap) bitmap);
        }
    }

    public dt(Context context) {
        super(context);
    }

    private static Bitmap a(Bitmap bitmap, int i) {
        double width = bitmap.getWidth();
        double height = bitmap.getHeight();
        double d = width > height ? ((double) i) / width : ((double) i) / height;
        return Bitmap.createScaledBitmap(bitmap, (int) ((width * d) + 0.5d), (int) ((d * height) + 0.5d), true);
    }

    static Bitmap a(dt dtVar, Bitmap bitmap) {
        dtVar.gX = bitmap;
        return bitmap;
    }

    static boolean a(dt dtVar) {
        return dtVar.gV;
    }

    static Bitmap b(Bitmap bitmap, int i) {
        return a(bitmap, i);
    }

    static Bitmap b(dt dtVar) {
        return dtVar.gX;
    }

    private void bc() {
        boolean z = this.mUri != null && "android.resource".equals(this.mUri.getScheme());
        if (this.gW) {
            if (this.mUri == null) {
                setImageBitmap(null);
                return;
            }
            if (z || (this.gY != null && this.gY.isConnected())) {
                if (z) {
                    setImageURI(this.mUri);
                } else {
                    this.gY.a(this, this.mUri, this.gU);
                }
                this.gW = false;
            }
        }
    }

    public void a(Uri uri, int i) {
        boolean zEquals;
        if (this.mUri == null) {
            zEquals = uri == null;
        } else {
            zEquals = this.mUri.equals(uri);
        }
        boolean z = this.gU == i;
        if (zEquals && z) {
            return;
        }
        this.mUri = uri;
        this.gU = i;
        this.gW = true;
        bc();
    }

    @Override
    public void a(ConnectionResult connectionResult, ParcelFileDescriptor parcelFileDescriptor) {
        if (connectionResult.isSuccess()) {
            this.gW = false;
            if (parcelFileDescriptor != null) {
                new a(this, this.gU).execute(parcelFileDescriptor);
            }
        }
    }

    public void a(PlusClient plusClient) {
        if (plusClient != this.gY) {
            if (this.gY != null && this.gY.isConnectionCallbacksRegistered(this)) {
                this.gY.unregisterConnectionCallbacks(this);
            }
            this.gY = plusClient;
            this.gY.registerConnectionCallbacks(this);
        }
    }

    @Override
    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        this.gV = true;
        if (this.gY != null && !this.gY.isConnectionCallbacksRegistered(this)) {
            this.gY.registerConnectionCallbacks(this);
        }
        if (this.gX != null) {
            setImageBitmap(this.gX);
        }
    }

    @Override
    public void onConnected(Bundle connectionHint) {
        bc();
    }

    @Override
    protected void onDetachedFromWindow() {
        super.onDetachedFromWindow();
        this.gV = false;
        if (this.gY == null || !this.gY.isConnectionCallbacksRegistered(this)) {
            return;
        }
        this.gY.unregisterConnectionCallbacks(this);
    }

    @Override
    public void onDisconnected() {
    }
}
