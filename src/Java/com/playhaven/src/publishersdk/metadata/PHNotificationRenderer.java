package com.playhaven.src.publishersdk.metadata;

import android.graphics.Canvas;
import android.graphics.Rect;
import org.json.JSONObject;

public abstract class PHNotificationRenderer {
    public abstract void draw(Canvas canvas, JSONObject jSONObject);

    public abstract Rect size(JSONObject jSONObject);
}
