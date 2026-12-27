package com.echomatras.percys;
import android.app.*; import android.content.*; import org.json.*;
/** Rappels de publication, reprogrammés après un redémarrage. */
public class Rappel extends BroadcastReceiver {
  static PendingIntent intention(Context c, int n, JSONObject r) {
    Intent i = new Intent(c, Rappel.class).setAction("rappel");
    if (r != null) i.putExtra("titre", r.optString("titre")).putExtra("texte", r.optString("texte"));
    return PendingIntent.getBroadcast(c, 1000 + n, i, PendingIntent.FLAG_IMMUTABLE | PendingIntent.FLAG_UPDATE_CURRENT);
  }
  static void programmer(Context c, String json) {
    SharedPreferences p = c.getSharedPreferences("rappels", 0); AlarmManager am = c.getSystemService(AlarmManager.class);
    for (int n = 0, m = p.getInt("n", 0); n < m; n++) am.cancel(intention(c, n, null));
    int n = 0;
    try { JSONArray l = new JSONArray(json); for (int i = 0; i < l.length(); i++) { JSONObject r = l.getJSONObject(i); if (r.getLong("at") < System.currentTimeMillis()) continue; am.setAndAllowWhileIdle(AlarmManager.RTC_WAKEUP, r.getLong("at"), intention(c, n++, r)); } } catch (JSONException ignore) {}
    p.edit().putString("json", json).putInt("n", n).apply();
  }
  @Override public void onReceive(Context c, Intent i) {
    if (!"rappel".equals(i.getAction())) { programmer(c, c.getSharedPreferences("rappels", 0).getString("json", "[]")); return; }
    NotificationManager nm = c.getSystemService(NotificationManager.class); nm.createNotificationChannel(new NotificationChannel("rappels", "Rappels de publication", NotificationManager.IMPORTANCE_HIGH));
    PendingIntent pi = PendingIntent.getActivity(c, 0, new Intent(c, MainActivity.class), PendingIntent.FLAG_IMMUTABLE); String t = i.getStringExtra("texte");
    nm.notify(t == null ? 2 : t.hashCode(), new Notification.Builder(c, "rappels").setSmallIcon(R.drawable.notif).setContentTitle(i.getStringExtra("titre")).setContentText(t).setContentIntent(pi).setAutoCancel(true).build());
  }
}
