import * as C from './core.js'; import * as ort from 'onnxruntime-web/wasm';
let ref, hum, hb, base, seal; const pret = (async () => {
  const [a, b] = await Promise.all([fetch('donnees/reference.bin').then((r) => r.arrayBuffer()), fetch('donnees/signatures.json').then((r) => r.json())]), t = 2 * C.NK, n = a.byteLength / t / 2, L = Array.from({ length: 2 * n }, (_, i) => C.ouvrir(new Int8Array(a, i * t, t))); hum = L.slice(0, n); hb = L.slice(n); ref = C.stats(hum); base = b;
})();
const reduire = (g, d) => { const T = 48, h = Float32Array.from({ length: T * 2 + 1 }, (_, i) => { const x = i - T; return (x ? Math.sin((Math.PI * x) / 3.15) / (Math.PI * x) : 1 / 3.15) * (0.5 + 0.5 * Math.cos((Math.PI * x) / (T + 1))); }), o = new Float32Array(Math.floor(g.length / 3)); for (let i = 0; i < o.length; i++) { let s = 0; const c = i * 3; for (let j = Math.max(-T, -c); j <= T && c + j < g.length; j++) s += h[j + T] * (g[c + j] + d[c + j]) * 0.5; o[i] = s; } return o; };
const ACT = {
  async analyser({ g, d, sigs }, dire) {
    const a = C.analyser(g, d, (p) => dire(p * 0.9), 1400), S = { ...base, ...sigs }, v = {}; for (const k in S) v[k] = C.verdict(a, S[k]); const mo = C.motif(a); if (mo) v.motif = mo; dire(0.97);
    const tr = C.traces(a, ref); for (const t of tr) t.humains = hum.filter((r) => r[t.i] > t.db * 0.6).length / hum.length;
    const m = new Float32Array(2 * C.NK); for (let i = 0; i < m.length; i++) m[i] = ref.m[i] + 2 * Math.sqrt(ref.v[i]);
    return { v, traces: tr, peigne: C.peigne(a.r), r: C.serrer(a.r), b: a.blocs.map((b) => [b.t0, b.t1, b.r && C.serrer(b.r)]), img: a.img, IW: a.IW, IH: a.IH, duree: a.duree, coupe: a.coupe, stereo: a.stereo, humain: m };
  },
  async seal({ g, d }, dire) {
    seal ??= (async () => { ort.env.wasm.wasmPaths = new URL('ort/', self.location.href).href; ort.env.wasm.numThreads = self.crossOriginIsolated ? Math.max(1, Math.min(6, navigator.hardwareConcurrency - 1)) : 1; return ort.InferenceSession.create(new URL('donnees/audioseal.onnx', self.location.href).href, { executionProviders: ['wasm'] }); })();
    const s = await seal, x = reduire(g, d), P = 160000, o = []; for (let i = 0; i < x.length; i += P) { const L = Math.min(P, x.length - i); if (L < 32000 && o.length) break; const c = new Float32Array(P); c.set(x.subarray(i, i + L)); let e = 0; for (let j = 0; j < L; j++) e += c[j] * c[j]; if (e / L < 1e-7) { o.push(null); continue; } const y = (await s.run({ x: new ort.Tensor('float32', c, [1, 1, P]) })).p.data; let n = 0; for (let j = 0; j < L; j++) if (y[j] > 0.5) n++; o.push(n / L); dire(Math.min(1, (i + P) / x.length)); } return o;
  },
  async apprendre({ L }) { const l = L.map(C.ouvrir), g = C.calibrer(C.apprendre(l, ref), l, hum, hb), moy = C.stats(l).m, p = C.peigne(moy.map((v, i) => v - ref.m[i])), autres = Object.fromEntries(Object.entries(base).map(([k, s]) => [k, l.filter((r) => C.mesure(r, s).z > s.fort).length / l.length])); return { sig: g, validation: C.valider(l, ref, hum), peigne: p, autres }; },
  async juger({ r, b, sigs }) { const a = { r: C.ouvrir(r), blocs: b.map(([t0, t1, x]) => ({ t0, t1, r: x && C.ouvrir(x) })) }; return Object.fromEntries(Object.entries(sigs).map(([k, s]) => [k, C.verdict(a, s)])); },
  async base() { return base; },
};
self.onmessage = async ({ data: { id, f, x } }) => { try { await pret; const v = await ACT[f](x, (p) => self.postMessage({ id, p })); self.postMessage({ id, v }); } catch (e) { self.postMessage({ id, e: e.message || String(e) }); } };
