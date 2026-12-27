// Moteur vidéo : lecture, analyse, rendu et export (WebCodecs via Mediabunny, sans serveur)
import { Input, Output, ALL_FORMATS, BlobSource, CanvasSink, AudioBufferSink, CanvasSource, AudioBufferSource, StreamTarget, Mp4OutputFormat, Quality, canEncodeAudio, canEncodeVideo } from 'mediabunny';
import { registerAacEncoder } from '@mediabunny/aac-encoder';
import { dureeSegments, versSource, sousTitreA, enveloppe, parties, borne } from './core.js';

export const POLICES = { Montserrat: '900', Anton: '400', Bangers: '400', 'Luckiest Guy': '400', 'Bricolage Grotesque Variable': '800' };
export const chargerPolices = () => Promise.all(Object.entries(POLICES).map(([p, g]) => document.fonts.load(`${g} 40px "${p}"`)));
export const STYLES = {
  punch: { nom: 'Punch', police: 'Montserrat', taille: 88, maj: true, contour: 16, actif: 'couleur' },
  bloc: { nom: 'Bloc', police: 'Montserrat', taille: 78, maj: false, contour: 12, actif: 'fond' },
  affiche: { nom: 'Affiche', police: 'Anton', taille: 108, maj: true, contour: 12, actif: 'couleur' },
  bd: { nom: 'BD', police: 'Luckiest Guy', taille: 92, maj: true, contour: 18, actif: 'zoom' },
  sobre: { nom: 'Sobre', police: 'Bricolage Grotesque Variable', taille: 62, maj: false, contour: 0, actif: 'aucun', fond: true },
};
export const projetVide = () => ({
  debut: 0, fin: 0, cadre: 'remplir', zoom: 1, x: 0, y: 0, sansSilence: false, sensibilite: 0.5, silenceMin: 0.35, segments: [],
  texte: '', texteDuree: 3, texteY: 0.2, textePolice: 'Montserrat', texteFond: '#FFD23F', texteCouleur: '#1B0B29',
  sous: [], sousActifs: true, style: 'punch', couleur: '#FFD23F', sousY: 0.66, sousTaille: 1,
  barre: false, voix: 1, boost: true, musique: 0.15, fps: 30, hauteur: 1920,
});

