package com.playhaven.resources;

import android.content.res.Resources;
import android.graphics.Bitmap;
import android.graphics.NinePatch;
import android.graphics.drawable.NinePatchDrawable;
import java.util.HashMap;

public class PHNinePatchResource extends PHImageResource {
    private HashMap<Integer, NinePatch> nine_patch_cache = new HashMap<>();

    private NinePatch loadNinePatch() throws ArrayIndexOutOfBoundsException {
        NinePatch ninePatch = this.nine_patch_cache.get(Integer.valueOf(this.densityType));
        if (ninePatch != null) {
            return ninePatch;
        }
        Bitmap bitmapLoadImage = super.loadImage(this.densityType);
        byte[] ninePatchChunk = bitmapLoadImage.getNinePatchChunk();
        if (!NinePatch.isNinePatchChunk(ninePatchChunk)) {
            return null;
        }
        NinePatch ninePatch2 = new NinePatch(bitmapLoadImage, ninePatchChunk, null);
        this.nine_patch_cache.put(Integer.valueOf(this.densityType), ninePatch2);
        return ninePatch2;
    }

    public NinePatch loadNinePatch(int i) {
        this.densityType = i;
        return loadNinePatch();
    }

    public NinePatchDrawable loadNinePatchDrawable(Resources resources, int i) throws ArrayIndexOutOfBoundsException {
        return new NinePatchDrawable(resources, loadNinePatch(i));
    }
}
