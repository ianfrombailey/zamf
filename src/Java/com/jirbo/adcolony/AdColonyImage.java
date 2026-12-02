package com.jirbo.adcolony;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import java.io.FileInputStream;
import java.io.InputStream;

public class AdColonyImage {
    Bitmap bitmap;
    Rect dest_rect;
    int height;
    Bitmap original_bitmap;
    Paint paint;
    Rect src_rect;
    int width;

    AdColonyImage(String filename) {
        this(filename, 1.0d);
    }

    AdColonyImage(String filename, int width, int height) {
        this(filename, 1.0d);
        resize(width, height);
    }

    AdColonyImage(String filename, double scale) {
        this.paint = new Paint();
        this.src_rect = new Rect();
        this.dest_rect = new Rect();
        try {
            InputStream infile = new FileInputStream(filename);
            byte[] bytes = new byte[infile.available()];
            infile.read(bytes);
            infile.close();
            this.bitmap = BitmapFactory.decodeByteArray(bytes, 0, bytes.length);
            this.original_bitmap = this.bitmap;
            this.width = this.bitmap.getWidth();
            this.height = this.bitmap.getHeight();
            resize(scale);
        } catch (Exception e) {
            AdColony.logError("Failed to load image " + filename);
        }
    }

    void resize(int width, int height) {
        if (this.bitmap != null) {
            if (width != this.width || height != this.height) {
                this.bitmap = Bitmap.createScaledBitmap(this.original_bitmap, width, height, true);
                this.width = width;
                this.height = height;
                this.src_rect.right = width;
                this.src_rect.bottom = height;
            }
        }
    }

    void resize(double scale) {
        if (this.bitmap != null) {
            if (scale != 1.0d) {
                int w = (int) (((double) this.original_bitmap.getWidth()) * scale);
                int h = (int) (((double) this.original_bitmap.getHeight()) * scale);
                if (w != this.width || h != this.height) {
                    this.width = w;
                    this.height = h;
                    this.bitmap = Bitmap.createScaledBitmap(this.original_bitmap, this.width, this.height, true);
                }
            }
            this.src_rect.right = this.width;
            this.src_rect.bottom = this.height;
        }
    }

    void setPosition(int x, int y) {
        this.dest_rect.left = x;
        this.dest_rect.top = y;
        this.dest_rect.right = this.width + x;
        this.dest_rect.bottom = this.height + y;
    }

    void draw(Canvas canvas, int x, int y) {
        setPosition(x, y);
        draw(canvas);
    }

    void draw(Canvas canvas) {
        if (this.bitmap != null) {
            canvas.drawBitmap(this.bitmap, this.src_rect, this.dest_rect, this.paint);
        }
    }
}
