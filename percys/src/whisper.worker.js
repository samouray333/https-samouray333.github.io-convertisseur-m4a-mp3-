// Transcription locale (Whisper). Le modèle est téléchargé une seule fois, puis tout reste sur l'appareil.
import { pipeline, env } from '@huggingface/transformers';
env.allowLocalModels = false; env.useBrowserCache = true;
let tuyau, charge;
self.onmessage = async ({ data }) => {
  try {
    env.backends.onnx.wasm.wasmPaths = { mjs: data.base + 'ort/ort-wasm-simd-threaded.asyncify.mjs', wasm: data.base + 'ort/ort-wasm-simd-threaded.asyncify.wasm' };
    env.backends.onnx.wasm.numThreads = self.crossOriginIsolated ? Math.min(6, Math.max(1, (navigator.hardwareConcurrency || 4) - 1)) : 1;
    if (charge !== data.modele) {
      if (tuyau) await tuyau.dispose(); const f = {};
      tuyau = await pipeline('automatic-speech-recognition', data.modele, { device: 'wasm', dtype: 'q8', progress_callback: (p) => { if (p.status === 'progress' && p.total) { f[p.file] = [p.loaded, p.total]; const v = Object.values(f); self.postMessage({ t: 'charge', octets: v.reduce((a, x) => a + x[0], 0), total: v.reduce((a, x) => a + x[1], 0) }); } } });
      charge = data.modele;
    }
    // Découpe aux silences : zones de 28 s maximum, préparées par l'appelant
    const mots = [];
    for (let i = 0; i < data.zones.length; i++) {
      const { pcm, debut } = data.zones[i]; self.postMessage({ t: 'texte', p: i / data.zones.length });
      const r = await tuyau(pcm, { language: data.langue, task: 'transcribe', return_timestamps: 'word' }), fin = debut + pcm.length / 16000;
      for (const c of r.chunks) { const t = c.text.trim(); if (!t || /^[[(♪]/.test(t)) continue; const av = mots.at(-1); if (av && i === av.z && (/^['’-]/.test(t) || (/['’-]$/.test(av.t) && !/^\s/.test(c.text)) || /^[.,!?…:;»]+$/.test(t))) { av.t += t; av.e = Math.min(fin, debut + (c.timestamp[1] ?? av.e - debut)); continue; } const s = Math.min(fin, debut + (c.timestamp[0] ?? 0)), e = Math.min(fin, debut + (c.timestamp[1] ?? pcm.length / 16000)); mots.push({ t, s, e: Math.max(e, s + 0.05), z: i }); }
    }
    self.postMessage({ t: 'fini', mots });
  } catch (e) { self.postMessage({ t: 'erreur', m: String(e?.message || e) }); }
};
