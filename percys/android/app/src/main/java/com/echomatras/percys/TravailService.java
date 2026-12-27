package com.echomatras.percys;
import android.app.*; import android.content.*; import android.content.pm.ServiceInfo; import android.os.*;
/** Garde l'export actif quand l'écran s'éteint ou que l'on change d'appli. */
public class TravailService extends Service {
  private PowerManager.WakeLock verrou;
  /** Vrai tant qu'un travail est voulu : évite d'arrêter le service avant son démarrage (Android planterait). */
  static volatile boolean voulu, pret;
  @Override public IBinder onBind(Intent i) { return null; }
  @Override public int onStartCommand(Intent i, int f, int id) {
    NotificationManager nm = getSystemService(NotificationManager.class);
    nm.createNotificationChannel(new NotificationChannel("travail", "Exports en cours", NotificationManager.IMPORTANCE_LOW));
    PendingIntent pi = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class), PendingIntent.FLAG_IMMUTABLE);
    Notification n = new Notification.Builder(this, "travail").setSmallIcon(R.drawable.notif).setContentTitle("Percys travaille sur ton Short").setProgress(0, 0, true).setContentIntent(pi).setOngoing(true).build();
    startForeground(1, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC); pret = true;
    if (!voulu) { stopSelf(); return START_NOT_STICKY; }
    if (verrou == null) { verrou = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "percys:export"); verrou.acquire(60 * 60 * 1000L); }
    return START_NOT_STICKY;
  }
  @Override public void onTimeout(int id, int type) { stopSelf(); }
  @Override public void onDestroy() { pret = false; if (verrou != null && verrou.isHeld()) verrou.release(); super.onDestroy(); }
}
