const { app, BrowserWindow, protocol, net, ipcMain, shell, clipboard, Notification, powerSaveBlocker, safeStorage, Menu } = require('electron');
const fs = require('node:fs'), fsp = fs.promises, path = require('node:path'), { pathToFileURL } = require('node:url');
if (process.env.PERCYS_DONNEES) app.setPath('userData', process.env.PERCYS_DONNEES);
app.commandLine.appendSwitch('lang', 'fr');
if (!app.requestSingleInstanceLock()) app.quit();
protocol.registerSchemesAsPrivileged([{ scheme: 'percys', privileges: { standard: true, secure: true, supportFetchAPI: true, stream: true, codeCache: true } }]);
const WWW = path.join(__dirname, '..', 'www'); let fen, google;
const racine = () => process.env.PERCYS_SORTIE || path.join(app.getPath('documents'), 'Percys'), GENRES = { shorts: 'Shorts', miniatures: 'Miniatures', sauvegardes: 'Sauvegardes' };
const fichiers = new Map(); let num = 0, bloc = null, veille = null, minuteurs = [];
const libre = (d, n) => { const { name, ext } = path.parse(n); let p = path.join(d, n); for (let i = 2; fs.existsSync(p); i++) p = path.join(d, `${name} (${i})${ext}`); return p; };
const actions = {
  async ouvrir(nom, genre) { if (!GENRES[genre]) throw new Error('Dossier inconnu.'); const d = path.join(racine(), GENRES[genre]); await fsp.mkdir(d, { recursive: true }); const p = libre(d, path.basename(String(nom))), h = await fsp.open(p + '.part', 'w'); fichiers.set(++num, { p, h }); return num; },
  async ecrire(id, d, pos) { const f = fichiers.get(id); let o = 0; while (o < d.length) o += (await f.h.write(d, o, d.length - o, pos + o)).bytesWritten; },
  async fermer(id) { const f = fichiers.get(id); fichiers.delete(id); await f.h.close(); await fsp.rename(f.p + '.part', f.p); return { uri: f.p, nom: path.basename(f.p), lieu: path.dirname(f.p) }; },
  async annuler(id) { const f = fichiers.get(id); if (!f) return; fichiers.delete(id); await f.h.close().catch(() => {}); await fsp.rm(f.p + '.part', { force: true }); },
  montrer(p) { const r = path.resolve(String(p)); if (r.startsWith(path.resolve(racine()) + path.sep)) shell.showItemInFolder(r); },
  lien(u) { if (/^https:\/\//.test(u)) return shell.openExternal(u); }, copier(t) { clipboard.writeText(String(t)); },
  occupe(o) { if (o && bloc == null) bloc = powerSaveBlocker.start('prevent-app-suspension'); if (!o && bloc != null) { powerSaveBlocker.stop(bloc); bloc = null; } if (!o) fen?.setProgressBar(-1); else fen?.setProgressBar(2); },
  ecran(o) { if (o && veille == null) veille = powerSaveBlocker.start('prevent-display-sleep'); if (!o && veille != null) { powerSaveBlocker.stop(veille); veille = null; } },
  rappels(j) { minuteurs.forEach(clearTimeout); minuteurs = JSON.parse(j).filter((r) => r.at - Date.now() < 2 ** 31 - 1).map((r) => setTimeout(() => new Notification({ title: r.titre, body: r.texte }).show(), Math.max(0, r.at - Date.now()))); },
  googleConnecter: (...x) => google.connecter(...x), googleJeton: () => google.jeton(), googleConnecte: () => google.connecte(), googleDeconnecter: () => google.deconnecter(),
};
for (const [n, f] of Object.entries(actions)) ipcMain.handle('percys:' + n, async (e, ...x) => { if (!e.senderFrame?.url.startsWith('percys://app/')) return { erreur: 'Origine refusée' }; try { return { v: await f(...x) }; } catch (x2) { return { erreur: x2.code === 'ENOSPC' ? 'Plus assez de place sur le disque.' : ['EPERM', 'EACCES'].includes(x2.code) ? 'Windows refuse l’écriture dans Documents\\Percys. Autorise Percys dans la protection contre les rançongiciels.' : x2.message }; } });
app.setAppUserModelId('com.echomatras.percys');
app.on('second-instance', () => { if (fen) { if (fen.isMinimized()) fen.restore(); fen.focus(); } }); app.on('window-all-closed', () => app.quit());
app.whenReady().then(() => {
  google = require('./google.cjs')({ dossier: app.getPath('userData'), coffre: safeStorage, ouvrir: (u) => shell.openExternal(u), focus: () => fen?.focus() });
  protocol.handle('percys', async (q) => {
    const u = new URL(q.url), p = path.normalize(path.join(WWW, decodeURIComponent(u.pathname === '/' ? '/index.html' : u.pathname))); if (u.host !== 'app' || !p.startsWith(WWW + path.sep)) return new Response('', { status: 404 });
    const r = await net.fetch(pathToFileURL(p).href).catch(() => null); if (!r) return new Response('', { status: 404 }); const h = new Headers(r.headers); if (p.endsWith('.mjs')) h.set('Content-Type', 'text/javascript'); if (p.endsWith('.wasm')) h.set('Content-Type', 'application/wasm');
    h.set('Cross-Origin-Opener-Policy', 'same-origin'); h.set('Cross-Origin-Embedder-Policy', 'credentialless'); return new Response(r.body, { status: 200, headers: h }); // transcription sur plusieurs cœurs
  });
  Menu.setApplicationMenu(null);
  fen = new BrowserWindow({ width: 1320, height: 860, minWidth: 420, minHeight: 600, show: false, backgroundColor: '#2A1238', title: 'Percys', icon: path.join(WWW, 'icone.png'), webPreferences: { preload: path.join(__dirname, 'preload.cjs'), sandbox: true, backgroundThrottling: false, spellcheck: true } });
  fen.webContents.session.setSpellCheckerLanguages?.(['fr']); fen.webContents.setWindowOpenHandler(() => ({ action: 'deny' })); fen.webContents.on('will-navigate', (e) => e.preventDefault());
  fen.webContents.session.setPermissionRequestHandler((_, p, cb) => cb(p === 'persistent-storage' || p === 'clipboard-sanitized-write'));
  fen.webContents.on('before-input-event', (_, i) => { if (i.type === 'keyDown' && i.key === 'F11') fen.setFullScreen(!fen.isFullScreen()); });
  fen.once('ready-to-show', () => fen.show()); fen.loadURL('percys://app/');
  fen.on('close', (e) => { if (bloc != null && require('electron').dialog.showMessageBoxSync(fen, { type: 'question', message: 'Un export est en cours. Quitter quand même ?', buttons: ['Continuer l’export', 'Quitter'], cancelId: 0 }) === 0) e.preventDefault(); });
});
