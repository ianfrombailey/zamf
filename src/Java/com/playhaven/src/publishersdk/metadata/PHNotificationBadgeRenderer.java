package com.playhaven.src.publishersdk.metadata;

import android.content.res.Resources;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.drawable.NinePatchDrawable;
import com.playhaven.resources.PHNinePatchResource;
import com.playhaven.resources.PHResourceManager;
import com.playhaven.src.common.PHConfig;
import com.playhaven.src.utils.PHConversionUtils;
import com.playhaven.src.utils.PHStringUtil;
import org.json.JSONObject;

public class PHNotificationBadgeRenderer extends PHNotificationRenderer {
    private final float TEXT_SIZE = 17.0f;
    private final float TEXT_SIZE_REDUCE = 8.0f;
    private NinePatchDrawable badgeImage;
    private Paint whitePaint;

    public PHNotificationBadgeRenderer(Resources resources) {
        this.badgeImage = ((PHNinePatchResource) PHResourceManager.sharedResourceManager().getResource("badge_image")).loadNinePatchDrawable(resources, PHConfig.screen_density_type);
        this.badgeImage.setFilterBitmap(true);
    }

    private Paint getTextPaint() {
        if (this.whitePaint == null) {
            this.whitePaint = new Paint();
            this.whitePaint.setStyle(Paint.Style.FILL);
            this.whitePaint.setAntiAlias(true);
            this.whitePaint.setTextSize(PHConversionUtils.dipToPixels(17.0f));
            this.whitePaint.setColor(-1);
        }
        return this.whitePaint;
    }

    private int requestedValue(JSONObject jSONObject) {
        if (jSONObject == null || jSONObject.isNull("value")) {
            return 0;
        }
        return jSONObject.optInt("value", -1);
    }

    @Override
    public void draw(Canvas canvas, JSONObject jSONObject) {
        int iRequestedValue = requestedValue(jSONObject);
        if (iRequestedValue == 0) {
            return;
        }
        this.badgeImage.setBounds(size(jSONObject));
        this.badgeImage.draw(canvas);
        canvas.drawText(Integer.toString(iRequestedValue), PHConversionUtils.dipToPixels(10.0f), PHConversionUtils.dipToPixels(17.0f), getTextPaint());
    }

    @Override
    public Rect size(JSONObject jSONObject) {
        float minimumWidth = this.badgeImage.getMinimumWidth();
        float minimumHeight = this.badgeImage.getMinimumHeight();
        if (requestedValue(jSONObject) == 0) {
            return new Rect(0, 0, 0, 0);
        }
        float fMeasureText = getTextPaint().measureText(String.valueOf(requestedValue(jSONObject)));
        float fDipToPixels = (minimumWidth + fMeasureText) - PHConversionUtils.dipToPixels(8.0f);
        PHStringUtil.log("Notification Width: " + fDipToPixels + " valueWidth: " + fMeasureText);
        return new Rect(0, 0, (int) fDipToPixels, (int) minimumHeight);
    }
}
