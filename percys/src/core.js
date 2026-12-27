// Logique pure (sans interface) : testée par test/core.test.mjs
export const uid = () => Date.now().toString(36) + Math.random().toString(36).slice(2, 8);
export const borne = (v, a, b) => Math.min(b, Math.max(a, v));
export const mediane = (l) => {
  const s = l.filter(Number.isFinite).sort((a, b) => a - b);
  if (!s.length) return 0;
  const m = s.length >> 1;
  return s.length % 2 ? s[m] : (s[m - 1] + s[m]) / 2;
};

/* ---------- Dates (toujours en heure locale) ---------- */
export const isoJour = (d = new Date()) =>
  `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}`;
export const depuisIso = (s) => { const [y, m, j] = s.split('-').map(Number); return new Date(y, m - 1, j); };
export const plusJours = (s, n) => { const d = depuisIso(s); d.setDate(d.getDate() + n); return isoJour(d); };
export const lundi = (s) => plusJours(s, -((depuisIso(s).getDay() + 6) % 7));

/* ---------- Production ---------- */
export const STATUTS = [
  { id: 'idee', nom: 'Idée', action: 'Écrire l’accroche et le script' },
  { id: 'script', nom: 'Script', action: 'Tourner la vidéo' },
  { id: 'tournage', nom: 'Tournage', action: 'Monter la vidéo' },
  { id: 'montage', nom: 'Montage', action: 'Préparer titre, miniature et description' },
  { id: 'pret', nom: 'Prêt', action: 'Programmer la publication' },
  { id: 'publie', nom: 'Publié', action: 'Noter les résultats' },
];
export const noteIdee = (v) => {
  const n = v.note || {};
  return Math.round((((n.demande || 3) * 0.45 + (n.originalite || 3) * 0.35 + (n.facilite || 3) * 0.2) / 5) * 100);
};
export function publiesSemaine(videos, format, jour) {
  const a = lundi(jour), b = plusJours(a, 7);
  return videos.filter((v) => v.statut === 'publie' && v.format === format && v.date >= a && v.date < b).length;
}
// Nombre de semaines d'affilée où l'objectif est tenu (la semaine en cours compte si elle est déjà réussie)
export function serieSemaines(videos, cibles, jour) {
  if (!cibles.short && !cibles.long) return 0;
  const ok = (j) => ['short', 'long'].every((f) => publiesSemaine(videos, f, j) >= (cibles[f] || 0));
  let n = ok(jour) ? 1 : 0, j = plusJours(jour, -7);
  while (ok(j) && n < 520) { n++; j = plusJours(j, -7); }
  return n;
}
export function prochaines(videos, n = 5) {
  const rang = (v) => STATUTS.findIndex((s) => s.id === v.statut);
  return videos.filter((v) => v.statut !== 'publie')
    .sort((a, b) => (a.date || '9999').localeCompare(b.date || '9999') || rang(b) - rang(a) || noteIdee(b) - noteIdee(a))
    .slice(0, n);
}

/* ---------- Monétisation ---------- */
// Seuils connus au 26/12/2026. Hausse des paliers publicitaires annoncée pour le 01/02/2027.
export function paliers(jour = isoJour()) {
  const nouveau = jour >= '2027-02-01';
  return [
    { nom: 'Soutien des fans', detail: 'Membres, Super Merci, boutique', abos: 500, heures: 3000, vuesShorts: 3e6 },
    { nom: 'Revenus publicitaires', detail: 'Partage des revenus pub et Premium', abos: 1000, heures: nouveau ? 8000 : 4000, vuesShorts: nouveau ? 20e6 : 10e6 },
  ];
}

