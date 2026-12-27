import { nouvelleVideo } from './core.js';
let db; export const S = {}; const ecoute = new Set();
export const defaut = () => ({ version: 1, reglages: { nom: '', niche: '', shorts: 3, longs: 1, heure: '18:00', theme: 'auto', cle: '', clientId: '', clientSecret: '', envoiDirect: false, rappels: true, signature: '', modele: 'onnx-community/whisper-base_timestamped' }, chaine: null, releves: [], progres: { heures: null, vuesShorts: null }, videos: [], veille: [], miniatures: [], derniereSauvegarde: 0 });
const ouvrir = () => new Promise((ok, ko) => { const r = indexedDB.open('percys', 1); r.onupgradeneeded = () => r.result.createObjectStore('kv'); r.onsuccess = () => ok(r.result); r.onerror = () => ko(r.error); });
const tx = (mode, f) => new Promise((ok, ko) => { const t = db.transaction('kv', mode), r = f(t.objectStore('kv')); t.oncomplete = () => ok(r?.result); t.onerror = () => ko(t.error); });
export const lire = (k) => tx('readonly', (s) => s.get(k)); export const ecrire = (k, v) => tx('readwrite', (s) => s.put(v, k)); export const effacer = (k) => tx('readwrite', (s) => s.delete(k));
export function charger_(x) { const d = defaut(), o = x && typeof x === 'object' ? x : {}; const l = (k) => (Array.isArray(o[k]) ? o[k] : []); Object.assign(S, d, o, { reglages: { ...d.reglages, ...o.reglages }, progres: { ...d.progres, ...o.progres }, videos: l('videos').map((v) => ({ ...nouvelleVideo(), ...v })), veille: l('veille'), miniatures: l('miniatures'), releves: l('releves') }); }
export async function demarrer() { db = await ouvrir(); charger_(await lire('etat')); navigator.storage?.persist?.(); }
let min; export function sauver() { clearTimeout(min); min = setTimeout(vider, 250); ecoute.forEach((f) => f()); }
export const vider = () => { clearTimeout(min); return ecrire('etat', JSON.parse(JSON.stringify(S))); };
export const surSauver = (f) => ecoute.add(f);
document.addEventListener('visibilitychange', () => { if (document.hidden && db) vider(); });
