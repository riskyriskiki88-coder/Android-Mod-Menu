package com.android.support;

import android.app.Activity;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.PixelFormat;
import android.os.Build;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;

public class ESP {
    static boolean started = false;

    static native float[] GetEsp();

    public static void start(Context ctx) {
        if (started) return;
        started = true;
        try {
            int flags = WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                    | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                    | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                    | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS;
            WindowManager wm;
            WindowManager.LayoutParams p;
            if (ctx instanceof Activity) {
                wm = ((Activity) ctx).getWindowManager();
                p = new WindowManager.LayoutParams(-1, -1,
                        WindowManager.LayoutParams.TYPE_APPLICATION, flags, PixelFormat.TRANSLUCENT);
            } else {
                wm = (WindowManager) ctx.getSystemService(Context.WINDOW_SERVICE);
                int type = Build.VERSION.SDK_INT >= 26 ? 2038 : 2002;
                p = new WindowManager.LayoutParams(-1, -1, type, flags, PixelFormat.TRANSLUCENT);
            }
            p.gravity = Gravity.TOP | Gravity.LEFT;
            if (Build.VERSION.SDK_INT >= 28) p.layoutInDisplayCutoutMode = 1;
            wm.addView(new EspView(ctx), p);
        } catch (Throwable t) {
            started = false;
        }
    }

    static class EspView extends View {
        final Paint paint = new Paint();

        EspView(Context c) {
            super(c);
            paint.setColor(Color.RED);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(4f);
            paint.setAntiAlias(true);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            super.onDraw(canvas);
            try {
                float[] d = GetEsp();
                if (d != null && d.length >= 7 && d[0] == 1f && d[5] > 0 && d[6] > 0) {
                    float sx = getWidth() / d[5];
                    float sy = getHeight() / d[6];
                    canvas.drawRect(d[1] * sx, d[2] * sy, d[3] * sx, d[4] * sy, paint);
                }
            } catch (Throwable ignored) {
            }
            postInvalidateDelayed(16);
        }
    }
}
