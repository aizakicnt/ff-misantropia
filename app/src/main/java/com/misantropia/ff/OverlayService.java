package com.misantropia.ff;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.view.Gravity;
import android.view.LayoutInflater;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.CompoundButton;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;

public class OverlayService extends Service {
    private WindowManager wm;
    private View menu;
    private EspCanvas espCanvas;
    private static final String CHANNEL = "misantropia";

    @Override
    public void onCreate() {
        super.onCreate();
        try {
            startForeground();
            wm = (WindowManager) getSystemService(WINDOW_SERVICE);
            menu = LayoutInflater.from(this).inflate(R.layout.overlay_menu, null);
            espCanvas = new EspCanvas(this);

            WindowManager.LayoutParams espLp = new WindowManager.LayoutParams(
                    WindowManager.LayoutParams.MATCH_PARENT, WindowManager.LayoutParams.MATCH_PARENT,
                    Build.VERSION.SDK_INT >= 26 ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : WindowManager.LayoutParams.TYPE_PHONE,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
                    PixelFormat.TRANSLUCENT);
            espLp.gravity = Gravity.TOP | Gravity.START;
            wm.addView(espCanvas, espLp);

            WindowManager.LayoutParams mlp = new WindowManager.LayoutParams(
                    WindowManager.LayoutParams.WRAP_CONTENT, WindowManager.LayoutParams.WRAP_CONTENT,
                    Build.VERSION.SDK_INT >= 26 ? WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY : WindowManager.LayoutParams.TYPE_PHONE,
                    WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
                    PixelFormat.TRANSLUCENT);
            mlp.gravity = Gravity.TOP | Gravity.START;
            mlp.x = 60; mlp.y = 200;

            wm.addView(menu, mlp);
            dragHeader(menu, mlp);
            wireControls();
            
            // CheatBridge.registerCanvas(espCanvas);
        } catch (Throwable t) {
            Toast.makeText(this, "ERRO NO MENU: " + t.toString(), Toast.LENGTH_LONG).show();
            t.printStackTrace();
            stopSelf();
        }
    }

    private void startForeground() {
        try {
            NotificationManager nm = getSystemService(NotificationManager.class);
            if (Build.VERSION.SDK_INT >= 26) {
                NotificationChannel ch = new NotificationChannel(CHANNEL, "Misantropia", NotificationManager.IMPORTANCE_MIN);
                nm.createNotificationChannel(ch);
            }
            Notification n = new Notification.Builder(this, CHANNEL)
                    .setContentTitle("EQUIPE MISANTROPIA")
                    .setContentText("Cheat ativo")
                    .setSmallIcon(android.R.drawable.ic_dialog_info)
                    .build();
            startForeground(1337, n);
        } catch (Throwable t) {
            Toast.makeText(this, "ERRO NOTIFICA: " + t.toString(), Toast.LENGTH_LONG).show();
            stopSelf();
        }
    }

    private void dragHeader(View root, WindowManager.LayoutParams lp) {
        View header = root.findViewById(R.id.header);
        if (header == null) return;
        header.setOnTouchListener(new View.OnTouchListener() {
            float dx, dy;
            @Override public boolean onTouch(View v, MotionEvent e) {
                switch (e.getAction()) {
                    case MotionEvent.ACTION_DOWN: dx = e.getRawX() - lp.x; dy = e.getRawY() - lp.y; return true;
                    case MotionEvent.ACTION_MOVE: lp.x = (int) (e.getRawX() - dx); lp.y = (int) (e.getRawY() - dy); wm.updateViewLayout(root, lp); return true;
                }
                return false;
            }
        });
    }

    private void wireControls() {
        try {
            Switch swAim = menu.findViewById(R.id.swAim);
            Switch swEsp = menu.findViewById(R.id.swEsp);
            Switch swWall = menu.findViewById(R.id.swWall);
            Switch swUnlock = menu.findViewById(R.id.swUnlock);
            SeekBar sbFov = menu.findViewById(R.id.sbFov);
            SeekBar sbSmooth = menu.findViewById(R.id.sbSmooth);
            TextView lblFov = menu.findViewById(R.id.lblFov);
            TextView lblSmooth = menu.findViewById(R.id.lblSmooth);
            Button btnStart = menu.findViewById(R.id.btnStart);
            Button btnStop = menu.findViewById(R.id.btnStop);
            Button btnMin = menu.findViewById(R.id.btnMin);
            LinearLayout body = menu.findViewById(R.id.menuBody);

            sbFov.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                @Override public void onProgressChanged(SeekBar s, int p, boolean u) { lblFov.setText("FOV: " + (p + 1)); }
                @Override public void onStartTrackingTouch(SeekBar s) {}
                @Override public void onStopTrackingTouch(SeekBar s) {}
            });
            sbSmooth.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                @Override public void onProgressChanged(SeekBar s, int p, boolean u) { lblSmooth.setText("Smooth: " + (p + 1)); }
                @Override public void onStartTrackingTouch(SeekBar s) {}
                @Override public void onStopTrackingTouch(SeekBar s) {}
            });

            swAim.setOnCheckedChangeListener((b, on) -> CheatBridge.setAimbot(on, sbFov.getProgress(), sbSmooth.getProgress() + 1));
            swEsp.setOnCheckedChangeListener((b, on) -> CheatBridge.setEsp(on, true, true, true, true));
            swWall.setOnCheckedChangeListener((b, on) -> CheatBridge.setWallhack(on));
            swUnlock.setOnCheckedChangeListener((b, on) -> CheatBridge.setUnlock(on));

            btnStart.setOnClickListener(v -> {
                if (!RootShell.acquire()) return;
                RootShell.exec("setenforce 0");
                int pid = findTargetPid();
                if (pid > 0) CheatBridge.start("com.dts.freefireth", pid);
            });
            btnStop.setOnClickListener(v -> { CheatBridge.stop(); RootShell.release(); });
            btnMin.setOnClickListener(v -> body.setVisibility(body.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE));
        } catch (Throwable t) {
            Toast.makeText(this, "ERRO NOS BOTOES: " + t.toString(), Toast.LENGTH_LONG).show();
        }
    }

    private int findTargetPid() {
        for (String pkg : new String[]{"com.dts.freefireth", "com.dts.freefiremax"}) {
            int pid = readPid(pkg);
            if (pid > 0) return pid;
        }
        return -1;
    }

    private int readPid(String pkg) {
        try {
            java.io.File f = new java.io.File("/proc");
            for (java.io.File proc : f.listFiles()) {
                if (!proc.getName().matches("\\d+")) continue;
                try {
                    java.io.FileReader fr = new java.io.FileReader(proc.getPath() + "/cmdline");
                    char[] buf = new char[256];
                    int n = fr.read(buf);
                    fr.close();
                    if (n > 0) {
                        String name = new String(buf, 0, n).trim();
                        if (name.equals(pkg)) return Integer.parseInt(proc.getName());
                    }
                } catch (Exception ignored) {}
            }
        } catch (Exception ignored) {}
        return -1;
    }

    @Override
    public void onDestroy() {
        try { if (espCanvas != null) wm.removeView(espCanvas); } catch (Exception ignored) {}
        try { if (menu != null) wm.removeView(menu); } catch (Exception ignored) {}
        // CheatBridge.stop();
        RootShell.release();
        super.onDestroy();
    }
    @Override public IBinder onBind(Intent i) { return null; }
}
