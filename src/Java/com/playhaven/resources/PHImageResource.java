package com.playhaven.resources;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.util.Base64;
import com.playhaven.src.common.PHAsyncRequest;
import java.util.Hashtable;
import java.util.Iterator;

public class PHImageResource extends PHResource {
    private Hashtable<Integer, Bitmap> cached_images = new Hashtable<>();
    private Hashtable<Integer, String> data_map = new Hashtable<>();
    protected int densityType = 160;

    private Bitmap getClosestImage(int i) {
        int i2;
        if (this.data_map.size() == 0) {
            return null;
        }
        int i3 = PHAsyncRequest.INFINITE_REDIRECTS;
        int iIntValue = 160;
        Iterator<Integer> it = this.data_map.keySet().iterator();
        while (true) {
            int i4 = i3;
            i2 = iIntValue;
            if (!it.hasNext()) {
                break;
            }
            Integer next = it.next();
            int iAbs = Math.abs(next.intValue() - i);
            if (iAbs < i4) {
                iIntValue = next.intValue();
                i3 = iAbs;
            } else {
                iIntValue = i2;
                i3 = i4;
            }
        }
        byte[] data = getData(i2);
        if (data == null) {
            return null;
        }
        Bitmap bitmapDecodeByteArray = BitmapFactory.decodeByteArray(data, 0, data.length);
        if (bitmapDecodeByteArray == null) {
            return bitmapDecodeByteArray;
        }
        bitmapDecodeByteArray.setDensity(i2);
        return bitmapDecodeByteArray;
    }

    private Bitmap loadImage() throws ArrayIndexOutOfBoundsException {
        Bitmap closestImage = this.cached_images.get(new Integer(this.densityType));
        if (closestImage == null) {
            closestImage = getClosestImage(this.densityType);
            if (closestImage == null) {
                throw new ArrayIndexOutOfBoundsException("You have not specified image data for the requested density or the image data is invalid");
            }
            this.cached_images.put(new Integer(this.densityType), closestImage);
        }
        return closestImage;
    }

    @Override
    public byte[] getData() {
        throw new UnsupportedOperationException("You must use getData(density) when loading images");
    }

    public byte[] getData(int i) {
        String str = this.data_map.get(new Integer(i));
        if (str == null) {
            return null;
        }
        return Base64.decode(str.getBytes(), 1);
    }

    public Bitmap loadImage(int i) throws ArrayIndexOutOfBoundsException {
        this.densityType = i;
        return loadImage();
    }

    public void setDataStr(int i, String str) {
        if (str != null) {
            this.data_map.put(new Integer(i), str);
        }
    }

    @Override
    public void setDataStr(String str) {
        throw new UnsupportedOperationException("You must use setDataStr(density, data) when setting image data");
    }

    public void setDataStr(int[] iArr, String str) {
        for (int i : iArr) {
            setDataStr(i, str);
        }
    }
}