/* ---------- Dessin d'une image (identique à l'aperçu et à l'export) ---------- */
let petit;
function lignesDe(ctx, mots, max) {
  const l = [[]]; let w = 0; const esp = ctx.measureText(' ').width;
  for (const m of mots) { const k = ctx.measureText(m.t).width; if (w && w + esp + k > max) { l.push([]); w = 0; } l[l.length - 1].push({ ...m, w: k }); w += (w ? esp : 0) + k; }
  return { l, esp };
}
const rond = (ctx, x, y, w, h, r) => { ctx.beginPath(); ctx.roundRect(x, y, w, h, r); ctx.fill(); };
export function dessiner(ctx, W, H, img, iw, ih, p, tSortie, tSource, duree) {
  const k = W / 1080;
  ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.globalAlpha = 1; ctx.fillStyle = '#000'; ctx.fillRect(0, 0, W, H);
  if (img && iw && ih) {
    ctx.imageSmoothingEnabled = true; ctx.imageSmoothingQuality = 'medium';
    const couvre = Math.max(W / iw, H / ih), rentre = Math.min(W / iw, H / ih);
    if (p.cadre !== 'remplir') {
      if (!petit) { petit = document.createElement('canvas'); petit.width = 36; petit.height = 64; }
      const c = petit.getContext('2d', { willReadFrequently: false }), e = Math.max(36 / iw, 64 / ih);
      c.drawImage(img, (36 - iw * e) / 2, (64 - ih * e) / 2, iw * e, ih * e); // flou rapide : réduction puis agrandissement
      ctx.drawImage(petit, 1, 1, 34, 62, 0, 0, W, H); ctx.fillStyle = 'rgba(0,0,0,.35)'; ctx.fillRect(0, 0, W, H);
    }
    const e = (p.cadre === 'remplir' ? couvre : p.cadre === 'carre' ? Math.max(W / iw, W / ih) : rentre) * p.zoom;
    const w = iw * e, h = ih * e, cadreH = p.cadre === 'carre' ? W : H;
    const mx = Math.max(0, (w - W) / 2), my = Math.max(0, (h - cadreH) / 2);
    ctx.save();
    if (p.cadre === 'carre') { ctx.beginPath(); ctx.rect(0, (H - W) / 2, W, W); ctx.clip(); }
    ctx.drawImage(img, (W - w) / 2 - p.x * mx, (H - h) / 2 - p.y * my, w, h);
    ctx.restore();
  }
  ctx.textBaseline = 'alphabetic'; ctx.lineJoin = 'round'; ctx.textAlign = 'left';
  // Texte d'accroche
  if (p.texte.trim() && (p.texteDuree === 0 || tSortie < p.texteDuree)) {
    const f = 74 * k; ctx.font = `${POLICES[p.textePolice]} ${f}px "${p.textePolice}"`;
    const blocs = p.texte.trim().split('\n').flatMap((x) => lignesDe(ctx, x.split(/\s+/).map((t) => ({ t })), 860 * k).l.map((l) => l.map((m) => m.t).join(' ')));
    const hl = f * 1.28, y0 = p.texteY * H - (blocs.length * hl) / 2, a = borne(tSortie / 0.12, 0, 1);
    ctx.save(); ctx.translate(W / 2, y0); const s = 0.92 + 0.08 * a; ctx.scale(s, s);
    blocs.forEach((b, i) => { const w = ctx.measureText(b).width; ctx.fillStyle = p.texteFond; rond(ctx, -w / 2 - 26 * k, i * hl, w + 52 * k, hl + 1, 10 * k); });
    ctx.fillStyle = p.texteCouleur; blocs.forEach((b, i) => ctx.fillText(b, -ctx.measureText(b).width / 2, i * hl + f * 0.98));
    ctx.restore();
  }
  // Sous-titres
  const l = p.sousActifs && sousTitreA(p.sous, tSource);
  if (l) {
    const st = STYLES[p.style], f = st.taille * p.sousTaille * k; ctx.font = `${POLICES[st.police]} ${f}px "${st.police}"`;
    const mots = l.mots.map((m) => ({ ...m, t: st.maj ? m.t.toLocaleUpperCase('fr') : m.t }));
    let ia = 0; mots.forEach((m, i) => { if (tSource >= m.s - 0.02) ia = i; m.i = i; });
    const { l: li, esp } = lignesDe(ctx, mots, 900 * k), hl = f * 1.2; let y = p.sousY * H - ((li.length - 1) * hl) / 2;
    for (const g of li) {
      const w = g.reduce((n, m) => n + m.w, 0) + esp * (g.length - 1); let x = (W - w) / 2;
      if (st.fond) { ctx.fillStyle = 'rgba(20,8,32,.82)'; rond(ctx, x - 28 * k, y - f * 0.98, w + 56 * k, f * 1.36, 14 * k); }
      for (const m of g) {
        const act = m.i === ia; ctx.save(); ctx.translate(x + m.w / 2, y);
        if (act && st.actif === 'zoom') ctx.scale(1.14, 1.14);
        if (act && st.actif === 'fond') { ctx.fillStyle = p.couleur; rond(ctx, -m.w / 2 - 14 * k, -f * 0.92, m.w + 28 * k, f * 1.24, 14 * k); }
        const surFond = act && st.actif === 'fond';
        if (st.contour && !surFond) { ctx.strokeStyle = '#000'; ctx.lineWidth = st.contour * k * p.sousTaille; ctx.strokeText(m.t, -m.w / 2, 0); }
        ctx.fillStyle = surFond ? lisibleSur(p.couleur) : act && st.actif !== 'aucun' ? p.couleur : '#fff'; ctx.fillText(m.t, -m.w / 2, 0);
        ctx.restore(); x += m.w + esp;
      }
      y += hl;
    }
  }
  if (p.barre && duree) { ctx.fillStyle = 'rgba(255,255,255,.3)'; ctx.fillRect(0, 0, W, 12 * k); ctx.fillStyle = p.couleur; ctx.fillRect(0, 0, W * borne(tSortie / duree, 0, 1), 12 * k); }
}
export const lisibleSur = (hex) => { const [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16)); return r * 0.299 + g * 0.587 + b * 0.114 > 140 ? '#1B0B29' : '#FFFFFF'; };

