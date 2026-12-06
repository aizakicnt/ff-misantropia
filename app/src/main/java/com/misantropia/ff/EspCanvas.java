package com.misantropia.ff;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.util.AttributeSet;
import android.view.View;
import java.util.List;

public class EspCanvas extends View {
    public static final class Box {
        public float x, y, w, h;
        public String name;
        public int hp;
        public int distM;
        public boolean enemy;
    }

    private final Paint stroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint hpBg = new Paint();
    private final Paint hpFill = new Paint();
    private volatile List<Box> boxes;

    public EspCanvas(Context c) { this(c, null); }
    public EspCanvas(Context c, AttributeSet a) {
        super(c, a);
        stroke.setStyle(Paint.Style.STROKE);
        stroke.setStrokeWidth(2.5f);
        text.setColor(Color.WHITE);
        text.setTextSize(28f);
        text.setShadowLayer(3f, 0f, 0f, Color.BLACK);
        hpBg.setColor(Color.parseColor("#80000000"));
        hpFill.setColor(Color.parseColor("#FF3355"));
        setWillNotDraw(false);
    }

    public void push(List<Box> b) {
        boxes = b;
        postInvalidateOnAnimation();
    }

    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        List<Box> b = boxes;
        if (b == null || b.isEmpty()) return;

        for (Box x : b) {
            stroke.setColor(x.enemy ? Color.parseColor("#FF3355") : Color.parseColor("#44FF88"));
            c.drawRect(x.x, x.y, x.x + x.w, x.y + x.h, stroke);
            float pad = 4f, bw = 6f;
            float hx = x.x - bw - pad;
            float hh = x.h;
            c.drawRect(hx, x.y, hx + bw, x.y + hh, hpBg);
            float fill = Math.max(0f, Math.min(1f, x.hp / 200f));
            c.drawRect(hx, x.y + hh * (1f - fill), hx + bw, x.y + hh, hpFill);

            if (x.name != null) {
                Rect r = new Rect();
                text.getTextBounds(x.name, 0, x.name.length(), r);
                c.drawText(x.name, x.x + x.w / 2f - r.width() / 2f, x.y - 10f, text);
            }
            String d = x.distM + "m";
            Rect r2 = new Rect();
            text.getTextBounds(d, 0, d.length(), r2);
            c.drawText(d, x.x + x.w / 2f - r2.width() / 2f, x.y + x.h + 34f, text);
        }
    }
}
