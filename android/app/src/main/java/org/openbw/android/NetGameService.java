package org.openbw.android;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;

/**
 * Keeps a network game alive while the screen is off or the app is in the background: a
 * foreground service with a small notification, a high-performance / low-latency WifiLock and a
 * partial wake lock. The locks are static so the activity can take them even when the service
 * cannot start (missing notification permission never blocks the game).
 */
public class NetGameService extends Service {
    private static final String CHANNEL = "net_game";
    private static final int NOTE_ID = 1161;
    private static WifiManager.WifiLock wifiLock;
    private static PowerManager.WakeLock wakeLock;
    private boolean foregroundFailed; // stopSelf() then; the locks stay until stop()

    static synchronized void acquire(Context ctx) {
        Context app = ctx.getApplicationContext();
        try {
            if (wifiLock == null) {
                WifiManager wm = (WifiManager) app.getSystemService(Context.WIFI_SERVICE);
                if (wm != null) {
                    int mode = Build.VERSION.SDK_INT >= 29 ? WifiManager.WIFI_MODE_FULL_LOW_LATENCY
                            : WifiManager.WIFI_MODE_FULL_HIGH_PERF;
                    wifiLock = wm.createWifiLock(mode, "open1161hd:net");
                    wifiLock.setReferenceCounted(false);
                }
            }
            if (wifiLock != null && !wifiLock.isHeld()) wifiLock.acquire();
        } catch (Throwable ignored) {}
        try {
            if (wakeLock == null) {
                PowerManager pm = (PowerManager) app.getSystemService(Context.POWER_SERVICE);
                if (pm != null) {
                    wakeLock = pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "open1161hd:net");
                    wakeLock.setReferenceCounted(false);
                }
            }
            if (wakeLock != null && !wakeLock.isHeld()) wakeLock.acquire();
        } catch (Throwable ignored) {}
    }

    static synchronized void release() {
        try { if (wifiLock != null && wifiLock.isHeld()) wifiLock.release(); } catch (Throwable ignored) {}
        try { if (wakeLock != null && wakeLock.isHeld()) wakeLock.release(); } catch (Throwable ignored) {}
    }

    static void start(Context ctx) {
        acquire(ctx);
        try {
            Intent i = new Intent(ctx, NetGameService.class);
            if (Build.VERSION.SDK_INT >= 26) ctx.startForegroundService(i); else ctx.startService(i);
        } catch (Throwable ignored) {}
    }

    static void stop(Context ctx) {
        try { ctx.stopService(new Intent(ctx, NetGameService.class)); } catch (Throwable ignored) {}
        release();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        acquire(this);
        try {
            Notification n = buildNotification();
            if (Build.VERSION.SDK_INT >= 29) {
                startForeground(NOTE_ID, n, android.content.pm.ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE);
            } else {
                startForeground(NOTE_ID, n);
            }
        } catch (Throwable ignored) {
            // The game keeps running on the locks alone; a service that is not in the foreground must not linger.
            foregroundFailed = true;
            stopSelf();
        }
        return START_NOT_STICKY;
    }

    @Override
    public void onDestroy() {
        if (!foregroundFailed) release();
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) { return null; }

    private Notification buildNotification() {
        NotificationManager nm = (NotificationManager) getSystemService(Context.NOTIFICATION_SERVICE);
        Notification.Builder b;
        if (Build.VERSION.SDK_INT >= 26) {
            if (nm != null) {
                NotificationChannel ch = new NotificationChannel(CHANNEL, "Network game", NotificationManager.IMPORTANCE_LOW);
                ch.setShowBadge(false);
                nm.createNotificationChannel(ch);
            }
            b = new Notification.Builder(this, CHANNEL);
        } else {
            b = new Notification.Builder(this);
        }
        Intent open = new Intent(this, OpenBWActivity.class).addFlags(Intent.FLAG_ACTIVITY_REORDER_TO_FRONT);
        int pf = Build.VERSION.SDK_INT >= 23 ? PendingIntent.FLAG_IMMUTABLE : 0;
        b.setContentTitle("open1161HD").setContentText("Game in progress")
                .setSmallIcon(android.R.drawable.ic_dialog_info)
                .setOngoing(true)
                .setContentIntent(PendingIntent.getActivity(this, 0, open, pf));
        return b.build();
    }
}
