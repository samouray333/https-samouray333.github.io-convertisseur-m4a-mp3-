package com.echomatras.percys;
import android.Manifest; import android.app.Activity; import android.content.*; import android.content.pm.PackageManager; import android.net.Uri; import android.os.*; import android.provider.MediaStore; import android.util.Base64; import android.view.*; import android.webkit.*; import android.widget.FrameLayout;
import androidx.webkit.WebViewAssetLoader; import java.io.*; import java.nio.ByteBuffer; import java.nio.channels.FileChannel; import java.util.*; import java.util.concurrent.*; import org.json.*;
public class MainActivity extends Activity {
  private static final String ORIGINE = "https://appassets.androidplatform.net/";
  private static long dernierPlantage; private WebView web; private ValueCallback<Uri[]> choix; private Google google; private final ExecutorService fil = Executors.newCachedThreadPool();
  @Override protected void onCreate(Bundle b) {
    super.onCreate(b); google = new Google(this); web = new WebView(this); web.setBackgroundColor(0xFF2A1238);
    FrameLayout f = new FrameLayout(this); f.setBackgroundColor(0xFF2A1238); f.addView(web); setContentView(f);
    f.setOnApplyWindowInsetsListener((v, i) -> { int h, d, g, r; if (Build.VERSION.SDK_INT >= 30) { android.graphics.Insets x = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime()); h = x.top; d = x.bottom; g = x.left; r = x.right; } else { h = i.getSystemWindowInsetTop(); d = i.getSystemWindowInsetBottom(); g = i.getSystemWindowInsetLeft(); r = i.getSystemWindowInsetRight(); } v.setPadding(g, h, r, d); return Build.VERSION.SDK_INT >= 30 ? WindowInsets.CONSUMED : i.consumeSystemWindowInsets(); });
    WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setMediaPlaybackRequiresUserGesture(false); s.setAllowFileAccess(false); s.setTextZoom(100);
    WebViewAssetLoader.AssetsPathHandler h = new WebViewAssetLoader.AssetsPathHandler(this);
    WebViewAssetLoader l = new WebViewAssetLoader.Builder().addPathHandler("/", p -> { WebResourceResponse r = h.handle("www/" + (p.isEmpty() ? "index.html" : p)); if (r != null && p.endsWith("js")) r.setMimeType("text/javascript"); if (r != null && p.endsWith(".wasm")) r.setMimeType("application/wasm"); return r; }).build();
    web.setWebViewClient(new WebViewClient() {
      @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) { return l.shouldInterceptRequest(r.getUrl()); }
      @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return !r.getUrl().toString().startsWith(ORIGINE); }
      @Override public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) { TravailService.voulu = false; if (TravailService.pret) stopService(new Intent(MainActivity.this, TravailService.class)); long t = SystemClock.elapsedRealtime(); boolean boucle = dernierPlantage > 0 && t - dernierPlantage < 30000; dernierPlantage = t; if (boucle) { android.widget.Toast.makeText(MainActivity.this, "Mets à jour « Android System WebView » dans le Play Store, puis relance Percys.", android.widget.Toast.LENGTH_LONG).show(); finish(); } else recreate(); return true; }
    });
    web.setWebChromeClient(new WebChromeClient() {
      @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) {
        if (choix != null) choix.onReceiveValue(null); choix = cb; List<String> t = new ArrayList<>(); for (String x : p.getAcceptTypes()) for (String y : x.split(",")) if (y.contains("/")) t.add(y.trim());
        boolean flou = t.isEmpty(); for (String x : p.getAcceptTypes()) if (x.contains(".srt") || x.contains(".json") || x.contains(".csv")) flou = true;
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(!flou && t.size() == 1 ? t.get(0) : "*/*"); if (!flou && t.size() > 1) i.putExtra(Intent.EXTRA_MIME_TYPES, t.toArray(new String[0]));
        try { startActivityForResult(i, 7); } catch (ActivityNotFoundException e) { choix = null; return false; } return true;
      }
    });
    web.addJavascriptInterface(new Pont(), "PercysAndroid"); web.loadUrl(ORIGINE);
    if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS}, 8);
    if (Build.VERSION.SDK_INT >= 33) getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0, this::retour);
  }
  @Override protected void onActivityResult(int q, int r, Intent d) { super.onActivityResult(q, r, d); if (q == 7 && choix != null) { choix.onReceiveValue(r == RESULT_OK && d != null && d.getData() != null ? new Uri[]{d.getData()} : null); choix = null; } }
  private void retour() { web.evaluateJavascript("window.percysRetourArriere?window.percysRetourArriere():false", v -> { if (!"true".equals(v)) moveTaskToBack(true); }); }
  @SuppressWarnings("deprecation") @Override public void onBackPressed() { retour(); }
  @Override protected void onDestroy() { TravailService.voulu = false; if (TravailService.pret) stopService(new Intent(this, TravailService.class)); web.destroy(); super.onDestroy(); }
  private void js(String s) { runOnUiThread(() -> web.evaluateJavascript(s, null)); }
  private static class Sortie { Uri uri; ParcelFileDescriptor p; FileChannel c; String nom, lieu; }
  /** Méthodes appelées par l'interface. Un retour qui commence par « ! » est une erreur. */
  class Pont {
    private final Map<String, Sortie> s = new ConcurrentHashMap<>(); private int n;
    @JavascriptInterface public String ouvrir(String nom, String genre, String mime) {
      boolean v = genre.equals("shorts") && mime.startsWith("video/"), i = genre.equals("miniatures"); Uri col = v ? MediaStore.Video.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY) : i ? MediaStore.Images.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY) : MediaStore.Downloads.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY);
      try { Sortie o = new Sortie(); o.nom = nom; o.lieu = (v ? "Movies" : i ? "Pictures" : "Download") + "/Percys"; ContentValues c = new ContentValues(); c.put(MediaStore.MediaColumns.DISPLAY_NAME, nom); c.put(MediaStore.MediaColumns.MIME_TYPE, mime); c.put(MediaStore.MediaColumns.RELATIVE_PATH, o.lieu); c.put(MediaStore.MediaColumns.IS_PENDING, 1);
        o.uri = getContentResolver().insert(col, c); if (o.uri == null) return "!Android refuse de créer le fichier."; o.p = getContentResolver().openFileDescriptor(o.uri, "rw"); o.c = new FileOutputStream(o.p.getFileDescriptor()).getChannel(); String k = "f" + ++n; s.put(k, o); return k; } catch (Exception e) { return "!Impossible de créer le fichier : " + e.getMessage(); }
    }
    @JavascriptInterface public String ecrire(String k, String d, double pos) { try { ByteBuffer b = ByteBuffer.wrap(Base64.decode(d, Base64.NO_WRAP)); long p = (long) pos; FileChannel c = s.get(k).c; while (b.hasRemaining()) p += c.write(b, p); return "ok"; } catch (Exception e) { return "!Écriture impossible. Vérifie l’espace libre du téléphone."; } }
    @JavascriptInterface public String fermer(String k) { try { Sortie o = s.remove(k); o.c.close(); o.p.close(); ContentValues c = new ContentValues(); c.put(MediaStore.MediaColumns.IS_PENDING, 0); getContentResolver().update(o.uri, c, null, null); return new JSONObject().put("uri", o.uri.toString()).put("nom", o.nom).put("lieu", o.lieu).toString(); } catch (Exception e) { return "!Le fichier n’a pas pu être terminé."; } }
    @JavascriptInterface public void annuler(String k) { Sortie o = s.remove(k); if (o != null) try { o.c.close(); o.p.close(); getContentResolver().delete(o.uri, null, null); } catch (Exception ignore) {} }
    @JavascriptInterface public void partager(String u, String mime) { Uri x = Uri.parse(u); if (!"media".equals(x.getAuthority())) return; Intent i = new Intent(Intent.ACTION_SEND).setType(mime).putExtra(Intent.EXTRA_STREAM, x).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); i.setClipData(ClipData.newRawUri("", x)); runOnUiThread(() -> startActivity(Intent.createChooser(i, "Partager"))); }
    @JavascriptInterface public void lien(String u) { if (u.startsWith("https://")) runOnUiThread(() -> { try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(u))); } catch (ActivityNotFoundException ignore) {} }); }
    @JavascriptInterface public void copier(String t) { runOnUiThread(() -> getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("Percys", t))); }
    @JavascriptInterface public void occupe(boolean o) { runOnUiThread(() -> { Intent i = new Intent(MainActivity.this, TravailService.class); TravailService.voulu = o; if (o) { getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); try { startForegroundService(i); } catch (RuntimeException ignore) {} } else { getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); if (TravailService.pret) stopService(i); } }); }
    @JavascriptInterface public void ecran(boolean o) { runOnUiThread(() -> { if (o) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); }); }
    @JavascriptInterface public void rappels(String j) { fil.execute(() -> Rappel.programmer(MainActivity.this, j)); }
    @JavascriptInterface public boolean googleConnecte() { return google.connecte(); }
    @JavascriptInterface public void googleDeconnecter() { google.deconnecter(); }
    @JavascriptInterface public void googleConnecter(String id, String secret, String portee) { fil.execute(() -> { String r; try { google.connecter(id, secret, portee, this::lien); r = "ok"; } catch (Exception e) { r = String.valueOf(e.getMessage()); } js("window.percysRetour(" + JSONObject.quote(r) + ")"); }); }
    @JavascriptInterface public void googleJeton(String k) { fil.execute(() -> { String r; try { r = google.jeton(); } catch (Exception e) { r = "!" + e.getMessage(); } js("window.percysJ[" + JSONObject.quote(k) + "](" + JSONObject.quote(r) + ")"); }); }
  }
}
