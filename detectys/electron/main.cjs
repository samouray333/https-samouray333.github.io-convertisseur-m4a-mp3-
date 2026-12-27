const { app, BrowserWindow, protocol, net, ipcMain, shell, Menu, dialog } = require('electron');
const fsp = require('node:fs/promises'), fs = require('node:fs'), path = require('node:path'), { pathToFileURL } = require('node:url');
if (process.env.DETECTYS_DONNEES) app.setPath('userData', process.env.DETECTYS_DONNEES);
app.commandLine.appendSwitch('lang', 'fr'); app.setAppUserModelId('com.echomatras.detectys');
const WWW = path.join(__dirname, '..', 'www'); let fen, occupe = false;
protocol.registerSchemesAsPrivileged([{ scheme: 'detectys', privileges: { standard: true, secure: true, supportFetchAPI: true, stream: true, codeCache: true } }]);
const sortie = () => process.env.DETECTYS_SORTIE || path.join(app.getPath('documents'), 'Detectys'), etat = () => path.join(app.getPath('userData'), 'etat.json');
const propre = (n) => String(n).replace(/[<>:"/\\|?*\x00-\x1f]/g, '_').replace(/[. ]+$/, '').slice(0, 120) || 'rapport';
const libre = async (nom) => { const d = sortie(); await fsp.mkdir(d, { recursive: true }); const { name, ext } = path.parse(propre(nom)); let p = path.join(d, name + ext); for (let i = 2; fs.existsSync(p); i++) p = path.join(d, `${name} (${i})${ext}`); return p; };
let file = Promise.resolve();
const actions = {
  async lireEtat() { for (const p of [etat(), etat() + '.bak']) try { return JSON.parse(await fsp.readFile(p, 'utf8')); } catch (e) { if (e.code !== 'ENOENT') await fsp.copyFile(p, p + '.abime').catch(() => {}); } return null; },
  ecrireEtat(e) { return (file = file.catch(() => {}).then(async () => { const p = etat(), t = JSON.stringify(e); await fsp.mkdir(path.dirname(p), { recursive: true }); await fsp.writeFile(p + '.tmp', t); await fsp.copyFile(p, p + '.bak').catch(() => {}); await fsp.rename(p + '.tmp', p); })); },
  async enregistrer(nom, texte) { const p = await libre(nom); await fsp.writeFile(p, String(texte)); return p; },
  async rapport(nom) { const p = await libre(nom); await fsp.writeFile(p, await fen.webContents.printToPDF({ pageSize: 'A4', printBackground: true, margins: { top: 0.5, bottom: 0.5, left: 0.5, right: 0.5 } })); return p; },
  montrer(p) { const r = path.resolve(String(p)); if (r.startsWith(path.resolve(sortie()) + path.sep)) shell.showItemInFolder(r); },
  occupe(o, part) { occupe = !!o; fen?.setProgressBar(o ? part ?? 2 : -1); },
};
for (const [n, f] of Object.entries(actions)) ipcMain.handle('detectys:' + n, async (e, ...x) => { if (!e.senderFrame?.url.startsWith('detectys://app/')) return { erreur: 'Origine refusée' }; try { return { v: await f(...x) }; } catch (y) { return { erreur: y.code === 'ENOSPC' ? 'Plus assez de place sur le disque.' : ['EPERM', 'EACCES'].includes(y.code) ? 'Windows refuse l’écriture dans Documents\\Detectys. Autorise Detectys dans la protection contre les rançongiciels.' : y.message }; } });
if (!app.requestSingleInstanceLock()) app.quit(); else {
  app.on('second-instance', () => { if (fen) { if (fen.isMinimized()) fen.restore(); fen.focus(); } }); app.on('window-all-closed', () => app.quit());
  app.whenReady().then(() => {
    protocol.handle('detectys', async (q) => { const u = new URL(q.url), p = path.normalize(path.join(WWW, decodeURIComponent(u.pathname === '/' ? '/index.html' : u.pathname))); if (u.host !== 'app' || !p.startsWith(WWW + path.sep)) return new Response('', { status: 404 }); const r = await net.fetch(pathToFileURL(p).href).catch(() => null); if (!r) return new Response('', { status: 404 }); const h = new Headers(r.headers); if (p.endsWith('.mjs')) h.set('Content-Type', 'text/javascript'); if (p.endsWith('.wasm')) h.set('Content-Type', 'application/wasm'); h.set('Cross-Origin-Opener-Policy', 'same-origin'); h.set('Cross-Origin-Embedder-Policy', 'require-corp'); return new Response(r.body, { status: 200, headers: h }); });
    Menu.setApplicationMenu(null);
    fen = new BrowserWindow({ width: 1440, height: 920, minWidth: 980, minHeight: 640, show: false, backgroundColor: '#0D1518', title: 'Detectys', icon: path.join(WWW, 'icone.png'), webPreferences: { preload: path.join(__dirname, 'preload.cjs'), sandbox: true, backgroundThrottling: false } });
    const s = fen.webContents.session; s.setPermissionRequestHandler((_, p, cb) => cb(false)); fen.webContents.setWindowOpenHandler(() => ({ action: 'deny' })); fen.webContents.on('will-navigate', (e) => e.preventDefault());
    // 100 % local : aucune requête ne sort du PC
    s.webRequest.onBeforeRequest((d, cb) => cb({ cancel: !/^(detectys|file|blob|data|devtools|chrome-extension):/.test(d.url) }));
    fen.webContents.on('before-input-event', (_, i) => { if (i.type === 'keyDown' && i.key === 'F11') fen.setFullScreen(!fen.isFullScreen()); });
    fen.webContents.on('render-process-gone', (_, d) => { if (d.reason !== 'clean-exit') { occupe = false; dialog.showErrorBox('Detectys', 'L’analyse a manqué de mémoire. L’appli redémarre, tes signatures sont conservées.'); fen.reload(); } });
    fen.on('close', (e) => { if (occupe && dialog.showMessageBoxSync(fen, { type: 'question', message: 'Une analyse est en cours. Quitter quand même ?', buttons: ['Continuer l’analyse', 'Quitter'], cancelId: 0 }) === 0) e.preventDefault(); });
    fen.once('ready-to-show', () => fen.show()); fen.loadURL('detectys://app/');
  });
}
