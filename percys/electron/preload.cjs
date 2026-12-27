const { contextBridge, ipcRenderer: i } = require('electron');
const a = (n) => (...x) => i.invoke('percys:' + n, ...x).then((r) => { if (r?.erreur) throw new Error(r.erreur); return r?.v; });
contextBridge.exposeInMainWorld('percysPC', Object.fromEntries(['ouvrir', 'ecrire', 'fermer', 'annuler', 'montrer', 'lien', 'copier', 'occupe', 'ecran', 'rappels', 'googleConnecter', 'googleJeton', 'googleConnecte', 'googleDeconnecter'].map((n) => [n, a(n)])));