/* ---------- Lecture ---------- */
export async function ouvrirMedia(fichier) {
  const input = new Input({ formats: ALL_FORMATS, source: new BlobSource(fichier) });
  let video, audio, duree;
  try { [video, audio, duree] = [await input.getPrimaryVideoTrack(), await input.getPrimaryAudioTrack(), await input.computeDuration()]; } catch { throw new Error('Format non reconnu. Utilise une vidéo MP4, MOV, MKV ou WebM.'); }
  if (video && !(await video.canDecode())) throw new Error('Cet appareil ne sait pas lire le codec de cette vidéo. Sur téléphone, règle la caméra sur H.264 (« compatibilité maximale »).');
  const muet = audio && !(await audio.canDecode()); if (muet) audio = null;
  return { fichier, input, video, audio, duree, muet, debut: video ? await video.getFirstTimestamp() : 0 };
}
export async function decoderMono(audio, a, b, sr, progres) { // mono au taux demandé, par tranches pour ménager la mémoire
  const out = new Float32Array(Math.ceil((b - a) * sr)), sink = new AudioBufferSink(audio);
  for await (const { buffer, timestamp } of sink.buffers(a, b)) {
    const ch = Array.from({ length: buffer.numberOfChannels }, (_, i) => buffer.getChannelData(i)), r = buffer.sampleRate / sr;
    const i0 = Math.round((timestamp - a) * sr), n = Math.floor(buffer.length / r);
    for (let i = 0; i < n; i++) {
      const o = i0 + i; if (o < 0 || o >= out.length) continue;
      const d = Math.floor(i * r), f = Math.max(d + 1, Math.min(buffer.length, Math.floor((i + 1) * r))); let s = 0;
      for (const c of ch) for (let j = d; j < f; j++) s += c[j];
      out[o] = s / ((f - d) * ch.length);
    }
    progres?.(borne((timestamp - a) / (b - a), 0, 1));
  }
  return out;
}
export async function zonesParlees(m, a, b, opts) {
  if (!m.audio) return [[a, b]];
  return parties(enveloppe(await decoderMono(m.audio, a, b, 8000), 8000), a, opts);
}

/* ---------- Moments forts d'une vidéo longue ---------- */
export function momentsForts(env, t0, { pas = 0.02, duree = 35, n = 5 } = {}) {
  const z = parties(env, t0, { pas, silenceMin: 0.5, marge: 0.12 }); if (!env.length) return [];
  const cum = [0], cum2 = [0]; const max = env.reduce((a, b) => Math.max(a, b), 1e-9);
  const parle = new Uint8Array(env.length); for (const [a, b] of z) parle.fill(1, Math.max(0, Math.floor((a - t0) / pas)), Math.ceil((b - t0) / pas));
  const cp = [0]; for (let i = 0; i < env.length; i++) { const e = env[i] / max; cum.push(cum[i] + e); cum2.push(cum2[i] + e * e); cp.push(cp[i] + parle[i]); }
  const total = t0 + env.length * pas, cand = [];
  for (const [a] of z) {
    let f = a + duree; const fz = z.filter(([, y]) => y > a + duree * 0.6 && y < a + duree * 1.35).sort((x, y) => Math.abs(x[1] - f) - Math.abs(y[1] - f))[0];
    f = Math.min(total, fz ? fz[1] : f); if (f - a < Math.min(10, (total - t0) * 0.5)) continue;
    const i = Math.max(0, Math.floor((a - t0) / pas)), j = Math.min(env.length, Math.floor((f - t0) / pas)), i3 = Math.min(j, i + Math.round(3 / pas)), L = j - i;
    if (L < 10) continue;
    const moy = (cum[j] - cum[i]) / L, ec = Math.sqrt(Math.max(0, (cum2[j] - cum2[i]) / L - moy * moy)), dens = (cp[j] - cp[i]) / L, att = (cum[i3] - cum[i]) / Math.max(1, i3 - i);
    cand.push({ debut: a, fin: f, score: moy * 1.2 + ec + dens * 0.5 + att });
  }
  cand.sort((a, b) => b.score - a.score); const l = [];
  for (const c of cand) if (l.length < n && l.every((x) => c.fin <= x.debut + 5 || c.debut >= x.fin - 5)) l.push(c);
  const h = l[0]?.score || 1; return l.map((c) => ({ ...c, force: Math.round((c.score / h) * 100) }));
}

