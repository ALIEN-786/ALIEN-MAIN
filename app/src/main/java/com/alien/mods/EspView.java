package com.alien.mods;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.View;

import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;

public class EspView extends View {

    static boolean holo, head, ghost;
    static int hp = 70, hpct = 70, gpct = 80;

    private FileChannel ch;
    private ByteBuffer bb;
    private final Paint pt = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final String path;

    public EspView(Context c, String shm){
        super(c);
        path = shm;
        pt.setStrokeWidth(3f);
    }

    private boolean ensure(){
        if(bb != null) return true;
        try {
            ch = new RandomAccessFile(path, "r").getChannel();
            bb = ch.map(FileChannel.MapMode.READ_ONLY, 0, 8192);
            bb.order(ByteOrder.nativeOrder());
            return true;
        } catch(Exception e){ return false; }
    }

    @Override
    protected void onDraw(Canvas cv){
        if(!ensure()){ invalidate(); return; }

        int count = bb.getInt(12);
        if(count > 64) count = 64;

        int base = 84;
        for(int i = 0; i < count; i++){
            int o = base + i * 20;
            float hx = bb.getFloat(o);
            float hy = bb.getFloat(o + 4);
            float cx = bb.getFloat(o + 8);
            float cy = bb.getFloat(o + 12);

            float h = Math.abs(hy - cy) * 2.6f;
            if(h < 10f) h = 10f;
            float w = h * 0.5f;

            if(holo){
                pt.setStyle(Paint.Style.STROKE);
                pt.setColor(Color.argb(255 * hp / 100, 0, 255, 170));
                cv.drawRect(hx - w / 2, cy, hx + w / 2, cy + h * 1.1f, pt);
                cv.drawLine(hx, hy, cx, cy, pt);
                cv.drawLine(hx - w / 2, cy + h * 0.15f, hx - w * 0.9f, cy + h * 0.75f, pt);
                cv.drawLine(hx + w / 2, cy + h * 0.15f, hx + w * 0.9f, cy + h * 0.75f, pt);
                cv.drawLine(hx - w * 0.25f, cy + h * 1.1f, hx - w * 0.35f, cy + h * 1.6f, pt);
                cv.drawLine(hx + w * 0.25f, cy + h * 1.1f, hx + w * 0.35f, cy + h * 1.6f, pt);
            }
            if(head){
                pt.setStyle(Paint.Style.STROKE);
                pt.setColor(Color.argb(255 * hpct / 100, 255, 60, 60));
                cv.drawCircle(hx, hy, h * 0.22f, pt);
                pt.setStyle(Paint.Style.FILL);
                pt.setTextSize(30f);
                pt.setColor(Color.WHITE);
                cv.drawText(hpct + "%", hx + h * 0.3f, hy, pt);
            }
            if(ghost){
                pt.setStyle(Paint.Style.FILL);
                pt.setColor(Color.argb(60 * gpct / 100, 180, 180, 255));
                cv.drawRect(hx - w / 2, hy - h * 0.3f, hx + w / 2, cy + h * 1.6f, pt);
            }
        }
        invalidate();
    }
}
