// Construit www/ (code partagé Windows et Android)
import { build } from 'esbuild'; import fs from 'node:fs'; import path from 'node:path';
const r = path.resolve(import.meta.dirname, '..'), w = path.join(r, 'www'), n = path.join(r, 'node_modules'); process.chdir(r);
fs.rmSync(w, { recursive: true, force: true }); fs.mkdirSync(w + '/polices', { recursive: true }); fs.mkdirSync(w + '/ort');
const v = JSON.parse(fs.readFileSync('package.json')).version, o = { bundle: true, format: 'esm', minify: true, target: 'chrome110', platform: 'browser', legalComments: 'none', logLevel: 'warning' };
await Promise.all([build({ ...o, entryPoints: ['src/app.js'], outfile: w + '/app.js' }), build({ ...o, entryPoints: ['src/whisper.worker.js'], outfile: w + '/whisper.js' })]);
fs.writeFileSync(w + '/app.js', fs.readFileSync(w + '/app.js', 'utf8').replaceAll('__VERSION__', v));
for (const f of ['index.html', 'style.css']) fs.copyFileSync('src/' + f, w + '/' + f);
fs.copyFileSync('icones/icone-512.png', w + '/icone.png');
for (const [a, b] of [['@fontsource-variable/bricolage-grotesque/files/bricolage-grotesque-latin-wght-normal', 'bricolage'], ['@fontsource-variable/instrument-sans/files/instrument-sans-latin-wght-normal', 'instrument'], ['@fontsource/montserrat/files/montserrat-latin-900-normal', 'montserrat'], ['@fontsource/anton/files/anton-latin-400-normal', 'anton'], ['@fontsource/bangers/files/bangers-latin-400-normal', 'bangers'], ['@fontsource/luckiest-guy/files/luckiest-guy-latin-400-normal', 'luckiest']]) fs.copyFileSync(`${n}/${a}.woff2`, `${w}/polices/${b}.woff2`);
for (const f of ['mjs', 'wasm']) fs.copyFileSync(`${n}/onnxruntime-web/dist/ort-wasm-simd-threaded.asyncify.${f}`, `${w}/ort/ort-wasm-simd-threaded.asyncify.${f}`);
console.log('www/ prêt, version', v);
