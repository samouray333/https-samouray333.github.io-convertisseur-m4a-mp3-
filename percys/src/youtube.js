// YouTube : lecture publique (clé API) ou pilotage de sa propre chaîne (connexion Google)
import { google } from './platform.js';
import { dureeIso, isoJour } from './core.js';
export const PORTEE = 'https://www.googleapis.com/auth/youtube.force-ssl https://www.googleapis.com/auth/yt-analytics.readonly';
const V3 = 'https://www.googleapis.com/youtube/v3/';
export const etat = { connecte: false, cle: '' };
export async function initialiser(cle) { etat.cle = cle || ''; etat.connecte = google ? await Promise.resolve(google.connecte()).catch(() => false) : false; }
export const disponible = () => etat.connecte || !!etat.cle;

const MSG = {
  quotaExceeded: 'Quota YouTube du jour épuisé. Il se recharge vers 9 h du matin (heure de Paris).', keyInvalid: 'Clé API refusée. Vérifie-la dans Réglages.', API_KEY_INVALID: 'Clé API refusée. Vérifie-la dans Réglages.',
  accessNotConfigured: 'Active « YouTube Data API v3 » (et « YouTube Analytics API ») dans ton projet Google Cloud, puis réessaie.', commentsDisabled: 'Les commentaires sont désactivés sur cette vidéo.',
  insufficientPermissions: 'Autorisation manquante : déconnecte puis reconnecte ta chaîne dans Réglages.', forbidden: 'YouTube a refusé cette action pour ton compte.',
};
async function traduire(r) {
  let j = {}; try { j = await r.json(); } catch {}
  const raison = j.error?.errors?.[0]?.reason || j.error?.details?.[0]?.reason;
  const e = new Error(MSG[raison] || j.error?.message?.replace(/<[^>]+>/g, '') || `Erreur YouTube ${r.status}`); e.raison = raison; e.status = r.status; return e;
}
async function appel(url, params = {}, { methode = 'GET', corps, type, moi } = {}) {
  const u = new URL(url.startsWith('http') ? url : V3 + url), h = {};
  for (const [k, v] of Object.entries(params)) if (v != null) u.searchParams.set(k, v);
  if (etat.connecte) h.Authorization = 'Bearer ' + (await google.jeton());
  else if (moi) throw new Error('Connecte d’abord ta chaîne dans Réglages.');
  else if (etat.cle) u.searchParams.set('key', etat.cle);
  else throw new Error('Ajoute une clé API ou connecte ta chaîne dans Réglages.');
  if (corps) h['Content-Type'] = type || 'application/json';
  let r;
  try { r = await fetch(u, { method: methode, headers: h, body: corps && !type ? JSON.stringify(corps) : corps }); } catch { throw new Error('Pas de connexion à YouTube. Vérifie Internet et réessaie.'); }
  if (!r.ok) throw await traduire(r);
  return r.status === 204 ? null : r.json();
}
const n = (x) => (x == null ? null : +x);
const mapChaine = (c) => ({ id: c.id, titre: c.snippet.title, avatar: c.snippet.thumbnails?.default?.url, uploads: c.contentDetails?.relatedPlaylists?.uploads, abos: n(c.statistics?.subscriberCount), vues: n(c.statistics?.viewCount), videos: n(c.statistics?.videoCount) });
export async function chaine(q) { // rien = ma chaîne ; sinon @pseudo, lien ou identifiant UC…
  const p = { part: 'snippet,statistics,contentDetails' };
  if (!q) p.mine = true;
  else {
    q = q.trim(); const id = q.match(/UC[\w-]{22}/)?.[0], at = q.match(/@([^/?\s]+)/)?.[1];
    if (id) p.id = id; else p.forHandle = '@' + decodeURIComponent(at || q.replace(/\s+/g, ''));
  }
  const r = await appel('channels', p, { moi: !q });
  if (!r.items?.length) throw new Error('Chaîne introuvable. Essaie avec son @pseudo exact.');
  return mapChaine(r.items[0]);
}
export function mapVideo(v) {
  const d = dureeIso(v.contentDetails?.duration), w = n(v.player?.embedWidth), h = n(v.player?.embedHeight);
  const pub = v.status?.publishAt || v.snippet.publishedAt;
  return {
    ytId: v.id, titre: v.snippet.title, description: v.snippet.description, tags: v.snippet.tags || [], categorie: v.snippet.categoryId, langue: v.snippet.defaultLanguage,
    date: isoJour(new Date(pub)), publie: pub, duree: d, court: d > 0 && d <= 180 && (!w || !h || h >= w), visibilite: v.status?.privacyStatus, programme: v.status?.publishAt || null,
    vignette: v.snippet.thumbnails?.medium?.url || v.snippet.thumbnails?.default?.url,
    stats: { vues: n(v.statistics?.viewCount) ?? 0, jaimes: n(v.statistics?.likeCount), commentaires: n(v.statistics?.commentCount) },
  };
}
export async function dernieres(uploads, max = 50) {
  const ids = []; let page;
  do {
    const r = await appel('playlistItems', { part: 'contentDetails', playlistId: uploads, maxResults: 50, pageToken: page }).catch((e) => { if (e.status === 404) return { items: [] }; throw e; });
    ids.push(...r.items.map((i) => i.contentDetails.videoId)); page = r.nextPageToken;
  } while (page && ids.length < max);
  return parIds(ids.slice(0, max));
}
export async function parIds(ids) {
  const l = [];
  for (let i = 0; i < ids.length; i += 50) l.push(...(await appel('videos', { part: 'snippet,contentDetails,statistics,status,player', maxHeight: 720, id: ids.slice(i, i + 50).join(','), maxResults: 50 })).items.map(mapVideo));
  return l;
}
/* ---------- Pilotage (connexion requise) ---------- */
// YouTube remplace tout le bloc « snippet » : on relit donc la fiche en ligne avant de la modifier
export async function modifier(ytId, { titre, description, tags, visibilite, programme }) {
  const r = await appel('videos', { part: 'snippet,status', id: ytId }, { moi: true }), v = r.items?.[0];
  if (!v) throw new Error('Vidéo introuvable sur ta chaîne.');
  const s = v.snippet, corps = { id: ytId, snippet: { title: titre ?? s.title, description: description ?? s.description, tags: tags ?? s.tags ?? [], categoryId: s.categoryId } };
  for (const k of ['defaultLanguage', 'defaultAudioLanguage']) if (s[k]) corps.snippet[k] = s[k];
  let part = 'snippet';
  if (visibilite || programme) {
    part += ',status';
    const { privacyStatus, embeddable, license, publicStatsViewable, selfDeclaredMadeForKids, containsSyntheticMedia } = v.status;
    corps.status = { privacyStatus: programme ? 'private' : visibilite || privacyStatus, embeddable, license, publicStatsViewable, selfDeclaredMadeForKids, containsSyntheticMedia };
    if (programme) corps.status.publishAt = programme;
  }
  return mapVideo(await appel('videos', { part }, { methode: 'PUT', corps, moi: true }));
}
export const miniature = (ytId, blob) => appel('https://www.googleapis.com/upload/youtube/v3/thumbnails/set', { videoId: ytId, uploadType: 'media' }, { methode: 'POST', corps: blob, type: blob.type, moi: true });
export async function envoyer(fichier, { titre, description, tags, programme }, progres) {
  const u = 'https://www.googleapis.com/upload/youtube/v3/videos?uploadType=resumable&part=snippet,status', jeton = await google.jeton();
  const r = await fetch(u, { method: 'POST', headers: { Authorization: 'Bearer ' + jeton, 'Content-Type': 'application/json', 'X-Upload-Content-Type': fichier.type || 'video/mp4', 'X-Upload-Content-Length': fichier.size },
    body: JSON.stringify({ snippet: { title: titre, description, tags, categoryId: '22' }, status: { privacyStatus: 'private', selfDeclaredMadeForKids: false, ...(programme ? { publishAt: programme } : {}) } }) });
  if (!r.ok) throw await traduire(r);
  return new Promise((ok, ko) => {
    const x = new XMLHttpRequest(); x.open('PUT', r.headers.get('Location')); x.upload.onprogress = (e) => progres(e.loaded / e.total);
    x.onload = () => (x.status < 300 ? ok(JSON.parse(x.responseText).id) : ko(new Error('Envoi refusé par YouTube (' + x.status + ').')));
    x.onerror = () => ko(new Error('Envoi interrompu. Vérifie Internet et recommence.')); x.send(fichier);
  });
}
export async function commentaires(chaineId) {
  const r = await appel('commentThreads', { part: 'snippet,replies', allThreadsRelatedToChannelId: chaineId, maxResults: 50, order: 'time', textFormat: 'plainText' }, { moi: true });
  return r.items.map((t) => { const c = t.snippet.topLevelComment.snippet; return { id: t.snippet.topLevelComment.id, ytId: t.snippet.videoId, auteur: c.authorDisplayName, avatar: c.authorProfileImageUrl, moi: c.authorChannelId?.value === chaineId, texte: c.textDisplay, date: c.publishedAt, jaimes: c.likeCount, repondu: (t.replies?.comments || []).some((x) => x.snippet.authorChannelId?.value === chaineId) }; });
}
export const repondre = (parentId, texte) => appel('comments', { part: 'snippet' }, { methode: 'POST', corps: { snippet: { parentId, textOriginal: texte } }, moi: true });
const ANALYTICS = 'https://youtubeanalytics.googleapis.com/v2/reports';
export async function analyses(ids) { // rétention moyenne, abonnés gagnés, heures
  const m = {};
  for (let i = 0; i < ids.length; i += 200) {
    const r = await appel(ANALYTICS, { ids: 'channel==MINE', startDate: '2005-02-14', endDate: isoJour(), dimensions: 'video', metrics: 'views,estimatedMinutesWatched,averageViewPercentage,subscribersGained', filters: 'video==' + ids.slice(i, i + 200).join(','), maxResults: 200, sort: '-views' }, { moi: true });
    for (const l of r.rows || []) m[l[0]] = { heures: Math.round(l[2] / 6) / 10, retention: Math.round(l[3] * 10) / 10, abos: l[4] };
  }
  return m;
}
export async function courbe(ytId) {
  const r = await appel(ANALYTICS, { ids: 'channel==MINE', startDate: '2005-02-14', endDate: isoJour(), dimensions: 'elapsedVideoTimeRatio', metrics: 'audienceWatchRatio', filters: 'video==' + ytId }, { moi: true });
  return (r.rows || []).map(([x, y]) => ({ x, y }));
}
export async function heuresChaine() { // progression vers la monétisation (indicatif)
  const q = (j, f) => appel(ANALYTICS, { ids: 'channel==MINE', startDate: isoJour(new Date(Date.now() - j * 864e5)), endDate: isoJour(), metrics: 'estimatedMinutesWatched,views', dimensions: 'creatorContentType' }, { moi: true });
  const [an, tri] = await Promise.all([q(365), q(90)]), somme = (r, i, ok) => (r.rows || []).filter((l) => ok(l[0])).reduce((a, l) => a + l[i], 0);
  const court = (t) => /short/i.test(t);
  return { heures: Math.round(somme(an, 1, (t) => !court(t)) / 60), vuesShorts: somme(tri, 2, court) };
}
