// Pont vers Windows (Electron), Android (WebView) ou simple navigateur
const E = window.percysPC, A = window.PercysAndroid;
export const systeme = E ? 'windows' : A ? 'android' : 'web';
const b64 = (u8) => { let s = ''; for (let i = 0; i < u8.length; i += 0x8000) s += String.fromCharCode.apply(null, u8.subarray(i, i + 0x8000)); return btoa(s); };
const err = (r) => { if (r && r.startsWith('!')) throw new Error(r.slice(1)); return r; };

// Fichier écrit au fil de l'eau : la mémoire reste stable même sur un long export
// genre : shorts | miniatures | sauvegardes
export async function creerFichier(nom, genre, mime) {
  nom = nom.replace(/[\\/:*?"<>|\n\r\t]+/g, ' ').replace(/\s+/g, ' ').trim().replace(/^\.+/, '') || 'percys';
  if (E) {
    const id = await E.ouvrir(nom, genre);
    return { ecrire: (d, p) => E.ecrire(id, d, p), fermer: () => E.fermer(id), annuler: () => E.annuler(id) };
  }
  if (A) {
    const id = err(A.ouvrir(nom, genre, mime));
    return {
      ecrire: async (d, p) => { for (let i = 0; i < d.length; i += 786432) err(A.ecrire(id, b64(d.subarray(i, i + 786432)), p + i)); },
      fermer: async () => JSON.parse(err(A.fermer(id))), annuler: async () => { A.annuler(id); },
    };
  }
  const blocs = [];
  return {
    ecrire: async (d, p) => { blocs.push([p, d.slice()]); },
    fermer: async () => {
      const n = blocs.reduce((m, [p, d]) => Math.max(m, p + d.length), 0), u = new Uint8Array(n);
      for (const [p, d] of blocs) u.set(d, p);
      const uri = URL.createObjectURL(new Blob([u], { type: mime })), a = document.createElement('a');
      a.href = uri; a.download = nom; a.click();
      return { uri, lieu: 'Téléchargements', nom };
    },
    annuler: async () => { blocs.length = 0; },
  };
}
export async function enregistrer(nom, genre, mime, contenu) {
  const u = typeof contenu === 'string' ? new TextEncoder().encode(contenu) : new Uint8Array(await contenu.arrayBuffer());
  const f = await creerFichier(nom, genre, mime);
  try { await f.ecrire(u, 0); return await f.fermer(); } catch (e) { await f.annuler(); throw e; }
}
export const libelleOuvrir = E ? 'Ouvrir le dossier' : A ? 'Partager' : '';
export const montrer = (r, mime) => (E ? E.montrer(r.uri) : A ? A.partager(r.uri, mime) : null);
export const ouvrirLien = (u) => (E ? E.lien(u) : A ? A.lien(u) : window.open(u, '_blank', 'noopener'));
export async function copier(t) {
  if (A) return A.copier(t);
  if (E) return E.copier(t);
  await navigator.clipboard.writeText(t);
}
export const occupe = (oui) => { A?.occupe(oui); E?.occupe(oui); };
export const ecran = (oui) => { A?.ecran(oui); E?.ecran(oui); }; // prompteur : l'écran reste allumé
export const rappels = (l) => { const j = JSON.stringify(l); A?.rappels(j); E?.rappels(j); };

// Connexion Google : le navigateur du système s'ouvre, l'appli récupère la réponse en local
let attente = null;
window.percysRetour = (r) => { attente?.(r); attente = null; };
export const google = E || A ? {
  connecter: async (id, secret, portee) => {
    if (E) return E.googleConnecter(id, secret, portee);
    const r = await new Promise((ok) => { attente = ok; A.googleConnecter(id, secret, portee); });
    if (r !== 'ok') throw new Error(r);
  },
  jeton: async () => {
    if (E) return E.googleJeton();
    const r = await new Promise((ok) => { const n = 'j' + Math.random().toString(36).slice(2); (window.percysJ ??= {})[n] = (x) => { delete window.percysJ[n]; ok(x); }; A.googleJeton(n); });
    return err(r);
  },
  connecte: async () => (E ? E.googleConnecte() : A.googleConnecte()),
  deconnecter: async () => (E ? E.googleDeconnecter() : A.googleDeconnecter()),
} : null;
