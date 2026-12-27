// node tools/relever.mjs <dossier audio> <sortie.bin> <début> <nombre> : relève les reliefs (30 s) d'un dossier, pour fabriquer ou tester les références
import { Worker, isMainThread, workerData, parentPort } from 'node:worker_threads'; import { spawnSync } from 'node:child_process'; import fs from 'node:fs'; import { analyser, serrer, NK } from '../src/core.js';
if (isMainThread) {
  const [d, s, a, n, ss] = process.argv.slice(2), F = fs.readdirSync(d).sort().slice(+a, +a + +n).map((f) => d + '/' + f), T = +(process.env.FILS || 4), R = [];
  await Promise.all(Array.from({ length: T }, (_, q) => new Promise((ok, ko) => { const w = new Worker(new URL(import.meta.url), { workerData: { F: F.filter((_, i) => i % T === q), ss: +(ss ?? 20) } }); w.on('message', (m) => R.push(m)); w.on('error', ko); w.on('exit', ok); })));
  R.sort((x, y) => (x.f < y.f ? -1 : 1)); fs.writeFileSync(s, Buffer.concat(R.flatMap((r) => [Buffer.from(r.r.buffer), Buffer.from(r.b.buffer)]))); console.log(d, R.length, 'titres', s);
} else for (const f of workerData.F) {
  const o = (ss) => spawnSync('ffmpeg', ['-v', 'error', '-ss', ss, '-t', 30, '-i', f, '-ac', '2', '-ar', '48000', '-f', 'f32le', '-'], { maxBuffer: 1e9 }).stdout; let b = o(workerData.ss); if (b.length < 48000 * 8 * 20) b = o(0);
  const x = new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + (b.length & ~7))), g = x.filter((_, i) => i % 2 === 0), d = x.filter((_, i) => i % 2);
  try { const a = analyser(g, d), k = a.blocs.find((c) => c.r); parentPort.postMessage({ f, r: serrer(a.r), b: serrer(k.r) }); } catch (e) { console.log(f, e.message); }
}
