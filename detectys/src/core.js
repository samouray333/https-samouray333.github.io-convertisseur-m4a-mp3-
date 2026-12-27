// Moteur de Detectys : aucune dépendance, identique dans l'appli, les tests et la fabrication des références.
export const SR = 48000, N = 16384, B = N / 2 + 1, HZ = SR / N;
export const K0 = Math.ceil(1000 / HZ), K1 = Math.floor(15900 / HZ), NK = K1 - K0 + 1; // zone fiable : en dessous la musique domine, au-dessus le MP3 coupe
const PLANCHER = -6.4, DUREE_BLOC = 10;
const W = Float64Array.from({ length: N }, (_, i) => 0.5 - 0.5 * Math.cos((2 * Math.PI * i) / (N - 1)));
const BITS = Math.log2(N), REV = Uint16Array.from({ length: N }, (_, i) => { let r = 0; for (let b = 0; b < BITS; b++) r |= ((i >> b) & 1) << (BITS - 1 - b); return r; });
const CO = Float64Array.from({ length: N / 2 }, (_, i) => Math.cos((2 * Math.PI * i) / N)), SI = Float64Array.from({ length: N / 2 }, (_, i) => -Math.sin((2 * Math.PI * i) / N));
export function fft(re, im) {
  for (let i = 0; i < N; i++) { const j = REV[i]; if (j > i) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (let s = 2; s <= N; s <<= 1) { const h = s >> 1, p = N / s; for (let i = 0; i < N; i += s) for (let j = i, k = 0; j < i + h; j++, k += p) { const c = CO[k], d = SI[k], l = j + h, a = re[l] * c - im[l] * d, b = re[l] * d + im[l] * c; re[l] = re[j] - a; im[l] = im[j] - b; re[j] += a; im[j] += b; } }
}
// Médiane glissante (41 points) par insertion
export function mediane(x, n = 41) {
  const h = n >> 1, o = new Float32Array(x.length), f = new Float64Array(n), g = (i) => x[i < 0 ? Math.min(-i - 1, x.length - 1) : i >= x.length ? Math.max(2 * x.length - i - 1, 0) : i];
  for (let i = -h; i <= h; i++) f[i + h] = g(i); f.sort();
  for (let i = 0; i < x.length; i++) { o[i] = f[h]; const a = g(i - h), b = g(i + h + 1); let j = 0; while (f[j] !== a) j++; while (j < n - 1 && f[j + 1] < b) { f[j] = f[j + 1]; j++; } while (j > 0 && f[j - 1] > b) { f[j] = f[j - 1]; j--; } f[j] = b; }
  return o;
}
// Relief : ce qui dépasse du voisinage, en dB, mesuré instant par instant puis moyenné (un son fort et bref ne peut pas tout fausser). Voies : milieu (0) et côtés stéréo (1).
const BORD = 24, LZ = NK + 2 * BORD, D0 = K0 - BORD;
const cumul = () => ({ s: new Float32Array(2 * NK), n: new Uint32Array(2 * NK) });
const verser = (c, L, v) => { const m = mediane(L); for (let k = 0; k < NK; k++) { const q = m[k + BORD]; if (q < PLANCHER) continue; const x = L[k + BORD] - q, y = x < -0.4 ? -8 : x > 0.4 ? 8 : x * 20; for (const d of c) { d.s[v + k] += y; d.n[v + k]++; } } };
const finir = (c, t) => { const o = new Float32Array(2 * NK); for (let i = 0; i < o.length; i++) o[i] = c.n[i] < t * 0.2 || !c.n[i] ? NaN : Math.max(-3, Math.min(6, c.s[i] / c.n[i])); return o; };
export function analyser(g, d, suivi = () => {}, image = 0) {
  const pas = N / 2, nt = Math.floor((g.length - N) / pas) + 1; if (nt < 8 || g.length < SR * 9) throw new Error('Son trop court : il faut au moins 10 secondes.');
  const re = new Float64Array(N), im = new Float64Array(N), tot = cumul(), moy = new Float32Array(B), LL = [new Float32Array(LZ), new Float32Array(LZ)], blocs = [], parBloc = Math.round((DUREE_BLOC * SR) / pas); let util = 0, bl = null, bn = 0;
  const IW = image ? Math.min(image, nt) : 0, IH = 400, img = image ? new Float32Array(IW * IH).fill(-140) : null;
  const clore = (t) => { if (bl) blocs.push({ t0: ((t - bl.nt) * pas) / SR, t1: (t * pas + N / 2) / SR, r: bn >= parBloc / 3 ? finir(bl.c, bn) : null }); };
  for (let t = 0; t < nt; t++) {
    if (t % parBloc === 0 && (nt - t >= parBloc / 2 || !bl)) { clore(t); bl = { c: cumul(), nt: 0 }; bn = 0; }
    bl.nt++; let e = 0; const o = t * pas;
    for (let i = 0; i < N; i++) { const a = g[o + i], b = d[o + i], m = (a + b) / 2; re[i] = m * W[i]; im[i] = ((a - b) / 2) * W[i]; e += m * m; }
    if (e / N > 1e-7) {
      util++; bn++; fft(re, im); const x = img ? Math.floor((t * IW) / nt) : 0;
      for (let k = 0; k < B; k++) { const j = (N - k) % N, ar = (re[k] + re[j]) / 2, ai = (im[k] - im[j]) / 2, br = (im[k] + im[j]) / 2, bi = (re[j] - re[k]) / 2, m = Math.log10(Math.sqrt(ar * ar + ai * ai) + 1e-7), c = Math.log10(Math.sqrt(br * br + bi * bi) + 1e-7); moy[k] += m; if (k >= D0 && k < D0 + LZ) { LL[0][k - D0] = m; LL[1][k - D0] = c; } if (img) { const y = Math.min(IH - 1, Math.floor((k * IH) / (B - 1))), p = y * IW + x, v = 20 * m - 60; if (v > img[p]) img[p] = v; } }
      for (let c = 0; c < 2; c++) verser([tot, bl.c], LL[c], c * NK);
    }
    if (t % 16 === 0) suivi(t / nt);
  }
  clore(nt); if (util < 8) throw new Error('Ce fichier est presque silencieux.');
  const r = finir(tot, util); let coupe = B - 1; { const m = mediane(moy.map((v) => v / util)); while (coupe > 10 && m[coupe] < -4.2) coupe--; }
  return { r, blocs, img, IW, IH, duree: g.length / SR, coupe: coupe * HZ, stereo: !Number.isNaN(r[NK + (NK >> 2)]) };
}
export const freq = (i) => ((i % NK) + K0) * HZ, voie = (i) => (i < NK ? 0 : 1);
export const stats = (L) => { const n = 2 * NK, m = new Float32Array(n), v = new Float32Array(n); for (let i = 0; i < n; i++) { let s = 0, q = 0, c = 0; for (const r of L) if (!Number.isNaN(r[i])) { s += r[i]; q += r[i] * r[i]; c++; } if (c) { m[i] = s / c; v[i] = Math.max(0, q / c - m[i] * m[i]); } } return { m, v, n: L.length }; };
// Signature : jusqu'à 300 fréquences qui dépassent régulièrement dans un groupe par rapport à la référence humaine
export function apprendre(L, ref, K = 300) {
  const a = stats(L), t = new Float32Array(2 * NK); for (let i = 0; i < t.length; i++) t[i] = (a.m[i] - ref.m[i]) / Math.sqrt(a.v[i] / a.n + ref.v[i] / ref.n + 0.05 / a.n + 1e-3);
  const o = [], bloque = new Uint8Array(t.length); for (const i of Array.from(t.keys()).sort((x, y) => t[y] - t[x])) { if (t[i] < 3 && o.length >= 40) break; if (bloque[i]) continue; o.push(i); for (let j = Math.max(0, i - 2); j <= Math.min(t.length - 1, i + 2); j++) if (voie(j) === voie(i)) bloque[j] = 1; if (o.length === K) break; }
  return { i: o, m: o.map((i) => ref.m[i]), s: o.map((i) => Math.sqrt(ref.v[i]) + 0.2), w: o.map((i) => Math.max(0.05, Math.min(3, (a.m[i] - ref.m[i]) / (Math.sqrt(ref.v[i]) + 0.2)))), gain: o.map((i) => a.m[i] - ref.m[i]), part: o.map((i) => L.filter((r) => r[i] > 1).length / L.length) };
}
export function score(r, g, f = 1) { let s = 0, n = 0, p = 0; for (let q = 0; q < g.i.length; q++) { const i = g.i[q]; let v; if (f === 1) v = r[i]; else { const c = voie(i) * NK, k = ((i % NK) + K0) * f - K0, a = Math.floor(k); if (a < 0 || a + 1 >= NK) continue; v = r[c + a] + (r[c + a + 1] - r[c + a]) * (k - a); } if (Number.isNaN(v)) continue; const z = (v - g.m[q]) / g.s[q]; const w = g.w[q]; s += w * (z < -3 ? -3 : z > 3 ? 3 : z); p += w * w; n++; } return n < 15 ? NaN : s / Math.sqrt(p); }
export const VITESSES = (() => { const o = []; for (let f = 0.9; f <= 1.1; f += 0.0002) if (Math.abs(f - 1) > 0.0009) o.push(f); return o; })();
// Mesure rapportée au bruit de fond du titre lui-même : les mêmes fréquences, décalées, donnent ce que le hasard produirait
const FOND = VITESSES.filter((_, i) => i % 5 === 0);
export function mesure(r, g) { const s1 = score(r, g); if (Number.isNaN(s1)) return { z: NaN, m: 0, e: 1 }; const a = Float64Array.from(FOND, (f) => score(r, g, f)).sort(), q = (p) => a[Math.floor(p * (a.length - 1))], m = q(0.5), e = Math.max(0.5, q(0.84) - m); return { z: (s1 - m) / e, m, e }; }
export function scoreVitesse(r, g, { m, e } = mesure(r, g)) { let b = -99, w = 1; for (const f of VITESSES) { const s = score(r, g, f); if (s > b) { b = s; w = f; } } return { s: (b - m) / e, f: w }; }
export const quantile = (a, q) => { const s = [...a].filter((x) => !Number.isNaN(x)).sort((x, y) => x - y); return s[Math.min(s.length - 1, Math.floor(q * s.length))]; };
// Seuils mesurés sur les morceaux humains : fort = au-delà de tous (avec marge), faible = 1 % des humains
export function calibrer(g, L, hum, humBlocs) { const M = hum.map((r) => mesure(r, g)), H = M.map((x) => x.z), V = hum.map((r, i) => scoreVitesse(r, g, M[i]).s), X = humBlocs.map((r) => mesure(r, g).z), T = L.map((r) => mesure(r, g).z), marge = (a) => Math.max(...a.filter((x) => !Number.isNaN(x))) * 1.05; return { ...g, faible: quantile(H, 0.99), fort: marge(H), vfort: marge(V), bloc: quantile(X, 0.99), typique: quantile(T, 0.5), n: L.length }; }
export function verdict(a, g) {
  const M = mesure(a.r, g); let s = M.z, niveau = Number.isNaN(s) ? 'illisible' : s > g.fort ? 'nette' : s > g.faible ? 'faible' : 'absente', vitesse = 1; if (niveau === 'absente' || niveau === 'faible') { const v = scoreVitesse(a.r, g, M); if (v.s > g.vfort) { niveau = 'nette'; vitesse = v.f; s = v.s; } }
  const temps = a.blocs.map((b) => { let x = NaN; if (b.r) { const m = mesure(b.r, g); x = vitesse === 1 ? m.z : (score(b.r, g, vitesse) - m.m) / m.e; } return { t0: b.t0, t1: b.t1, s: x, oui: x > g.bloc }; }), lus = temps.filter((t) => !Number.isNaN(t.s)).length;
  return { s, niveau, vitesse, temps, part: lus ? temps.filter((t) => t.oui).length / lus : 0, force: Math.max(0, Math.min(1, s / g.typique)) };
}
// Traces de ce titre rares chez les humains, stables dans le temps
export function traces(a, ref, max = 40) {
  const z = new Float32Array(2 * NK); for (let i = 0; i < z.length; i++) z[i] = Number.isNaN(a.r[i]) ? -9 : (a.r[i] - ref.m[i]) / (Math.sqrt(ref.v[i]) + 0.2);
  const o = [], bl = a.blocs.filter((b) => b.r); for (const i of Array.from(z.keys()).sort((x, y) => z[y] - z[x])) { if (z[i] < 2.5 || o.length >= max) break; if (o.some((t) => voie(t.i) === voie(i) && Math.abs(t.i - i) < 5)) continue; o.push({ i, f: freq(i), cote: voie(i) === 1, db: a.r[i], z: z[i], tenue: bl.length ? bl.filter((b) => b.r[i] > 1).length / bl.length : 0 }); } return o;
}
// Peigne : pics à intervalle régulier
export function peigne(r) {
  let best = { pas: 0, z: 0 }; for (let c = 0; c < 2; c++) { const x = r.subarray(c * NK, (c + 1) * NK); let m = 0, v = 0, n = 0; for (const q of x) if (!Number.isNaN(q)) { m += q; v += q * q; n++; } if (n < NK / 2) continue; m /= n; const e = Math.sqrt(v / n - m * m);
    for (let p = 40; p <= 1200; p += p < 200 ? 0.25 : 1) { let s = 0, k = 0; for (let f = Math.ceil(1000 / p) * p; f < 15850; f += p) { const j = Math.round(f / HZ) - K0; if (j < 0 || j >= NK) continue; const q = x[j]; if (!Number.isNaN(q)) { s += Math.min(q, 3); k++; } } if (k < 12) continue; const z = ((s / k - m) / e) * Math.sqrt(k); if (z > best.z) best = { pas: p, z, cote: c === 1, n: k }; } } return best;
}
// Motif de machine : pics posés exactement sur une grille ronde (50, 93,75, 200 Hz...), sans connaître l'outil. Comparé aux mêmes grilles légèrement étirées.
export const GRILLES = [50, 75, 100, 150, 200, 300, 400, 93.75, 187.5, 375, 46.875, 86.1328, 172.2656, 344.5313, 43.0664, 62.5, 125, 250, 500], MOTIF = { faible: 9.5, fort: 15.9, bloc: 4 };
const ETIRE = (() => { const o = []; for (let f = 0.9; f < 1.1; f += 0.002) if (Math.abs(f - 1) > 0.004) o.push(f); return o; })();
const grille = (r, q) => { let s = 0, n = 0; for (let c = 0; c < 2; c++) for (let F = Math.ceil(2000 / q) * q; F < 15800; F += q) { const x = F / HZ - K0, a = Math.floor(x); if (a < 0 || a + 1 >= NK) continue; const u = r[c * NK + a], v = u + (r[c * NK + a + 1] - u) * (x - a); if (!Number.isNaN(v)) { s += Math.min(2.5, v); n++; } } return n < 20 ? 0 : s / Math.sqrt(n); };
export const mesureGrille = (r, p) => { const a = ETIRE.map((f) => grille(r, p * f)).sort((x, y) => x - y), m = a[a.length >> 1]; return (grille(r, p) - m) / Math.max(0.5, a[Math.floor(a.length * 0.84)] - m); };
export function motif(a) {
  let z = 0, pas = 0; for (const p of GRILLES) { const x = mesureGrille(a.r, p); if (x > z) { z = x; pas = p; } } if (z < MOTIF.faible) return null;
  const i = []; for (let c = 0; c < 2; c++) for (let F = Math.ceil(1000 / pas) * pas; F < 15850; F += pas) { const k = Math.round(F / HZ) - K0; if (k < 1 || k >= NK - 1) continue; const j = c * NK + k; if (Math.max(a.r[j - 1], a.r[j], a.r[j + 1]) > 0.6) i.push(j); } i.sort((x, y) => a.r[y] - a.r[x]);
  const temps = a.blocs.map((b) => { const s = b.r ? mesureGrille(b.r, pas) : NaN; return { t0: b.t0, t1: b.t1, s, oui: s > MOTIF.bloc }; }), lus = temps.filter((t) => !Number.isNaN(t.s)).length;
  return { s: z, pas, niveau: z > MOTIF.fort ? 'nette' : 'faible', vitesse: 1, temps, part: lus ? temps.filter((t) => t.oui).length / lus : 0, force: Math.min(1, z / 20), i };
}
// Validation croisée : chaque titre est jugé par une signature apprise sans lui
export function valider(L, ref, hum) { const tour = Math.min(L.length, 12), H = hum.filter((_, i) => i % 3 === 0); let ok = 0; for (let q = 0; q < tour; q++) { const g = apprendre(L.filter((_, i) => i % tour !== q), ref), th = quantile(H.map((r) => mesure(r, g).z), 0.99); const t = L.filter((_, i) => i % tour === q); ok += t.filter((r) => mesure(r, g).z > th).length; } return ok / L.length; }
export const MIN_TITRES = 5;
// Compression 8 bits des reliefs (pas de 0,04 dB)
export const serrer = (r) => Int8Array.from(r, (v) => (Number.isNaN(v) ? -128 : Math.round((v - 1.5) / 0.04))), ouvrir = (b) => Float32Array.from(b, (v) => (v === -128 ? NaN : v * 0.04 + 1.5));
