package com.alien.mods;

import android.webkit.JavascriptInterface;

public class Bridge {
    private final FloatingService s;

    Bridge(FloatingService s){ this.s = s; }

    @JavascriptInterface
    public void set(String k, int v){
        switch(k){
            case "holo":        EspView.holo = v == 1; break;
            case "headshot":    EspView.head = v == 1; break;
            case "ghost":       EspView.ghost = v == 1; break;
            case "holopct":     EspView.hp = v; break;
            case "headshotpct": EspView.hpct = v; break;
            case "ghostpct":    EspView.gpct = v; break;
        }
        s.send(k + " " + v);
    }

    @JavascriptInterface
    public void restore(){
        EspView.holo = EspView.head = EspView.ghost = false;
        s.send("restore 1");
    }

    @JavascriptInterface
    public void find(){ s.runFinder(); }

    @JavascriptInterface
    public void close(){ s.stopService(new android.content.Intent(s, FloatingService.class)); }
}
