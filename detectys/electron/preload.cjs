const { contextBridge, ipcRenderer: i } = require('electron');
const a = (n) => (...x) => i.invoke('detectys:' + n, ...x).then((r) => { if (r?.erreur) throw new Error(r.erreur); return r?.v; });
contextBridge.exposeInMainWorld('pc', Object.fromEntries(['lireEtat', 'ecrireEtat', 'enregistrer', 'rapport', 'montrer', 'occupe'].map((n) => [n, a(n)])));