/* ---------- Diagnostic des 3 premières secondes ---------- */
export async function diagnostic(m, p) {
  const segs = p.segments, D = dureeSegments(segs), r = [], add = (id, note, titre, detail, action) => r.push({ id, note, titre, detail, action });
  if (m.audio) {
    const z = await zonesParlees(m, p.debut, p.fin, { marge: 0 }), s0 = segs[0][0], prem = z.find(([, b]) => b > s0), att = prem ? Math.max(0, prem[0] - s0) : D;
    add('voix', att < 0.35 ? 2 : att < 0.9 ? 1 : 0, `Le son démarre à ${att.toFixed(1).replace('.', ',')} s`, att < 0.35 ? 'Tu entres directement dans le sujet.' : 'Chaque dixième de blanc au début donne le temps de swiper.', att >= 0.35 && prem ? { type: 'debut', t: Math.max(0, prem[0] - 0.08), nom: 'Couper le blanc' } : null);
    const parle = z.reduce((n, [a, b]) => n + segs.reduce((k, [c, d]) => k + Math.max(0, Math.min(b, d) - Math.max(a, c)), 0), 0), vide = 1 - parle / D;
    add('rythme', vide < 0.15 ? 2 : vide < 0.3 ? 1 : 0, `${Math.round(Math.max(0, vide) * 100)} % de silence`, vide < 0.15 ? 'Le rythme est serré.' : 'Les blancs font décrocher. La coupe automatique les enlève.', vide >= 0.15 && !p.sansSilence ? { type: 'silence', nom: 'Couper les silences' } : null);
  } else add('voix', 0, 'Aucun son', 'Un Short muet retient rarement : ajoute une voix ou une musique.');
  const sink = new CanvasSink(m.video, { width: 32, height: 32, fit: 'fill', poolSize: 2 }); let prec = null, mouv = 0, chg = 0, lum = 0, n = 0;
  const ts = []; for (let t = 0; t < Math.min(3, D); t += 0.25) ts.push(Math.max(m.debut, versSource(segs, t)));
  for await (const c of sink.canvasesAtTimestamps(ts)) {
    if (!c) continue; const d = c.canvas.getContext('2d').getImageData(0, 0, 32, 32).data, g = new Float32Array(1024);
    for (let i = 0; i < 1024; i++) g[i] = d[i * 4] * 0.3 + d[i * 4 + 1] * 0.59 + d[i * 4 + 2] * 0.11;
    lum += g.reduce((a, b) => a + b, 0) / 1024; n++;
    if (prec) { let s = 0; for (let i = 0; i < 1024; i++) s += Math.abs(g[i] - prec[i]); s /= 1024; mouv += s; if (s > 18) chg++; } prec = g;
  }
  mouv /= Math.max(1, n - 1); lum /= Math.max(1, n);
  add('image', chg || mouv > 6 ? 2 : mouv > 2 ? 1 : 0, chg ? 'L’image change dès le début' : mouv > 6 ? 'L’image bouge bien' : 'L’image est presque fixe', mouv > 6 || chg ? 'Le regard est accroché.' : 'Ajoute un gros plan, un objet en main ou un changement de cadre dans les 3 premières secondes.');
  if (lum < 55) add('lumiere', 0, 'L’image est sombre', 'Sur un téléphone en plein jour, on ne verra pas grand-chose. Éclaire le sujet de face.');
  add('texte', p.texte.trim() ? 2 : 0, p.texte.trim() ? 'Le sujet est écrit à l’écran' : 'Pas de texte d’accroche', p.texte.trim() ? 'On comprend le sujet même sans le son.' : 'Écris le sujet en 3 à 7 mots pour ceux qui regardent sans le son.', p.texte.trim() ? null : { type: 'texte', nom: 'Écrire l’accroche' });
  add('sous', p.sous.length && p.sousActifs ? 2 : 0, p.sous.length && p.sousActifs ? 'Sous-titres présents' : 'Pas de sous-titres', p.sous.length ? 'Le Short se suit sans le son.' : 'Beaucoup de gens regardent sans le son.', p.sous.length ? null : { type: 'sous', nom: 'Ajouter des sous-titres' });
  add('duree', D <= 60 ? 2 : D <= 180 ? 1 : 0, `Durée : ${Math.round(D)} s`, D <= 60 ? 'Format facile à regarder jusqu’au bout.' : D <= 180 ? 'Au-delà de 60 s, chaque seconde doit se mériter.' : 'YouTube limite les Shorts à 3 minutes.');
  const max = r.length * 2; return { points: r, note: Math.round((r.reduce((a, x) => a + x.note, 0) / max) * 100) };
}

