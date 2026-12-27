// Connexion Google (OAuth 2 + PKCE, retour sur 127.0.0.1). Les jetons sont chiffrés par Windows.
const http = require('node:http'), crypto = require('node:crypto'), fs = require('node:fs'), path = require('node:path');
module.exports = ({ dossier, coffre, ouvrir, focus, auth = 'https://accounts.google.com/o/oauth2/v2/auth', jetons = 'https://oauth2.googleapis.com/token', revoque = 'https://oauth2.googleapis.com/revoke' }) => {
  const f = path.join(dossier, 'google.bin'); let c = null, enCours;
  const lire = () => { if (c) return c; try { c = JSON.parse(coffre.decryptString(fs.readFileSync(f))); } catch { c = null; } return c; };
  const garder = (x) => { c = x; if (!coffre.isEncryptionAvailable()) throw new Error('Le chiffrement du système est indisponible : connexion impossible en sécurité.'); fs.writeFileSync(f, coffre.encryptString(JSON.stringify(x))); };
  const post = async (p) => { let r; try { r = await fetch(jetons, { method: 'POST', body: new URLSearchParams(p) }); } catch { throw new Error('Pas de connexion à Google. Vérifie Internet.'); } const j = await r.json().catch(() => ({})); if (!r.ok) { const e = new Error(j.error === 'invalid_grant' ? 'La connexion à YouTube a expiré. Reconnecte ta chaîne dans Réglages.' : j.error === 'invalid_client' ? 'Identifiant ou code secret refusé par Google.' : 'Google a refusé la connexion : ' + (j.error_description || j.error || r.status)); e.code = j.error; throw e; } return j; };
  return {
    connecte: () => !!lire()?.refresh,
    async connecter(id, secret, portee) {
      enCours?.(); const v = crypto.randomBytes(48).toString('base64url'), etat = crypto.randomBytes(16).toString('hex'), s = http.createServer();
      await new Promise((ok) => s.listen(0, '127.0.0.1', ok)); const retour = `http://127.0.0.1:${s.address().port}`;
      try {
        const code = await new Promise((ok, ko) => {
          const t = setTimeout(() => ko(new Error('Connexion non terminée à temps. Réessaie.')), 3e5); enCours = () => { clearTimeout(t); ko(new Error('Connexion relancée.')); };
          s.on('request', (q, r) => { const u = new URL(q.url, retour); if (u.pathname !== '/' || u.searchParams.get('state') !== etat) { r.writeHead(404); return r.end(); } const code = u.searchParams.get('code'); r.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8', Connection: 'close' }); r.end(`<meta name=viewport content="width=device-width"><body style="font:20px sans-serif;text-align:center;padding:15vh 20px"><h1>${code ? 'Chaîne connectée' : 'Connexion annulée'}</h1><p>Tu peux fermer cette page et revenir dans Percys.`); clearTimeout(t); code ? ok(code) : ko(new Error('Connexion annulée.')); });
          const u = new URL(auth); for (const [k, x] of Object.entries({ client_id: id, redirect_uri: retour, response_type: 'code', scope: portee, state: etat, access_type: 'offline', prompt: 'consent', code_challenge_method: 'S256', code_challenge: crypto.createHash('sha256').update(v).digest('base64url') })) u.searchParams.set(k, x); ouvrir(u.href);
        });
        const j = await post({ client_id: id, client_secret: secret, code, code_verifier: v, redirect_uri: retour, grant_type: 'authorization_code' }); if (!j.refresh_token) throw new Error('Google n’a pas donné d’accès durable. Réessaie.');
        garder({ id, secret, refresh: j.refresh_token, acces: j.access_token, fin: Date.now() + j.expires_in * 1000 }); focus?.();
      } finally { enCours = null; s.close(); }
    },
    async jeton() { const x = lire(); if (!x) throw new Error('Connecte d’abord ta chaîne dans Réglages.'); if (x.fin > Date.now() + 6e4) return x.acces; const j = await post({ client_id: x.id, client_secret: x.secret, refresh_token: x.refresh, grant_type: 'refresh_token' }); garder({ ...x, acces: j.access_token, fin: Date.now() + j.expires_in * 1000 }); return j.access_token; },
    async deconnecter() { const x = lire(); c = null; fs.rmSync(f, { force: true }); if (x) await fetch(revoque, { method: 'POST', body: new URLSearchParams({ token: x.refresh }) }).catch(() => {}); },
  };
};
