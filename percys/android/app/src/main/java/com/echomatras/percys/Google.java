package com.echomatras.percys;
import android.content.*; import android.net.Uri; import android.security.keystore.*; import android.util.Base64;
import java.io.*; import java.net.*; import java.nio.charset.StandardCharsets; import java.security.*; import javax.crypto.*; import javax.crypto.spec.GCMParameterSpec; import org.json.*;
/** Connexion Google : OAuth 2 + PKCE, retour sur 127.0.0.1, jetons chiffrés par le Keystore. */
class Google {
  interface Ouvrir { void url(String u); }
  private final SharedPreferences p; private volatile ServerSocket srv;
  Google(Context c) { p = c.getSharedPreferences("google", 0); }
  boolean connecte() { return p.contains("j"); }
  private SecretKey cle() throws Exception {
    KeyStore k = KeyStore.getInstance("AndroidKeyStore"); k.load(null); if (k.containsAlias("percys")) return (SecretKey) k.getKey("percys", null);
    KeyGenerator g = KeyGenerator.getInstance("AES", "AndroidKeyStore"); g.init(new KeyGenParameterSpec.Builder("percys", KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT).setBlockModes("GCM").setEncryptionPaddings("NoPadding").build()); return g.generateKey();
  }
  private void garder(JSONObject j) throws Exception { Cipher c = Cipher.getInstance("AES/GCM/NoPadding"); c.init(Cipher.ENCRYPT_MODE, cle()); p.edit().putString("j", Base64.encodeToString(c.doFinal(j.toString().getBytes(StandardCharsets.UTF_8)), Base64.NO_WRAP)).putString("iv", Base64.encodeToString(c.getIV(), Base64.NO_WRAP)).apply(); }
  private JSONObject lire() throws Exception { if (!connecte()) throw new Exception("Connecte d’abord ta chaîne dans Réglages."); try { Cipher c = Cipher.getInstance("AES/GCM/NoPadding"); c.init(Cipher.DECRYPT_MODE, cle(), new GCMParameterSpec(128, Base64.decode(p.getString("iv", ""), 0))); return new JSONObject(new String(c.doFinal(Base64.decode(p.getString("j", ""), 0)), StandardCharsets.UTF_8)); } catch (GeneralSecurityException e) { p.edit().clear().apply(); throw new Exception("La connexion a été perdue. Reconnecte ta chaîne dans Réglages."); } }
  private static String alea(int n) { byte[] b = new byte[n]; new SecureRandom().nextBytes(b); return b64(b); }
  private static String b64(byte[] b) { return Base64.encodeToString(b, Base64.URL_SAFE | Base64.NO_PADDING | Base64.NO_WRAP); }
  private static JSONObject post(String url, String... kv) throws Exception {
    StringBuilder s = new StringBuilder(); for (int i = 0; i < kv.length; i += 2) s.append(i > 0 ? "&" : "").append(kv[i]).append('=').append(URLEncoder.encode(kv[i + 1], "UTF-8"));
    HttpURLConnection h = (HttpURLConnection) new URL(url).openConnection(); h.setConnectTimeout(20000); h.setReadTimeout(20000); h.setDoOutput(true); int code; String r;
    try { try (OutputStream o = h.getOutputStream()) { o.write(s.toString().getBytes(StandardCharsets.UTF_8)); } code = h.getResponseCode(); InputStream in = code < 400 ? h.getInputStream() : h.getErrorStream(); ByteArrayOutputStream b = new ByteArrayOutputStream(); byte[] t = new byte[8192]; for (int n; in != null && (n = in.read(t)) > 0; ) b.write(t, 0, n); r = b.toString("UTF-8"); } catch (IOException e) { throw new Exception("Pas de connexion à Google. Vérifie Internet."); }
    JSONObject j; try { j = new JSONObject(r.isEmpty() ? "{}" : r); } catch (JSONException e) { j = new JSONObject(); }
    if (code >= 400) { String e = j.optString("error"); throw new Exception(e.equals("invalid_grant") ? "La connexion à YouTube a expiré. Reconnecte ta chaîne dans Réglages." : e.equals("invalid_client") ? "Identifiant ou code secret refusé par Google." : "Google a refusé la connexion : " + j.optString("error_description", e)); } return j;
  }
  void connecter(String id, String secret, String portee, Ouvrir o) throws Exception {
    ServerSocket vieux = srv; if (vieux != null) vieux.close();
    String v = alea(48), etat = alea(16), code = null; ServerSocket s = new ServerSocket(0, 5, InetAddress.getByName("127.0.0.1")); srv = s; String retour = "http://127.0.0.1:" + s.getLocalPort();
    try {
      String defi = b64(MessageDigest.getInstance("SHA-256").digest(v.getBytes(StandardCharsets.US_ASCII)));
      o.url(Uri.parse("https://accounts.google.com/o/oauth2/v2/auth").buildUpon().appendQueryParameter("client_id", id).appendQueryParameter("redirect_uri", retour).appendQueryParameter("response_type", "code").appendQueryParameter("scope", portee).appendQueryParameter("state", etat).appendQueryParameter("access_type", "offline").appendQueryParameter("prompt", "consent").appendQueryParameter("code_challenge_method", "S256").appendQueryParameter("code_challenge", defi).build().toString());
      long fin = System.currentTimeMillis() + 300000; boolean recu = false;
      while (!recu) {
        s.setSoTimeout((int) Math.max(1, fin - System.currentTimeMillis())); Socket k;
        try { k = s.accept(); } catch (SocketTimeoutException e) { throw new Exception("Connexion non terminée à temps. Réessaie."); } catch (SocketException e) { throw new Exception("Connexion relancée."); }
        try (Socket c = k) { c.setSoTimeout(5000); String l = new BufferedReader(new InputStreamReader(c.getInputStream())).readLine(); String[] q = l == null ? new String[0] : l.split(" "); if (q.length < 2) continue; Uri u = Uri.parse(retour + q[1]);
          if ("/".equals(u.getPath()) && etat.equals(u.getQueryParameter("state"))) { recu = true; code = u.getQueryParameter("code"); byte[] b = ("<meta name=viewport content='width=device-width'><body style='font:20px sans-serif;text-align:center;padding:15vh 20px'><h1>" + (code != null ? "Chaîne connectée" : "Connexion annulée") + "</h1><p>Reviens dans Percys.").getBytes(StandardCharsets.UTF_8); OutputStream w = c.getOutputStream(); w.write(("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: " + b.length + "\r\n\r\n").getBytes()); w.write(b); w.flush(); }
          else c.getOutputStream().write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".getBytes()); } catch (IOException ignore) {}
      }
    } finally { s.close(); if (srv == s) srv = null; }
    if (code == null) throw new Exception("Connexion annulée.");
    JSONObject j = post("https://oauth2.googleapis.com/token", "client_id", id, "client_secret", secret, "code", code, "code_verifier", v, "redirect_uri", retour, "grant_type", "authorization_code"); if (!j.has("refresh_token")) throw new Exception("Google n’a pas donné d’accès durable. Réessaie.");
    garder(new JSONObject().put("id", id).put("secret", secret).put("refresh", j.getString("refresh_token")).put("acces", j.getString("access_token")).put("fin", System.currentTimeMillis() + j.getLong("expires_in") * 1000));
  }
  synchronized String jeton() throws Exception { JSONObject x = lire(); if (x.getLong("fin") > System.currentTimeMillis() + 60000) return x.getString("acces"); JSONObject j = post("https://oauth2.googleapis.com/token", "client_id", x.getString("id"), "client_secret", x.getString("secret"), "refresh_token", x.getString("refresh"), "grant_type", "refresh_token"); garder(x.put("acces", j.getString("access_token")).put("fin", System.currentTimeMillis() + j.getLong("expires_in") * 1000)); return j.getString("access_token"); }
  void deconnecter() { String r = null; try { r = lire().getString("refresh"); } catch (Exception ignore) {} p.edit().clear().apply(); if (r != null) { final String t = r; new Thread(() -> { try { post("https://oauth2.googleapis.com/revoke", "token", t); } catch (Exception ignore) {} }).start(); } }
}
