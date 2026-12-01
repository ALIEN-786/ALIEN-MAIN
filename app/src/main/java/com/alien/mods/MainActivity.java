package com.alien.mods;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.provider.Settings;
import android.widget.Button;
import android.widget.TextView;

import java.io.BufferedReader;
import java.io.InputStreamReader;

public class MainActivity extends Activity {

    private static final String PKG = "com.dts.freefiremax";
    private static final String TARGET = "2.133.1";

    private TextView r1, r2, r3, r4, msg;
    private Button start;

    private boolean installed, versionOk, rooted, overlay;
    private String foundVersion = "";

    @Override
    protected void onCreate(Bundle b){
        super.onCreate(b);
        setContentView(R.layout.activity_main);

        r1 = findViewById(R.id.r1);
        r2 = findViewById(R.id.r2);
        r3 = findViewById(R.id.r3);
        r4 = findViewById(R.id.r4);
        msg = findViewById(R.id.msg);
        start = findViewById(R.id.btnStart);

        start.setOnClickListener(v -> {
            if(!overlay){
                startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:" + getPackageName())));
                return;
            }
            if(!rooted){
                msg.setText("root chara panel cholbe na");
                return;
            }
            Intent i = new Intent(this, FloatingService.class);
            i.setAction(FloatingService.ACTION_START);
            startForegroundService(i);
            finish();
        });

        if(Build.VERSION.SDK_INT >= 33
                && checkSelfPermission("android.permission.POST_NOTIFICATIONS")
                   != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);

        new Handler(Looper.getMainLooper()).postDelayed(this::runChecks, 250);
    }

    @Override
    protected void onResume(){
        super.onResume();
        new Handler(Looper.getMainLooper()).postDelayed(this::runChecks, 250);
    }

    private void runChecks(){
        checkPackage();
        checkRoot();
        checkOverlay();
        refreshUi();
    }

    private void checkPackage(){
        installed = false;
        versionOk = false;
        foundVersion = "";
        try {
            PackageInfo pi = getPackageManager().getPackageInfo(PKG, 0);
            installed = true;
            foundVersion = pi.versionName == null ? "?" : pi.versionName;
            versionOk = TARGET.equals(foundVersion);
        } catch(PackageManager.NameNotFoundException e){
            installed = false;
        }
    }

    private void checkRoot(){
        rooted = false;
        try {
            Process p = Runtime.getRuntime().exec(new String[]{"su", "-c", "id"});
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            String line = r.readLine();
            rooted = line != null && line.contains("uid=0");
        } catch(Exception ignored){}
    }

    private void checkOverlay(){
        overlay = Settings.canDrawOverlays(this);
    }

    private void refreshUi(){
        setRow(r1, installed, "Free Fire MAX", installed ? "installed" : "not installed");
        setRow(r2, versionOk, "Version " + TARGET,
                installed ? (versionOk ? foundVersion + "  OK" : foundVersion + "  MISMATCH") : "-");
        setRow(r3, rooted, "Root access", rooted ? "granted" : "missing");
        setRow(r4, overlay, "Overlay permission", overlay ? "granted" : "missing");

        boolean ready = installed && rooted && overlay;
        start.setEnabled(ready);
        start.setBackgroundResource(ready ? R.drawable.bg_btn : R.drawable.bg_btn_off);
        start.setTextColor(ready ? 0xFF060606 : 0xFF555555);

        if(!installed) msg.setText("Free Fire MAX install koro");
        else if(!versionOk) msg.setText("version " + TARGET + " lagbe (ei phone e " + foundVersion + ")");
        else if(!rooted) msg.setText("root access nei");
        else if(!overlay) msg.setText("overlay permission dao");
        else msg.setText("");
    }

    private void setRow(TextView t, boolean ok, String label, String state){
        t.setText((ok ? "● " : "○ ") + label + " : " + state);
        t.setTextColor(ok ? 0xFF39FF14 : 0xFFFF6666);
    }
}
