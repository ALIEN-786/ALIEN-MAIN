package com.alien.mods;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.graphics.Point;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.view.Gravity;
import android.view.LayoutInflater;
import android.view.View;
import android.view.WindowManager;
import android.webkit.WebView;
import android.widget.Toast;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.RandomAccessFile;

public class FloatingService extends Service {

    public static final String ACTION_START = "com.alien.mods.START";
    private static final String PKG = "com.dts.freefiremax";

    private WindowManager wm;
    private View bubble;
    private WebView panel;
    private EspView esp;

    private String bin, finder, shm, fifo, dir;
    private int sw = 1080, sh = 2400;
    private boolean started = false;

    @Override
    public IBinder onBind(Intent i){ return null; }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId){
        if(intent != null && ACTION_START.equals(intent.getAction()) && !started){
            started = true;
            boot();
        }
        return START_STICKY;
    }

    @Override
    public void onCreate(){
        super.onCreate();
        startForeground(1, notif());
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);

        Point p = new Point();
        wm.getDefaultDisplay().getRealSize(p);
        sw = p.x;
        sh = p.y;

        dir    = getFilesDir().getAbsolutePath();
        bin    = dir + "/aliend";
        finder = dir + "/alienfind";
        shm    = dir + "/alien.shm";
        fifo   = dir + "/alien.fifo";

        install(dir);
    }

    private void boot(){
        if(rootOk()){
            launchDaemon();
            send("res " + sw + " " + sh);
        }
        addBubble();
        openPanel();

        new Handler(Looper.getMainLooper()).postDelayed(() -> {
            try {
                Intent g = getPackageManager().getLaunchIntentForPackage(PKG);
                if(g != null){
                    g.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                    startActivity(g);
                }
            } catch(Exception ignored){}
        }, 900);
    }

    private void install(String d){
        copyAsset("aliend", bin);
        copyAsset("alienfind", finder);
        copyAsset("libc++_shared.so", d + "/libc++_shared.so");
        try {
            new File(shm).delete();
            new File(fifo).delete();
        } catch(Exception ignored){}
    }

    private void copyAsset(String name, String dst){
        try (InputStream in = getAssets().open(name);
             OutputStream out = new FileOutputStream(dst)){
            byte[] b = new byte[8192];
            int n;
            while((n = in.read(b)) > 0) out.write(b, 0, n);
            Runtime.getRuntime().exec(new String[]{"su", "-c", "chmod 755 " + dst}).waitFor();
        } catch(Exception e){
            Toast.makeText(this, "bin missing: " + name, Toast.LENGTH_LONG).show();
        }
    }

    private boolean rootOk(){
        try {
            Process p = Runtime.getRuntime().exec(new String[]{"su", "-c", "id"});
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            String line = r.readLine();
            return line != null && line.contains("uid=0");
        } catch(Exception e){ return false; }
    }

    private void launchDaemon(){
        try {
            Runtime.getRuntime().exec(new String[]{"su", "-c",
                    "LD_LIBRARY_PATH=" + dir + " " + bin
                    + " --shm " + shm + " --fifo " + fifo + " > /dev/null 2>&1 &"});
        } catch(Exception ignored){}
    }

    void send(String cmd){
        try (RandomAccessFile f = new RandomAccessFile(fifo, "rw")){
            f.seek(f.length());
            f.write((cmd + "\n").getBytes());
        } catch(Exception ignored){}
    }

    void runFinder(){
        try {
            File out = new File(getFilesDir(), "found.h");
            Runtime.getRuntime().exec(new String[]{"su", "-c",
                    "LD_LIBRARY_PATH=" + dir + " " + finder
                    + " --pid 0 > " + out.getAbsolutePath() + " 2>&1"});
        } catch(Exception ignored){}
    }

    private void addBubble(){
        if(bubble != null) return;
        bubble = LayoutInflater.from(this).inflate(R.layout.bubble, null);
        WindowManager.LayoutParams lp = new WindowManager.LayoutParams(
                120, 120,
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        lp.gravity = Gravity.TOP | Gravity.START;
        lp.x = 26;
        lp.y = 460;
        wm.addView(bubble, lp);
        bubble.setOnClickListener(v -> togglePanel());
    }

    private void togglePanel(){
        if(panel != null) closePanel();
        else openPanel();
    }

    private void openPanel(){
        if(panel != null || wm == null) return;

        if(esp == null){
            esp = new EspView(this, shm);
            WindowManager.LayoutParams ep = new WindowManager.LayoutParams(
                    WindowManager.LayoutParams.MATCH_PARENT,
                    WindowManager.LayoutParams.MATCH_PARENT,
                    WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                            | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                            | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                    PixelFormat.TRANSLUCENT);
            ep.gravity = Gravity.TOP | Gravity.START;
            try { wm.addView(esp, ep); } catch(Exception ignored){}
        }

        panel = new WebView(this);
        panel.getSettings().setJavaScriptEnabled(true);
        panel.getSettings().setAllowFileAccess(true);
        panel.setBackgroundColor(0x00000000);
        panel.addJavascriptInterface(new Bridge(this), "Alien");
        panel.loadUrl("file:///android_asset/panel.html");

        WindowManager.LayoutParams pp = new WindowManager.LayoutParams(
                (int)(sw * 0.70f), (int)(sh * 0.66f),
                WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
                PixelFormat.TRANSLUCENT);
        pp.gravity = Gravity.TOP | Gravity.START;
        pp.x = (int)(sw * 0.15f);
        pp.y = (int)(sh * 0.10f);
        try { wm.addView(panel, pp); } catch(Exception ignored){}
    }

    private void closePanel(){
        try { if(panel != null) wm.removeView(panel); } catch(Exception ignored){}
        try { if(esp != null) wm.removeView(esp); } catch(Exception ignored){}
        panel = null;
        esp = null;
    }

    private Notification notif(){
        String chId = "alien";
        NotificationManager nm = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);
        nm.createNotificationChannel(new NotificationChannel(chId, "ALIEN", NotificationManager.IMPORTANCE_LOW));
        return new Notification.Builder(this, chId)
                .setContentTitle("ALIEN MODS 2.133.1")
                .setSmallIcon(android.R.drawable.ic_menu_compass)
                .build();
    }

    @Override
    public void onDestroy(){
        super.onDestroy();
        closePanel();
        try { if(bubble != null) wm.removeView(bubble); } catch(Exception ignored){}
        try { Runtime.getRuntime().exec(new String[]{"su", "-c", "pkill -f " + bin}); }
        catch(Exception ignored){}
    }
}
