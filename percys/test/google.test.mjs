import test from 'node:test'; import assert from 'node:assert/strict'; import http from 'node:http'; import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import crypto from 'node:crypto'; import { createRequire } from 'node:module';
const creer = createRequire(import.meta.url)('../electron/google.cjs');
test('connexion Google complète, renouvellement et déconnexion', async () => {
  const d = fs.mkdtempSync(path.join(os.tmpdir(), 'percys-')); let defi, n = 0, revoque = false;
  const s = http.createServer((q, r) => { let b = ''; q.on('data', (x) => (b += x)).on('end', () => { const p = new URLSearchParams(b); r.setHeader('content-type', 'application/json'); if (q.url === '/revoke') { revoque = true; return r.end('{}'); }
    if (p.get('grant_type') === 'authorization_code') { assert.equal(crypto.createHash('sha256').update(p.get('code_verifier')).digest('base64url'), defi); return r.end(JSON.stringify({ access_token: 'a0', refresh_token: 'r', expires_in: 1 })); }
    if (p.get('refresh_token') !== 'r') { r.statusCode = 400; return r.end('{"error":"invalid_grant"}'); } r.end(JSON.stringify({ access_token: 'a' + ++n, expires_in: 3600 })); }); });
  await new Promise((ok) => s.listen(0, '127.0.0.1', ok)); const u = `http://127.0.0.1:${s.address().port}`, coffre = { isEncryptionAvailable: () => true, encryptString: (x) => Buffer.from(x).reverse(), decryptString: (x) => Buffer.from(x).reverse().toString() };
  const opts = { dossier: d, coffre, jetons: u + '/token', revoque: u + '/revoke', ouvrir: async (l) => { const p = new URL(l).searchParams; defi = p.get('code_challenge'); const re = p.get('redirect_uri'); assert.equal((await fetch(`${re}/?state=faux&code=x`)).status, 404); await fetch(`${re}/?state=${p.get('state')}&code=ok`); } };
  const g = creer(opts); assert.equal(g.connecte(), false); await assert.rejects(g.jeton()); await g.connecter('id', 'sec', 'p'); assert.equal(g.connecte(), true); assert.equal(await g.jeton(), 'a1'); assert.equal(await g.jeton(), 'a1'); assert.equal(await creer(opts).jeton(), 'a1');
  await g.deconnecter(); assert.equal(g.connecte(), false); assert.ok(revoque); s.closeAllConnections(); s.close();
});
