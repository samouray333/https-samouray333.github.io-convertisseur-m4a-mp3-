import { build } from 'esbuild'; import fs from 'node:fs'; import path from 'node:path';
process.chdir(path.resolve(import.meta.dirname, '..')); fs.rmSync('www', { recursive: true, force: true }); for (const d of ['www/polices', 'www/ort', 'www/donnees']) fs.mkdirSync(d, { recursive: true });
const v = JSON.parse(fs.readFileSync('package.json')).version, o = { bundle: true, format: 'esm', minify: true, target: 'chrome130', legalComments: 'none', define: { __VERSION__: JSON.stringify(v) } };
await Promise.all(['app', 'moteur.worker'].map((n) => build({ ...o, entryPoints: [`src/${n}.js`], outfile: `www/${n}.js` })));
for (const f of ['index.html', 'style.css']) fs.copyFileSync('src/' + f, 'www/' + f); fs.copyFileSync('icones/icone.png', 'www/icone.png'); fs.cpSync('donnees', 'www/donnees', { recursive: true });
for (const [a, b] of [['archivo', 'archivo'], ['jetbrains-mono', 'mono']]) { const d = `node_modules/@fontsource-variable/${a}/files/`; fs.copyFileSync(d + `${a}-latin-wght-normal.woff2`, `www/polices/${b}.woff2`); }
for (const f of ['mjs', 'wasm']) fs.copyFileSync(`node_modules/onnxruntime-web/dist/ort-wasm-simd-threaded.${f}`, `www/ort/ort-wasm-simd-threaded.${f}`);
console.log('www/ prêt', v);