/* ---------- Titres et textes ---------- */
export function analyseTitre(titre, format = 'long') {
  const t = (titre || '').trim(), r = [];
  const add = (ok, txt) => r.push({ ok, txt });
  if (!t) return r;
  const max = format === 'short' ? 40 : 60;
  if (t.length > 100) add(false, `${t.length} caractères : YouTube refuse au-delà de 100.`);
  else add(t.length <= max, t.length <= max ? `${t.length} caractères : il s’affiche en entier sur mobile.` : `${t.length} caractères : risque d’être coupé sur mobile, vise ${max}.`);
  const mots = t.split(/\s+/);
  const maj = mots.filter((m) => m.length > 2 && m === m.toUpperCase() && /[A-ZÀ-Ý]/.test(m));
  add(maj.length <= 2 && maj.length < mots.length, maj.length > 2 || maj.length >= mots.length ? 'Trop de mots en majuscules : garde-les pour un ou deux mots.' : 'Majuscules bien dosées.');
  const concret = /\d/.test(t), question = /\?/.test(t);
  const tension = /\b(pourquoi|comment|sans|jamais|personne|erreurs?|secret|vérité|avant|contre|seul|pire|meilleure?s?|enfin|interdit|arrête|stop|testé|essayé|vs|ce que)\b/i.test(t);
  add(concret || question || tension, concret || question || tension
    ? `Il y a une raison de cliquer (${[concret && 'chiffre concret', question && 'question', tension && 'tension ou promesse'].filter(Boolean).join(', ')}).`
    : 'Rien n’intrigue encore : ajoute un chiffre, un enjeu ou une question.');
  if (/^(ma |mon |mes )?(vid[ée]o|vlog|short|épisode|ep\.?)\b/i.test(t)) add(false, 'Commence par le sujet, pas par « vidéo » ou « épisode ».');
  if (/[!?]{2,}/.test(t)) add(false, 'Un seul signe de ponctuation suffit.');
  return r;
}
export const nbMots = (s) => (s || '').trim().split(/\s+/).filter(Boolean).length;
export const dureeParlee = (s) => Math.round(nbMots(s) / 2.7); // environ 160 mots par minute
export const mmss = (s) => { s = Math.max(0, Math.round(s)); return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`; };
export const nettoieTags = (s) => {
  const vus = new Set();
  return (s || '').split(/[,\n]/).map((t) => t.trim().replace(/^#/, '')).filter((t) => t && !vus.has(t.toLowerCase()) && vus.add(t.toLowerCase()));
};
// YouTube compte les virgules, plus 2 guillemets pour les tags avec espace
export const longueurTags = (l) => l.reduce((n, t) => n + t.length + (/\s/.test(t) ? 2 : 0), Math.max(0, l.length - 1));

/* ---------- Montage : segments gardés d'une même source ---------- */
export const dureeSegments = (segs) => segs.reduce((n, [a, b]) => n + b - a, 0);
export function versSource(segs, t) { // temps du Short -> temps de la source
  for (const [a, b] of segs) { if (t < b - a) return a + t; t -= b - a; }
  return segs.length ? segs[segs.length - 1][1] - 1e-3 : 0;
}
export function versSortie(segs, ts) { // temps de la source -> temps du Short
  let n = 0;
  for (const [a, b] of segs) { if (ts < a) return n; if (ts < b) return n + ts - a; n += b - a; }
  return n;
}
// Enveloppe : valeurs RMS toutes les `pas` secondes, à partir de `t0`
export function enveloppe(pcm, sr, pas = 0.02) {
  const n = Math.max(1, Math.round(sr * pas)), out = new Float32Array(Math.floor(pcm.length / n));
  for (let i = 0; i < out.length; i++) {
    let s = 0;
    for (let k = i * n, e = k + n; k < e; k++) s += pcm[k] * pcm[k];
    out[i] = Math.sqrt(s / n);
  }
  return out;
}
export function parties(env, t0, { pas = 0.02, sensibilite = 0.5, silenceMin = 0.35, marge = 0.1 } = {}) {
  if (!env.length) return [];
  const tri = Float32Array.from(env).sort();
  const bas = tri[Math.floor(tri.length * 0.1)], haut = tri[Math.floor(tri.length * 0.95)];
  const fin = t0 + env.length * pas;
  if (haut < 1e-4) return [[t0, fin]];
  const seuil = Math.max(haut * (0.03 + 0.17 * sensibilite), Math.min(bas * 1.8, haut * 0.4));
  const brut = [];
  for (let i = 0; i < env.length; i++) {
    if (env[i] < seuil) continue;
    const a = t0 + i * pas, b = a + pas, d = brut[brut.length - 1];
    if (d && a - d[1] < silenceMin) d[1] = b; else brut.push([a, b]);
  }
  const l = [];
  for (const [a, b] of brut) {
    if (b - a < 0.08) continue; // claquement isolé
    const s = [Math.max(t0, a - marge), Math.min(fin, b + marge)], d = l[l.length - 1];
    if (d && s[0] <= d[1]) d[1] = s[1]; else l.push(s);
  }
  return l.length ? l : [[t0, fin]];
}

/* ---------- Sous-titres (temps exprimés dans la source) ---------- */
// mots : [{t, s, e}] -> lignes courtes
export function grouper(mots, max = 3, carMax = 18) {
  const l = [];
  for (const m of mots) {
    const d = l[l.length - 1];
    const dernier = d && d.mots[d.mots.length - 1];
    if (d && d.mots.length < max && m.s - d.e < 0.6 && !/[.!?…]$/.test(dernier.t) && (d.t + ' ' + m.t).length <= carMax) {
      d.mots.push(m); d.e = m.e; d.t += ' ' + m.t;
    } else l.push({ s: m.s, e: m.e, t: m.t, mots: [m] });
  }
  l.forEach((x, i) => { const n = l[i + 1]; if (n && n.s - x.e < 0.3) x.e = n.s; x.id = uid(); });
  return l;
}
export function reecrire(ligne, texte) { // garde les temps des mots quand leur nombre ne change pas
  const t = texte.replace(/\s+/g, ' ').trim(), p = t.split(' ');
  const mots = ligne.mots && ligne.mots.length === p.length ? ligne.mots.map((m, i) => ({ ...m, t: p[i] })) : repartir(p, [[ligne.s, ligne.e]]);
  return { ...ligne, t, mots };
}
export function repartir(mots, zones) { // place des mots sur les zones de parole, au prorata des lettres
  const poids = mots.map((m) => m.length + 1.5 + (/[.!?…]$/.test(m) ? 3 : /[,;:]$/.test(m) ? 1.5 : 0));
  const total = poids.reduce((a, b) => a + b, 0), duree = dureeSegments(zones);
  let n = 0;
  return mots.map((t, i) => {
    const s = versSource(zones, (n / total) * duree);
    n += poids[i];
    const e = versSource(zones, Math.max(0, (n / total) * duree - 1e-4));
    return { t, s, e: Math.max(e, s + 0.05) };
  });
}
export const sousTitreA = (lignes, ts) => lignes.find((l) => ts >= l.s && ts < l.e);
const tsrt = (t) => { const ms = Math.round(t * 1000), p = (n, l = 2) => String(n).padStart(l, '0'); return `${p(Math.floor(ms / 3600000))}:${p(Math.floor(ms / 60000) % 60)}:${p(Math.floor(ms / 1000) % 60)},${p(ms % 1000, 3)}`; };
export const versSrt = (lignes, segs) => lignes
  .map((l) => [versSortie(segs, l.s), versSortie(segs, l.e), l.t]).filter(([a, b]) => b - a > 0.03)
  .map(([a, b, t], i) => `${i + 1}\n${tsrt(a)} --> ${tsrt(b)}\n${t}\n`).join('\n');
export function lireSrt(txt, decalage = 0) {
  const re = /(?:(\d+):)?(\d+):(\d+)[,.](\d+)\s*-->\s*(?:(\d+):)?(\d+):(\d+)[,.](\d+)[^\n]*\n([\s\S]*?)(?=\n\s*\n|$)/g, l = [];
  const v = (h, m, s, ms) => (+h || 0) * 3600 + +m * 60 + +s + +ms.padEnd(3, '0') / 1000;
  for (const m of txt.replace(/\r/g, '').matchAll(re)) {
    const t = m[9].replace(/<[^>]+>/g, '').replace(/\s+/g, ' ').trim();
    if (t) l.push(...grouper(repartir(t.split(' '), [[v(m[1], m[2], m[3], m[4]) + decalage, v(m[5], m[6], m[7], m[8]) + decalage]])));
  }
  return l;
}

/* ---------- Statistiques ---------- */
export function ratios(videos) { // vues / médiane des vidéos du même format
  const med = {};
  for (const f of ['short', 'long']) med[f] = mediane(videos.filter((v) => v.format === f && v.stats?.vues != null).map((v) => v.stats.vues));
  return { med, de: (v) => (med[v.format] && v.stats?.vues != null ? v.stats.vues / med[v.format] : null) };
}
export const JOURS = ['dimanche', 'lundi', 'mardi', 'mercredi', 'jeudi', 'vendredi', 'samedi'];
export function meilleurJour(videos, format) {
  const l = videos.filter((v) => v.statut === 'publie' && v.format === format && v.date && v.stats?.vues != null);
  if (l.length < 8) return null; // pas assez de recul pour conclure
  const g = {};
  l.forEach((v) => (g[depuisIso(v.date).getDay()] ??= []).push(v.stats.vues));
  const c = Object.entries(g).filter(([, x]) => x.length >= 2).map(([j, x]) => ({ jour: +j, med: mediane(x), n: x.length })).sort((a, b) => b.med - a.med);
  return c.length > 1 ? c[0] : null;
}
export function conseils(videos) {
  const pub = videos.filter((v) => v.statut === 'publie' && v.stats?.vues != null), c = [];
  if (pub.length < 3) return [{ t: 'Pas encore assez de recul', d: 'À partir de 3 vidéos avec leurs résultats, Percys te dit ce qui marche. En attendant, une seule priorité : publier régulièrement.' }];
  const r = ratios(pub), tri = pub.map((v) => ({ v, x: r.de(v) })).sort((a, b) => b.x - a.x);
  if (tri[0].x >= 1.8) c.push({ t: `Refais un sujet proche de « ${tri[0].v.titre} »`, d: `Elle fait ${tri[0].x.toFixed(1).replace('.', ',')} fois ta médiane. Même sujet, nouvel angle : c’est ton pari le plus sûr.`, id: tri[0].v.id });
  const longs = pub.filter((v) => v.format === 'long' && v.stats.ctr > 0);
  if (longs.length >= 3) { const m = mediane(longs.map((v) => v.stats.ctr)); if (m < 4) c.push({ t: 'Travaille tes titres et miniatures', d: `Ton taux de clics médian est de ${m.toFixed(1).replace('.', ',')} %. Teste deux miniatures très différentes sur la prochaine vidéo.` }); }
  const ret = pub.filter((v) => v.stats.retention > 0);
  if (ret.length >= 3) for (const [f, bas] of [['short', 70], ['long', 35]]) {
    const l = ret.filter((v) => v.format === f), m = mediane(l.map((v) => v.stats.retention));
    if (l.length >= 3 && m < bas) c.push({ t: f === 'short' ? 'Tes Shorts perdent du monde trop tôt' : 'Resserre tes vidéos longues', d: `Rétention médiane : ${Math.round(m)} %. ${f === 'short' ? 'Coupe l’intro, montre le résultat dès la première seconde et enlève les silences.' : 'Tiens la promesse du titre dans les 30 premières secondes et coupe ce qui n’avance pas.'}` });
  }
  const j = meilleurJour(pub, 'short') || meilleurJour(pub, 'long');
  if (j) c.push({ t: `Le ${JOURS[j.jour]} te réussit bien`, d: `Médiane de ${Math.round(j.med).toLocaleString('fr-FR')} vues sur ${j.n} vidéos. C’est une tendance, pas une règle.` });
  if (!c.length) c.push({ t: 'Tes résultats sont réguliers', d: 'Aucune vidéo ne sort nettement du lot. C’est le moment de tenter un sujet ou un format plus risqué.' });
  return c;
}

/* ---------- Imports ---------- */
export function lireCsv(txt) {
  txt = txt.replace(/^\uFEFF/, '');
  const l1 = txt.split('\n', 1)[0], sep = [',', ';', '\t'].sort((a, b) => l1.split(b).length - l1.split(a).length)[0];
  const lignes = []; let ch = '', l = [], q = false;
  for (let i = 0; i < txt.length; i++) {
    const c = txt[i];
    if (q) { if (c === '"') { if (txt[i + 1] === '"') { ch += '"'; i++; } else q = false; } else ch += c; }
    else if (c === '"') q = true;
    else if (c === sep) { l.push(ch); ch = ''; }
    else if (c === '\n') { l.push(ch.replace(/\r$/, '')); lignes.push(l); l = []; ch = ''; }
    else ch += c;
  }
  if (ch || l.length) { l.push(ch); lignes.push(l); }
  return lignes.filter((x) => x.some((y) => y.trim()));
}
const nombre = (s) => { const t = (s || '').replace(/[\s\u202f\u00a0%]/g, ''); if (!t) return null; const n = parseFloat(/,\d{3}(\D|$)/.test(t) && !/\.\d{3}$/.test(t) && t.includes('.') ? t.replace(/,/g, '') : t.replace(',', '.')); return Number.isFinite(n) ? n : null; };
const MOIS = { janv: 0, jan: 0, févr: 1, fevr: 1, fév: 1, feb: 1, mars: 2, mar: 2, avr: 3, apr: 3, mai: 4, may: 4, juin: 5, jun: 5, juil: 6, jul: 6, août: 7, aout: 7, aug: 7, sept: 8, sep: 8, oct: 9, nov: 10, déc: 11, dec: 11 };
export function lireDate(s) {
  s = (s || '').trim().toLowerCase();
  let m;
  if ((m = s.match(/^(\d{4})-(\d\d)-(\d\d)/))) return `${m[1]}-${m[2]}-${m[3]}`;
  const mois = Object.keys(MOIS).sort((a, b) => b.length - a.length).find((k) => s.includes(k));
  const an = s.match(/\d{4}/), j = s.replace(/\d{4}/, '').match(/\d{1,2}/);
  return mois && an && j ? isoJour(new Date(+an[0], MOIS[mois], +j[0])) : '';
}
// Export « Tableau » de YouTube Studio, en français ou en anglais
export function lireExportStudio(txt) {
  const l = lireCsv(txt), h = (l[0] || []).map((x) => x.toLowerCase());
  const col = (...re) => { for (const r of re) { const i = h.findIndex((x) => r.test(x)); if (i >= 0) return i; } return -1; };
  const c = {
    id: col(/^contenu$|^content$|^vidéo$|^video$/), titre: col(/titre de la vid|video title/), date: col(/heure de publication|publish time/),
    duree: col(/^durée$|^duration$/), vues: col(/^vues$|^views$/), ctr: col(/taux de clics|click-through/), retention: col(/pourcentage moyen|average percentage/),
    abos: col(/^abonnés|^subscribers/), heures: col(/durée de visionnage|watch time/),
  };
  if (c.id < 0 || c.titre < 0 || c.vues < 0) throw new Error('Ce fichier ne ressemble pas à un export de YouTube Studio (colonnes Contenu, Titre et Vues introuvables).');
  const v = (r, k) => (c[k] >= 0 ? r[c[k]] : '');
  return l.slice(1).filter((r) => /^[\w-]{11}$/.test(r[c.id])).map((r) => ({
    ytId: r[c.id], titre: v(r, 'titre'), date: lireDate(v(r, 'date')), duree: nombre(v(r, 'duree')),
    stats: Object.fromEntries(['vues', 'ctr', 'retention', 'abos', 'heures'].map((k) => [k, nombre(v(r, k))]).filter(([, x]) => x != null)),
  }));
}
export const dureeIso = (s) => { const m = /^P(?:(\d+)D)?(?:T(?:(\d+)H)?(?:(\d+)M)?(?:(\d+)S)?)?$/.exec(s || ''); return m ? (+m[1] || 0) * 86400 + (+m[2] || 0) * 3600 + (+m[3] || 0) * 60 + (+m[4] || 0) : 0; };
// Fusionne des vidéos en ligne dans la liste locale (par identifiant, sinon par titre identique)
export function fusionner(videos, recues) {
  let nv = 0, maj = 0;
  const cle = (s) => (s || '').toLowerCase().replace(/\s+/g, ' ').trim();
  for (const r of recues) {
    let v = videos.find((x) => x.ytId === r.ytId) || videos.find((x) => !x.ytId && cle(x.titre) && cle(x.titre) === cle(r.titre));
    if (v) maj++; else { v = nouvelleVideo({ titre: r.titre, format: r.duree && r.duree <= 180 ? 'short' : 'long' }); videos.push(v); nv++; }
    Object.assign(v, { ytId: r.ytId, statut: 'publie', date: r.date || v.date, stats: { ...v.stats, ...r.stats }, majStats: Date.now() });
    if (r.vignette) v.vignette = r.vignette;
  }
  return { nv, maj };
}
export const nouvelleVideo = (x = {}) => ({
  id: uid(), titre: '', format: 'short', statut: 'idee', note: { demande: 3, originalite: 3, facilite: 3 }, accroche: '', script: '', description: '', tags: '',
  notes: '', titres: [], date: '', heure: '', liste: {}, stats: {}, ytId: '', cree: Date.now(), ...x,
});
export const versCsv = (videos) => {
  const q = (x) => { let s = String(x ?? ''); if (/^[=+\-@\t]/.test(s)) s = "'" + s; return `"${s.replace(/"/g, '""')}"`; };
  const cols = [['Titre', (v) => v.titre], ['Format', (v) => v.format], ['Statut', (v) => STATUTS.find((s) => s.id === v.statut)?.nom], ['Date', (v) => v.date], ['Vues', (v) => v.stats?.vues], ['Taux de clics %', (v) => v.stats?.ctr], ['Rétention %', (v) => v.stats?.retention], ['Abonnés gagnés', (v) => v.stats?.abos], ['Tags', (v) => v.tags], ['Lien', (v) => (v.ytId ? 'https://youtu.be/' + v.ytId : '')]];
  return '\uFEFF' + [cols.map((c) => q(c[0])), ...videos.map((v) => cols.map((c) => q(c[1](v))))].map((l) => l.join(';')).join('\r\n');
};
// Rétention x script : à quelle phrase les gens partent (temps estimés d'après la longueur des phrases)
export function chutes(script, courbe, duree) {
  const ph = (script || '').split(/\n+|(?<=[.!?…])\s+/).map((x) => x.replace(/^\[[^\]]*\]\s*/, '').trim()).filter((x) => x && !/:$/.test(x));
  if (ph.length < 3 || courbe.length < 5) return [];
  const y = (x) => { const c = courbe.find((p) => p.x >= x) || courbe[courbe.length - 1]; return c.y; };
  const total = nbMots(ph.join(' ')); let n = 0;
  const l = ph.map((t) => { const a = n / total; n += nbMots(t); const b = n / total; return { t, a: a * duree, b: b * duree, perte: Math.max(0, y(a) - y(b)) * 100, vitesse: Math.max(0, y(a) - y(b)) / Math.max(b - a, 0.02) }; });
  const seuil = [...l].sort((a, b) => b.vitesse - a.vitesse).slice(0, Math.min(3, Math.ceil(l.length / 4))).filter((x) => x.perte >= 2);
  return l.map((x) => ({ ...x, forte: seuil.includes(x) }));
}