/* ---------- Export MP4 ---------- */
async function mixer(m, p, musique) {
  const SR = 48000, D = dureeSegments(p.segments), ctx = new OfflineAudioContext(2, Math.ceil(D * SR), SR);
  let sortie = ctx.destination;
  if (m.audio && p.voix > 0) {
    const g = ctx.createGain(); g.gain.value = p.voix;
    if (p.boost) { const c = ctx.createDynamicsCompressor(); c.threshold.value = -26; c.ratio.value = 3.5; c.attack.value = 0.004; c.release.value = 0.18; g.connect(c).connect(sortie); } else g.connect(sortie);
    const sink = new AudioBufferSink(m.audio); let t = 0;
    for (const [a, b] of p.segments) {
      let buf = null; // un seul tampon par segment : pas de clic aux jonctions
      for await (const { buffer, timestamp } of sink.buffers(a, b)) {
        buf ??= ctx.createBuffer(Math.min(2, buffer.numberOfChannels), Math.ceil((b - a) * buffer.sampleRate) + 1, buffer.sampleRate);
        const o = Math.round((timestamp - a) * buffer.sampleRate);
        for (let c = 0; c < buf.numberOfChannels; c++) { const s = buffer.getChannelData(c), d = o < 0 ? s.subarray(-o) : s, pos = Math.max(0, o); if (pos < buf.length) buf.getChannelData(c).set(d.subarray(0, buf.length - pos), pos); }
      }
      if (buf) {
        const n = ctx.createBufferSource(), f = ctx.createGain(), d = b - a, r = Math.min(0.008, d / 4); n.buffer = buf; n.connect(f).connect(g);
        f.gain.setValueAtTime(0, t); f.gain.linearRampToValueAtTime(1, t + r); f.gain.setValueAtTime(1, t + d - r); f.gain.linearRampToValueAtTime(0, t + d); n.start(t, 0, d);
      }
      t += b - a;
    }
  }
  if (musique && p.musique > 0) {
    const n = ctx.createBufferSource(), g = ctx.createGain(); n.buffer = musique; n.loop = true;
    g.gain.setValueAtTime(p.musique, 0); if (D > 2) { g.gain.setValueAtTime(p.musique, D - 1); g.gain.linearRampToValueAtTime(0, D); }
    n.connect(g).connect(sortie); n.start(0);
  }
  const b = await ctx.startRendering(); let pic = 0;
  for (let c = 0; c < 2; c++) for (const v of b.getChannelData(c)) if (Math.abs(v) > pic) pic = Math.abs(v);
  if (pic > 0.97) for (let c = 0; c < 2; c++) { const d = b.getChannelData(c); for (let i = 0; i < d.length; i++) d[i] *= 0.97 / pic; }
  return b;
}
let aacPret;
export async function exporter({ media: m, projet: p, musique, ecrire, progres, signal }) {
  const D = dureeSegments(p.segments), H = p.hauteur, W = Math.round((H * 9) / 16 / 2) * 2, fps = p.fps;
  if (D < 0.2) throw new Error('La sélection est trop courte.');
  if (D > 180.5) throw new Error('Un Short dure 3 minutes maximum. Raccourcis la sélection.');
  await chargerPolices();
  const debit = new Quality({ bitrate: Math.round((W * H * fps * 0.16) / 1e5) * 1e5 }); let codec;
  for (const c of ['avc', 'hevc', 'vp9', 'av1']) if (await canEncodeVideo(c, { width: W, height: H, quality: debit }).catch(() => false)) { codec = c; break; }
  if (!codec) throw new Error('Cet appareil ne sait pas encoder la vidéo. Mets à jour « Android System WebView » ou essaie en 720p.');
  const avecSon = (m.audio && p.voix > 0) || (musique && p.musique > 0);
  if (avecSon && !(await canEncodeAudio('aac', { numberOfChannels: 2, sampleRate: 48000 }).catch(() => false)) && !aacPret) { registerAacEncoder(); aacPret = true; }
  const flux = new WritableStream({ write: (c) => ecrire(c.data, c.position) });
  const output = new Output({ format: new Mp4OutputFormat({ fastStart: false }), target: new StreamTarget(flux, { chunked: true, chunkSize: 4 << 20 }) });
  const canvas = document.createElement('canvas'); canvas.width = W; canvas.height = H; const ctx = canvas.getContext('2d', { alpha: false });
  const sv = new CanvasSource(canvas, { codec, quality: debit, keyFrameInterval: 2 }); output.addVideoTrack(sv, { frameRate: fps });
  let sa; if (avecSon) { sa = new AudioBufferSource({ codec: 'aac', quality: new Quality({ bitrate: 192000 }) }); output.addAudioTrack(sa); }
  const stop = () => { if (signal?.aborted) throw new DOMException('Export annulé', 'AbortError'); };
  try {
    progres?.(0, 'Préparation du son'); const mix = avecSon ? await mixer(m, p, musique) : null; stop();
    await output.start();
    const N = Math.max(1, Math.round(D * fps)), iw = await m.video.getDisplayWidth(), ih = await m.video.getDisplayHeight();
    // On ne décode jamais plus grand que nécessaire
    const e = Math.min(1, Math.max(W / iw, H / ih) * Math.max(1, p.zoom)), dw = Math.max(2, Math.round((iw * e) / 2) * 2), dh = Math.max(2, Math.round((ih * e) / 2) * 2);
    const sink = new CanvasSink(m.video, { width: dw, height: dh, fit: 'fill', poolSize: 3 });
    const temps = Array.from({ length: N }, (_, i) => versSource(p.segments, i / fps)); let i = 0, dernier = null, ia = 0; const PAS = 48000;
    for await (const c of sink.canvasesAtTimestamps(temps.map((t) => Math.max(m.debut, t)))) {
      stop(); if (c) dernier = c;
      dessiner(ctx, W, H, dernier?.canvas, dw, dh, p, i / fps, temps[i], D);
      await sv.add(i / fps, 1 / fps); i++;
      if (mix && i % fps === 0 && ia < mix.length) { const n = Math.min(PAS, mix.length - ia); await sa.add(tranche(mix, ia, n)); ia += n; } // son entrelacé
      if (i % 5 === 0) progres?.(i / N, 'Création de la vidéo');
    }
    while (mix && ia < mix.length) { const n = Math.min(PAS, mix.length - ia); await sa.add(tranche(mix, ia, n)); ia += n; }
    sv.close(); sa?.close(); await output.finalize(); progres?.(1, 'Terminé');
    return { codec, W, H, duree: D };
  } catch (e) { await output.cancel().catch(() => {}); throw e; }
}
function tranche(b, a, n) { const r = new AudioBuffer({ length: n, numberOfChannels: 2, sampleRate: b.sampleRate }); for (let c = 0; c < 2; c++) r.copyToChannel(b.getChannelData(c).subarray(a, a + n), c); return r; }
export async function lireMusique(fichier) { const c = new OfflineAudioContext(2, 48000, 48000); try { return await c.decodeAudioData(await fichier.arrayBuffer()); } catch { throw new Error('Musique illisible. Essaie un fichier MP3, M4A ou WAV.'); } }
