package com.misantropia.ff;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.graphics.Color;
import android.view.Gravity;
import android.Manifest;
import android.content.pm.PackageManager;

public class MainActivity extends Activity {
    private static final int OVERLAY_REQ = 0x4D;
    private static final int NOTIF_REQ = 0x4E;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        if (Build.VERSION.SDK_INT >= 33) {
            if (checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, NOTIF_REQ);
            }
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setBackgroundColor(Color.parseColor("#0A0A0F"));
        root.setPadding(60, 60, 60, 60);

        TextView title = new TextView(this);
        title.setText("MISANTROPIA\nFREE FIRE");
        title.setTextColor(Color.parseColor("#E63946"));
        title.setTextSize(30);
        title.setGravity(Gravity.CENTER);
        root.addView(title);

        TextView sub = new TextView(this);
        sub.setText("\nEQUIPE MISANTROPIA\nv1.0 — Android\n");
        sub.setTextColor(Color.parseColor("#8890A0"));
        sub.setTextSize(13);
        sub.setGravity(Gravity.CENTER);
        root.addView(sub);

        Button start = new Button(this);
        start.setText("INICIAR CHEAT");
        start.setBackgroundColor(Color.parseColor("#E63946"));
        start.setTextColor(Color.WHITE);
        start.setOnClickListener(v -> {
            if (!Settings.canDrawOverlays(this)) {
                Intent i = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + getPackageName()));
                startActivityForResult(i, OVERLAY_REQ);
            } else {
                launchOverlay();
            }
        });
        root.addView(start);
        setContentView(root);
    }

    @Override
    protected void onActivityResult(int req, int res, Intent data) {
        super.onActivityResult(req, res, data);
        if (req == OVERLAY_REQ && Settings.canDrawOverlays(this)) launchOverlay();
    }

    private void launchOverlay() {
        Intent svc = new Intent(this, OverlayService.class);
        if (Build.VERSION.SDK_INT >= 26) startForegroundService(svc);
        else startService(svc);
        finish();
    }
}
