import * as C from './core.js'; import * as I from './idees.js'; import * as P from './platform.js'; import * as Y from './youtube.js';
import { S, demarrer, sauver, surSauver } from './store.js';
import { $, $$, esc, nb, ico, rendre, toast, dialogue, confirmer, vide } from './ui.js';
import { vueShorts } from './shorts.js'; import { vueMini } from './miniatures.js'; import { vueStats, synchroniser, graphRetention } from './stats.js'; import { vueVeille, vueCommentaires } from './veille.js'; import { vueReglages } from './reglages.js';

const VUES = { jour: ['Aujourd’hui', vueJour], videos: ['Vidéos', vueVideos], shorts: ['Shorts', vueShorts], mini: ['Miniatures', vueMini], stats: ['Stats', vueStats], veille: ['Veille', vueVeille], com: ['Commentaires', vueCommentaires], reglages: ['Réglages', vueReglages] };
let courante = 'jour', quitter; export const main = () => $('main');
export async function aller(v, param) {
  if (!VUES[v]) v = 'jour'; if (quitter && (await quitter()) === false) return; quitter = null; courante = v;
  $$('nav [data-vue]').forEach((b) => b.setAttribute('aria-current', b.dataset.vue === v ? 'page' : 'false')); $('.autres')?.setAttribute('aria-current', ['veille', 'com', 'reglages'].includes(v) ? 'page' : 'false'); document.title = `Percys, ${VUES[v][0]}`;
  main().scrollTop = 0; quitter = (await VUES[v][1](main(), param)) || null;
}
export const rafraichir = () => aller(courante);
const dateCourte = (d) => (d ? C.depuisIso(d).toLocaleDateString('fr-FR', { weekday: 'short', day: 'numeric', month: 'short' }) : 'Sans date');
const badge = (v) => `<span class="fmt ${v.format}">${v.format === 'short' ? 'Short' : 'Long'}</span>`;

/* ---------- Aujourd'hui ---------- */
function vueJour(el) {
  const j = C.isoJour(), r = S.reglages, sem = C.lundi(j), suite = C.prochaines(S.videos, 5), prem = suite[0];
  const cible = { short: +r.shorts, long: +r.longs }, serie = C.serieSemaines(S.videos, cible, j), der = S.releves.at(-1);
  const abos = S.chaine?.abos ?? der?.abos, pal = C.paliers(j), p = abos != null && abos >= pal[0].abos ? pal[1] : pal[0];
  const jauge = (nom, a, b) => { const x = a == null ? 0 : C.borne(a / b, 0, 1); return `<div class="jauge"><div class="ligne entre"><span>${nom}</span><b>${nb(a)} / ${nb(b)}</b></div><div class="rail"><i style="width:${x * 100}%"></i></div></div>`; };
  const jours = Array.from({ length: 7 }, (_, i) => C.plusJours(sem, i));
  const v = rendre(el, `<header class="tete"><div><h1>${esc(r.nom ? `Salut ${r.nom}` : 'Aujourd’hui')}</h1><p>${C.depuisIso(j).toLocaleDateString('fr-FR', { weekday: 'long', day: 'numeric', month: 'long' })}${serie > 0 ? `, ${serie} semaine${serie > 1 ? 's' : ''} d’affilée à ton rythme` : ''}</p></div></header>
  <form class="capture" id="cap"><input name="t" placeholder="Une idée de vidéo ? Note-la ici" aria-label="Nouvelle idée" autocomplete="off"><select name="f" aria-label="Format"><option value="short">Short</option><option value="long">Long</option></select><button class="b fort">Ajouter</button></form>
  ${prem ? `<section class="suite"><div><small>À faire maintenant</small><h2>${esc(C.STATUTS.find((s) => s.id === prem.statut).action)}</h2><p>${badge(prem)} ${esc(prem.titre || 'Sans titre')}${prem.date ? `, prévu ${dateCourte(prem.date)}` : ''}</p></div><button class="b clair" data-a="fiche" data-v="${prem.id}">Continuer</button></section>`
    : `<section class="suite"><div><small>Pour commencer</small><h2>Trouve ta première idée</h2><p>Donne ton sujet, Percys te propose des accroches et des titres.</p></div><button class="b clair" data-a="generer">Trouver des idées</button></section>`}
  <div class="cols"><section class="carte"><div class="ligne entre"><h3>Ta semaine</h3><span class="doux">${['short', 'long'].filter((f) => cible[f]).map((f) => `${C.publiesSemaine(S.videos, f, j)}/${cible[f]} ${f === 'short' ? 'Shorts' : 'longue' + (cible[f] > 1 ? 's' : '')}`).join(', ')}</span></div>
  <div class="semaine">${jours.map((d) => `<div class="${d === j ? 'auj' : ''}"><small>${C.depuisIso(d).toLocaleDateString('fr-FR', { weekday: 'short' }).replace('.', '')}</small><b>${+d.slice(8)}</b>${S.videos.filter((x) => x.date === d).map((x) => `<button class="pt ${x.format} ${x.statut === 'publie' ? 'ok' : ''}" data-a="fiche" data-v="${x.id}" title="${esc(x.titre)}" aria-label="${esc(x.titre || 'Sans titre')}"></button>`).join('')}</div>`).join('')}</div>
  <h3>Ensuite</h3>${suite.length > 1 ? `<ul class="liste">${suite.slice(1).map((x) => `<li><button data-a="fiche" data-v="${x.id}">${badge(x)}<span>${esc(x.titre || 'Sans titre')}</span><small>${esc(C.STATUTS.find((s) => s.id === x.statut).nom)}${x.date ? ', ' + dateCourte(x.date) : ''}</small></button></li>`).join('')}</ul>` : '<p class="doux">Rien d’autre en cours.</p>'}</section>
  <section class="carte"><h3>Prochain palier : ${p.nom.toLowerCase()}</h3><p class="doux">${p.detail}</p>${jauge('Abonnés', abos, p.abos)}${jauge('Heures vues sur 12 mois (vidéos longues)', S.progres.heures, p.heures)}<p class="ou">ou</p>${jauge('Vues Shorts sur 90 jours', S.progres.vuesShorts, p.vuesShorts)}<button class="b" data-a="chiffres">Mettre à jour mes chiffres</button>
  <p class="note">${j < '2027-02-01' ? 'Les paliers publicitaires doublent le 1er février 2027 (8 000 heures ou 20 millions de vues Shorts). ' : ''}Le chiffre officiel est dans YouTube Studio, rubrique Revenus.</p></section></div>
  <section class="carte"><h3>Ce que disent tes chiffres</h3>${C.conseils(S.videos).map((c) => `<div class="conseil"><b>${esc(c.t)}</b><p>${esc(c.d)}</p>${c.id ? `<button class="b" data-a="suiteDe" data-v="${c.id}">Créer une suite</button>` : ''}</div>`).join('')}</section>`, {
    fiche: (id) => fiche(id), generer: () => generateur(), chiffres,
    suiteDe: (id) => { const o = S.videos.find((x) => x.id === id), n = C.nouvelleVideo({ titre: `${o.titre} (nouvel angle)`, format: o.format, notes: `Suite de « ${o.titre} ».`, note: { demande: 5, originalite: 3, facilite: 4 } }); S.videos.push(n); sauver(); fiche(n.id); },
  });
  $('#cap', v).onsubmit = (e) => { e.preventDefault(); const f = e.target, t = f.t.value.trim(); if (!t) return f.t.focus(); S.videos.push(C.nouvelleVideo({ titre: t, format: f.f.value })); sauver(); toast('Idée notée.'); vueJour(el); };
}
async function chiffres() {
  if (Y.etat.connecte) { await synchroniser(); toast('Chiffres à jour.'); return rafraichir(); }
  const d = dialogue(`<h2>Mes chiffres</h2><p class="doux">Recopie-les depuis YouTube Studio, ou connecte ta chaîne dans Réglages pour qu’ils se remplissent seuls.</p><form method="dialog" class="form"><label>Abonnés<input type="number" min="0" name="abos" value="${S.chaine?.abos ?? S.releves.at(-1)?.abos ?? ''}"></label><label>Heures vues sur 12 mois<input type="number" min="0" name="heures" value="${S.progres.heures ?? ''}"></label><label>Vues Shorts sur 90 jours<input type="number" min="0" name="vuesShorts" value="${S.progres.vuesShorts ?? ''}"></label><div class="ligne fin"><button type="button" class="b" data-a="fermer">Annuler</button><button class="b fort">Enregistrer</button></div></form>`, 'petit');
  $('form', d).onsubmit = (e) => { const f = e.target, v = (k) => (f[k].value === '' ? null : +f[k].value); S.progres = { heures: v('heures'), vuesShorts: v('vuesShorts') }; if (v('abos') != null) { if (S.chaine) S.chaine.abos = v('abos'); releve(v('abos')); } sauver(); rafraichir(); };
}
export function releve(abos, vues) { const j = C.isoJour(); S.releves = S.releves.filter((r) => r.jour !== j).concat({ jour: j, abos, vues }).slice(-730); }

/* ---------- Idées ---------- */
export function generateur() {
  let s = S.reglages.niche || '', f = 'short', lot = [];
  const tirage = () => { lot = s.trim() ? [...I.tirer(I.ACCROCHES, 4).map((m) => ({ t: I.remplir(m, s), g: 'Accroche' })), ...I.tirer(I.TITRES, 5).map((m) => ({ t: I.remplir(m.f, s), g: m.a }))] : []; dessin(); };
  const d = dialogue(`<h2>Trouver des idées</h2><form class="capture"><input name="s" value="${esc(s)}" placeholder="Ton sujet, par exemple : la boxe anglaise" aria-label="Sujet"><select name="f" aria-label="Format"><option value="short">Short</option><option value="long">Long</option></select><button class="b fort">Proposer</button></form><div id="lot"></div><div class="ligne fin"><button class="b" data-a="fermer">Fermer</button></div>`, '', {
    garder: (i, b) => { const x = lot[+i]; S.videos.push(C.nouvelleVideo({ titre: x.t, format: f, accroche: x.g === 'Accroche' ? x.t : '' })); sauver(); b.textContent = 'Ajoutée'; b.disabled = true; },
  }, rafraichir);
  const dessin = () => { $('#lot', d).innerHTML = lot.length ? `<ul class="props">${lot.map((x, i) => `<li><div><small>${esc(x.g)}</small><p>${esc(x.t)}</p></div><button class="b" data-a="garder" data-v="${i}">Garder</button></li>`).join('')}</ul><p class="note">Ce sont des structures éprouvées à adapter : retouche les mots pour que ça sonne comme toi.</p>` : '<p class="doux">Écris un sujet précis : « le jab » donne de meilleures idées que « le sport ».</p>'; };
  $('form', d).onsubmit = (e) => { e.preventDefault(); s = e.target.s.value; f = e.target.f.value; tirage(); }; tirage();
}

/* ---------- Vidéos : idées, production, calendrier ---------- */
let onglet = 'prod', filtre = 'tous', mois = C.isoJour().slice(0, 7), q = '';
function vueVideos(el) {
  const l = S.videos.filter((v) => (filtre === 'tous' || v.format === filtre) && (!q || (v.titre + v.tags + v.notes).toLowerCase().includes(q.toLowerCase())));
  let corps = '';
  if (onglet === 'idees') { const x = l.filter((v) => v.statut === 'idee').sort((a, b) => C.noteIdee(b) - C.noteIdee(a)); corps = x.length ? `<ul class="liste grande">${x.map((v) => `<li><button data-a="fiche" data-v="${v.id}"><span class="score" title="Priorité">${C.noteIdee(v)}</span>${badge(v)}<span>${esc(v.titre || 'Sans titre')}</span></button></li>`).join('')}</ul><p class="note">Le score classe tes idées selon tes propres notes (demande, originalité, facilité). Il ne prédit pas les vues.</p>` : vide('Aucune idée ici', 'Pars d’un sujet et garde les propositions qui te parlent.', '<button class="b fort" data-a="generer">Trouver des idées</button>'); }
  if (onglet === 'prod') corps = `<div class="kanban">${C.STATUTS.map((s) => { const x = l.filter((v) => v.statut === s.id).sort((a, b) => (s.id === 'publie' ? b.date.localeCompare(a.date) : (a.date || '9').localeCompare(b.date || '9'))); return `<section data-col="${s.id}"><h3>${s.nom} <span>${x.length}</span></h3>${x.slice(0, 60).map((v) => `<article draggable="true" data-id="${v.id}"><button data-a="fiche" data-v="${v.id}">${v.vignette && s.id === 'publie' ? `<img src="${esc(v.vignette)}" alt="" loading="lazy">` : ''}<b>${esc(v.titre || 'Sans titre')}</b><span>${badge(v)} ${v.date ? dateCourte(v.date) : ''}</span></button></article>`).join('')}</section>`; }).join('')}</div>`;
  if (onglet === 'cal') {
    const d1 = mois + '-01', deb = C.lundi(d1), titre = C.depuisIso(d1).toLocaleDateString('fr-FR', { month: 'long', year: 'numeric' });
    corps = `<div class="ligne entre"><button class="b" data-a="mois" data-v="-1">Mois précédent</button><h2 class="cap">${titre}</h2><button class="b" data-a="mois" data-v="1">Mois suivant</button></div><div class="cal">${['Lun', 'Mar', 'Mer', 'Jeu', 'Ven', 'Sam', 'Dim'].map((x) => `<small>${x}</small>`).join('')}${Array.from({ length: 42 }, (_, i) => C.plusJours(deb, i)).map((d) => `<div class="${d.startsWith(mois) ? '' : 'hors'} ${d === C.isoJour() ? 'auj' : ''}" data-jour="${d}"><button class="num" data-a="nouveau" data-v="${d}" aria-label="Ajouter une vidéo le ${dateCourte(d)}">${+d.slice(8)}</button>${l.filter((v) => v.date === d).map((v) => `<button class="ev ${v.format} ${v.statut === 'publie' ? 'ok' : ''}" draggable="true" data-id="${v.id}" data-a="fiche" data-v="${v.id}">${esc(v.titre || 'Sans titre')}</button>`).join('')}</div>`).join('')}</div>`;
  }
  const r = rendre(el, `<header class="tete"><h1>Vidéos</h1><div class="ligne"><button class="b" data-a="generer">${ico('de')}Trouver des idées</button><button class="b fort" data-a="nouveau">${ico('plus')}Nouvelle vidéo</button></div></header>
  <div class="barre"><div class="onglets" role="group">${[['prod', 'Production'], ['idees', 'Idées'], ['cal', 'Calendrier']].map(([k, n]) => `<button data-a="onglet" data-v="${k}" aria-pressed="${onglet === k}">${n}</button>`).join('')}</div><select id="fi" aria-label="Filtrer par format"><option value="tous">Tous les formats</option><option value="short">Shorts</option><option value="long">Longues</option></select><input id="q" type="search" placeholder="Chercher" aria-label="Chercher" value="${esc(q)}"></div>${corps}`, {
    onglet: (k) => { onglet = k; vueVideos(el); }, fiche: (id) => fiche(id), generer: generateur, mois: (n) => { const d = C.depuisIso(mois + '-01'); d.setMonth(d.getMonth() + +n); mois = C.isoJour(d).slice(0, 7); vueVideos(el); },
    nouveau: (d) => { const v = C.nouvelleVideo({ date: d || '', heure: d ? S.reglages.heure : '', format: filtre === 'long' ? 'long' : 'short', statut: onglet === 'cal' ? 'script' : 'idee' }); S.videos.push(v); sauver(); fiche(v.id); },
  });
  $('#fi', r).value = filtre; $('#fi', r).onchange = (e) => { filtre = e.target.value; vueVideos(el); };
  $('#q', r).oninput = (e) => { q = e.target.value; clearTimeout(vueVideos.t); vueVideos.t = setTimeout(() => { if (courante !== 'videos') return; vueVideos(el); const i = $('#q', el); i.focus(); i.setSelectionRange(q.length, q.length); }, 250); };
  let pris; r.addEventListener('dragstart', (e) => { pris = e.target.closest('[data-id]')?.dataset.id; e.dataTransfer.setData('text', pris || ''); });
  r.addEventListener('dragover', (e) => { if (e.target.closest('[data-col],[data-jour]')) e.preventDefault(); });
  r.addEventListener('drop', (e) => { const c = e.target.closest('[data-col],[data-jour]'), v = S.videos.find((x) => x.id === pris); if (!c || !v) return; e.preventDefault(); if (c.dataset.col) statut(v, c.dataset.col); else { v.date = c.dataset.jour; v.heure ||= S.reglages.heure; } sauver(); vueVideos(el); });
}
export function statut(v, s) { v.statut = s; if (s === 'publie' && !v.date) v.date = C.isoJour(); }

/* ---------- Fiche d'une vidéo ---------- */
const LISTE = { short: ['Accroche dans la première seconde', 'Sous-titres vérifiés', 'Texte à l’écran hors des boutons YouTube', 'La fin donne envie de revoir le début', 'Vidéo liée ajoutée dans YouTube Studio'], long: ['Promesse tenue dans les 30 premières secondes', 'Miniature lisible en tout petit', 'Titre et miniature se complètent', 'Chapitres dans la description', 'Écran de fin vers une autre vidéo', 'Un Short tiré de la vidéo est prévu'] };
export function fiche(id, tab = 'idee') {
  const v = S.videos.find((x) => x.id === id); if (!v) return; let r;
  const d = dialogue('<div class="fiche"></div>', 'large', {}, () => { if (!['titre', 'script', 'accroche', 'notes', 'description', 'ytId'].some((k) => v[k])) S.videos = S.videos.filter((x) => x !== v); sauver(); rafraichir(); });
  const go = (t) => { tab = t; dessin(); };
  const dessin = () => {
    const lies = !!v.ytId, tags = C.nettoieTags(v.tags), s = v.stats || {};
    const corps = {
      idee: () => `<label>Titre<textarea data-k="titre" rows="2" maxlength="100" placeholder="Le sujet et une raison de cliquer">${esc(v.titre)}</textarea></label><div id="at"></div>
        <div class="deux"><label>Format<select data-k="format"><option value="short">Short</option><option value="long">Vidéo longue</option></select></label><label>Où en est-elle ?<select data-k="statut">${C.STATUTS.map((x) => `<option value="${x.id}">${x.nom}</option>`).join('')}</select></label></div>
        <fieldset><legend>Priorité : <b id="prio">${C.noteIdee(v)}</b> / 100</legend>${[['demande', 'Les gens cherchent ou aiment déjà ce sujet'], ['originalite', 'Mon angle est différent'], ['facilite', 'Je peux la faire vite']].map(([k, n]) => `<label class="curs">${n}<input type="range" min="1" max="5" data-note="${k}" value="${v.note[k]}"></label>`).join('')}</fieldset>
        <label>Autres titres à tester (un par ligne)<textarea id="titres" rows="3">${esc(v.titres.join('\n'))}</textarea></label><label>Notes, liens, références<textarea data-k="notes" rows="4">${esc(v.notes)}</textarea></label>`,
      script: () => `<label>Accroche (la toute première phrase)<textarea data-k="accroche" rows="2" placeholder="Ce qui empêche de swiper">${esc(v.accroche)}</textarea></label><div class="ligne"><button class="b" data-a="accroches">${ico('de')}Proposer une accroche</button><button class="b" data-a="trame">Insérer une trame</button><button class="b" data-a="prompt">${ico('copie')}Copier une demande pour une IA</button></div>
        <label>Script<textarea data-k="script" rows="14" placeholder="Écris comme tu parles, une idée par phrase.">${esc(v.script)}</textarea></label><div class="ligne entre"><span id="dur" class="doux"></span><button class="b fort" data-a="prompteur">${ico('prompteur')}Prompteur</button></div>`,
      pub: () => `<div class="deux"><label>Date<input type="date" data-k="date" value="${v.date}"></label><label>Heure<input type="time" data-k="heure" value="${v.heure}"></label></div>
        <label>Description<textarea data-k="description" rows="7" placeholder="Les deux premières lignes sont les plus lues.">${esc(v.description)}</textarea></label><div class="ligne"><button class="b" data-a="descr">Préremplir la description</button><button class="b" data-a="copier" data-v="description">${ico('copie')}Copier</button></div>
        <label>Tags, séparés par des virgules<input data-k="tags" value="${esc(v.tags)}"></label><div class="ligne entre"><small id="ltags" class="doux">${C.longueurTags(tags)} / 500 caractères</small><button class="b" data-a="copier" data-v="tags">${ico('copie')}Copier les tags</button></div>
        <fieldset><legend>Avant de publier</legend>${LISTE[v.format].map((x) => `<label class="coche"><input type="checkbox" data-coche="${esc(x)}" ${v.liste[x] ? 'checked' : ''}>${x}</label>`).join('')}</fieldset>
        <fieldset><legend>Sur YouTube</legend><label>Lien ou identifiant de la vidéo<input id="yt" value="${esc(v.ytId)}" placeholder="https://youtu.be/…"></label>
        ${!Y.etat.connecte ? `<p class="doux">Connecte ta chaîne dans Réglages pour envoyer tout ça d’ici. Sinon, copie les textes dans YouTube Studio.</p><div class="ligne"><button class="b" data-a="studio">${ico('lien')}Ouvrir YouTube Studio</button></div>`
          : lies ? `<p class="doux">Rien ne part sans ton clic.</p><div class="ligne"><button class="b fort" data-a="envoyer">Envoyer titre, description et tags</button><button class="b" data-a="mini">Envoyer une miniature</button><button class="b" data-a="prog">Programmer à cette date</button><button class="b" data-a="public">Rendre publique</button></div>`
          : `<p class="doux">Envoie d’abord le fichier dans YouTube Studio en « Privée », puis relie-le ici.</p><div class="ligne"><button class="b fort" data-a="relier">Choisir parmi mes vidéos</button><button class="b" data-a="studio">${ico('lien')}Ouvrir YouTube Studio</button>${S.reglages.envoiDirect ? '<button class="b" data-a="upload">Envoyer le fichier</button>' : ''}</div><div id="prg"></div>`}</fieldset>`,
      res: () => `<div class="deux trois">${[['vues', 'Vues'], ['ctr', 'Taux de clics (%)'], ['retention', 'Rétention moyenne (%)'], ['abos', 'Abonnés gagnés'], ['jaimes', 'J’aime'], ['commentaires', 'Commentaires']].map(([k, n]) => `<label>${n}<input type="number" step="any" min="0" data-stat="${k}" value="${s[k] ?? ''}"></label>`).join('')}</div>
        <h3>Où je perds les gens</h3><p class="doux">Percys superpose la courbe de rétention à ton script et montre les phrases où le public décroche.</p>${Y.etat.connecte && lies ? '<button class="b fort" data-a="courbe">Analyser cette vidéo</button>' : '<p class="note">Il faut avoir connecté ta chaîne (Réglages) et relié la vidéo (onglet Publication).</p>'}<div id="cr"></div>`,
    }[tab]();
    $('.fiche', d).innerHTML = `<div class="ligne entre"><div class="onglets" role="group">${[['idee', 'Idée'], ['script', 'Script'], ['pub', 'Publication'], ['res', 'Résultats']].map(([k, n]) => `<button data-a="tab" data-v="${k}" aria-pressed="${k === tab}">${n}</button>`).join('')}</div><button class="rond" data-a="fermer" aria-label="Fermer">${ico('croix')}</button></div><div class="form">${corps}</div><div class="ligne entre pied"><button class="b txt" data-a="suppr">${ico('suppr')}Supprimer</button><button class="b fort" data-a="etape">${v.statut === 'publie' ? 'Fermer' : 'Étape terminée'}</button></div>`;
    $$('select[data-k]', d).forEach((x) => (x.value = v[x.dataset.k])); titre(); duree();
  };
  const titre = () => { const a = $('#at', d); if (a) a.innerHTML = C.analyseTitre(v.titre, v.format).map((x) => `<p class="avis ${x.ok ? 'ok' : 'ko'}">${x.txt}</p>`).join(''); };
  const duree = () => { const a = $('#dur', d); if (a) { const s = C.dureeParlee(v.accroche + ' ' + v.script.replace(/\[[^\]]*\]/g, '')); a.textContent = `Environ ${C.mmss(s)} à l’oral${v.format === 'short' && s > 60 ? ', un peu long pour un Short' : ''}`; } };
  r = $('.fiche', d);
  r.addEventListener('input', (e) => {
    const t = e.target, k = t.dataset;
    if (k.k) { if (k.k === 'statut') statut(v, t.value); else v[k.k] = t.value; if (k.k === 'date' && v.date && !v.heure) { v.heure = S.reglages.heure; $('[data-k=heure]', d).value = v.heure; } if (k.k === 'tags') $('#ltags', d).textContent = `${C.longueurTags(C.nettoieTags(v.tags))} / 500 caractères`; }
    if (k.note) { v.note[k.note] = +t.value; $('#prio', d).textContent = C.noteIdee(v); } if (k.coche) v.liste[k.coche] = t.checked; if (k.stat) v.stats[k.stat] = t.value === '' ? null : +t.value;
    if (t.id === 'titres') v.titres = t.value.split('\n').map((x) => x.trim()).filter(Boolean); titre(); duree(); sauver();
  });
  r.addEventListener('change', (e) => { if (e.target.id === 'yt') { const m = e.target.value.trim().match(/(?:v=|youtu\.be\/|shorts\/|video\/|^)([\w-]{11})(?:\b|$)/); if (e.target.value.trim() && !m) toast('Lien non reconnu. Colle l’adresse complète de la vidéo.', 'erreur'); v.ytId = m?.[1] || ''; sauver(); dessin(); } });
  const texte = () => ({ titre: v.titre, description: v.description, tags: C.nettoieTags(v.tags) });
  const valide = () => { if (!v.titre.trim()) throw new Error('Ajoute un titre d’abord.'); if (/[<>]/.test(v.titre + v.description)) throw new Error('YouTube refuse les signes < et > dans le titre et la description.'); if (C.longueurTags(C.nettoieTags(v.tags)) > 500) throw new Error('Tes tags dépassent 500 caractères.'); };
  const quand = () => { if (!v.date) throw new Error('Choisis une date de publication.'); const [h, m] = (v.heure || S.reglages.heure).split(':'), x = C.depuisIso(v.date); x.setHours(+h, +m); if (x < Date.now() + 6e5) throw new Error('Choisis une heure au moins 10 minutes dans le futur.'); return x; };
  import('./ui.js').then(({ brancher, choisir }) => brancher(r, {
    tab: go, copier: async (k) => { await P.copier(k === 'tags' ? C.nettoieTags(v.tags).join(', ') : v[k]); toast('Copié.'); }, studio: () => P.ouvrirLien(v.ytId ? `https://studio.youtube.com/video/${v.ytId}/edit` : 'https://studio.youtube.com'),
    etape: () => { const i = C.STATUTS.findIndex((s) => s.id === v.statut); if (i < C.STATUTS.length - 1) { statut(v, C.STATUTS[i + 1].id); toast(`Passée à « ${C.STATUTS[i + 1].nom} ».`); } d.close(); },
    suppr: async () => { if (await confirmer('Supprimer cette fiche ?', 'La vidéo reste sur YouTube si elle y est déjà. Seule la fiche Percys disparaît.', 'Supprimer')) { S.videos = S.videos.filter((x) => x !== v); d.close(); } },
    accroches: () => { const s = (S.reglages.niche || v.titre || 'ton sujet').toLowerCase(); v.accroche = I.remplir(I.tirer(I.ACCROCHES, 1)[0], s); dessin(); }, trame: () => { v.script = (v.script ? v.script + '\n\n' : '') + I.TRAMES[v.format]; dessin(); sauver(); },
    prompt: async () => { await P.copier(I.promptIA(v, S.reglages.niche)); toast('Copié. Colle-le dans l’assistant de ton choix.'); }, prompteur: () => prompteur([v.accroche, v.script].filter(Boolean).join('\n\n')),
    descr: () => { v.description = [v.accroche || v.titre, '', v.format === 'long' ? '0:00 Introduction\n' : '', S.reglages.signature, C.nettoieTags(v.tags).slice(0, 3).map((t) => '#' + t.replace(/[^\p{L}\p{N}]/gu, '')).join(' '), v.description && `\n${v.description}`].filter((x) => x != null && x !== false).join('\n').replace(/\n{3,}/g, '\n\n').trim(); dessin(); sauver(); },
    envoyer: async () => { valide(); await Y.modifier(v.ytId, texte()); toast('Fiche YouTube mise à jour.'); },
    mini: async () => { const f = await choisir('image/png,image/jpeg'); if (!f) return; if (f.size > 2e6) throw new Error('Image trop lourde : 2 Mo maximum. L’export de l’onglet Miniatures respecte cette limite.'); await Y.miniature(v.ytId, f); toast('Miniature envoyée.'); },
    prog: async () => { valide(); const x = quand(); if (!(await confirmer('Programmer cette vidéo ?', `Elle sera publiée le ${x.toLocaleString('fr-FR', { dateStyle: 'full', timeStyle: 'short' })} avec ce titre et cette description.`, 'Programmer', false))) return; await Y.modifier(v.ytId, { ...texte(), programme: x.toISOString() }); v.statut = 'pret'; sauver(); toast('Vidéo programmée sur YouTube.'); },
    public: async () => { valide(); if (!(await confirmer('Rendre la vidéo publique maintenant ?', 'Tout le monde pourra la voir, et tes abonnés pourront recevoir une notification.', 'Rendre publique', false))) return; await Y.modifier(v.ytId, { ...texte(), visibilite: 'public' }); statut(v, 'publie'); v.date = C.isoJour(); sauver(); toast('Vidéo publique.'); dessin(); },
    relier: async () => { const c = S.chaine?.uploads ? S.chaine : (S.chaine = await Y.chaine()), l = await Y.dernieres(c.uploads, 50); const pris = new Set(S.videos.map((x) => x.ytId));
      const x = dialogue(`<h2>Quelle vidéo ?</h2><ul class="liste">${l.filter((y) => !pris.has(y.ytId)).map((y) => `<li><button data-a="prendre" data-v="${y.ytId}"><span>${esc(y.titre)}</span><small>${{ private: 'Privée', public: 'Publique', unlisted: 'Non répertoriée' }[y.visibilite] || ''}</small></button></li>`).join('') || '<li class="doux">Aucune vidéo libre trouvée.</li>'}</ul><div class="ligne fin"><button class="b" data-a="fermer">Annuler</button></div>`, '', { prendre: (id) => { v.ytId = id; sauver(); x.close(); dessin(); } }); },
    upload: async () => { valide(); const prog = v.date ? quand().toISOString() : null, f = await choisir('video/*'); if (!f) return; $('#prg', d).innerHTML = '<div class="rail"><i style="width:0"></i></div>'; P.occupe(true); try { v.ytId = await Y.envoyer(f, { ...texte(), programme: prog }, (p) => { const i = $('#prg i', d); if (i) i.style.width = p * 100 + '%'; }); v.statut = 'pret'; sauver(); toast('Vidéo envoyée en privé sur YouTube.'); dessin(); } finally { P.occupe(false); } },
    courbe: async () => { const [c, [y]] = await Promise.all([Y.courbe(v.ytId), Y.parIds([v.ytId])]); if (c.length < 5) throw new Error('YouTube n’a pas encore assez de vues pour tracer la rétention de cette vidéo.'); graphRetention($('#cr', d), c, y.duree, C.chutes([v.accroche, v.script].join('\n'), c, y.duree)); },
  }));
  dessin();
}
function prompteur(txt) {
  if (!txt.trim()) return toast('Écris d’abord ton script.', 'erreur'); let vit = 45, t = 34, mir = false, joue = false, der, y = 0, fini = false;
  const d = dialogue(`<div class="ptxt"><div>${esc(txt.replace(/\[[^\]]*\][^\S\n]*/g, '')).replace(/\n/g, '<br>')}</div></div><div class="pbar"><button class="b fort" data-a="joue">Lancer</button><label>Vitesse<input type="range" min="10" max="140" value="${vit}" data-r="v"></label><label>Taille<input type="range" min="20" max="80" value="${t}" data-r="t"></label><button class="b" data-a="mir">Miroir</button><button class="b" data-a="debut">Début</button><button class="b" data-a="fermer">Fermer</button></div>`, 'prompteur', { joue: () => bascule(), mir: () => { mir = !mir; z.style.transform = mir ? 'scaleX(-1)' : ''; }, debut: () => { z.scrollTop = y = 0; } }, () => { fini = true; P.ecran(false); });
  const z = $('.ptxt', d); z.style.fontSize = t + 'px'; const bascule = () => { joue = !joue; y = z.scrollTop; der = performance.now(); $('[data-a=joue]', d).textContent = joue ? 'Pause' : 'Lancer'; P.ecran(joue); };
  d.oninput = (e) => { if (e.target.dataset.r === 'v') vit = +e.target.value; else z.style.fontSize = e.target.value + 'px'; }; d.onkeydown = (e) => { if (e.code === 'Space' && e.target.tagName !== 'BUTTON') { e.preventDefault(); bascule(); } }; z.onclick = bascule;
  requestAnimationFrame(function boucle(n) { if (fini) return; if (joue) { y += (vit * (n - der)) / 1000; z.scrollTop = y; } der = n; requestAnimationFrame(boucle); });
}

/* ---------- Démarrage ---------- */
export function theme() { const t = S.reglages.theme; document.documentElement.dataset.theme = t === 'auto' ? (matchMedia('(prefers-color-scheme: dark)').matches ? 'sombre' : 'clair') : t; }
export function majRappels() {
  const l = []; if (S.reglages.rappels) for (const v of S.videos) { if (!v.date || v.statut === 'publie') continue; const [h, m] = (v.heure || S.reglages.heure || '18:00').split(':'), x = C.depuisIso(v.date); x.setHours(+h, +m, 0, 0); const at = x.getTime() - 36e5; if (at > Date.now()) l.push({ at, titre: 'Publication dans 1 heure', texte: v.titre || 'Une vidéo est prévue' }); }
  P.rappels(l.sort((a, b) => a.at - b.at).slice(0, 40));
}
(async () => {
  try { await demarrer(); } catch (e) { console.error(e); main().innerHTML = '<div class="vide"><h3>Percys ne peut pas ouvrir ses données</h3><p>Ferme les autres fenêtres de Percys, vérifie l’espace libre, puis relance.</p></div>'; return; }
  theme(); matchMedia('(prefers-color-scheme: dark)').addEventListener('change', theme);
  $('nav').innerHTML = `<div class="marque"><svg viewBox="0 0 48 48" aria-hidden="true"><path d="M6 30h12v12h12V30h12" /><path class="fl" d="M24 34V8M14 17 24 7l10 10"/></svg><b>Percys</b></div>` + Object.entries(VUES).map(([k, [n]]) => `<button data-vue="${k}"${['veille', 'com', 'reglages'].includes(k) ? ' class="second"' : ''}>${ico(k)}<span>${n}</span></button>`).join('') + `<button class="autres" data-plus>${ico('autres')}<span>Plus</span></button>`;
  $('nav').onclick = (e) => { const b = e.target.closest('[data-vue]'); if (b) return aller(b.dataset.vue); if (e.target.closest('[data-plus]')) { const d = dialogue(['veille', 'com', 'reglages'].map((k) => `<button class="b" data-a="va" data-v="${k}">${ico(k)}${VUES[k][0]}</button>`).join(''), 'petit', { va: (k) => { d.close(); aller(k); } }); } };
  document.addEventListener('keydown', (e) => { if (e.ctrlKey && /^[1-8]$/.test(e.key) && !$('dialog[open]')) { e.preventDefault(); aller(Object.keys(VUES)[+e.key - 1]); } });
  let t; surSauver(() => { clearTimeout(t); t = setTimeout(majRappels, 1500); }); majRappels();
  window.percysAller = aller; // retour Android
  window.percysRetourArriere = () => { const d = $$('dialog[open]').at(-1); if (d) { d.close(); return true; } if (courante !== 'jour') { aller('jour'); return true; } return false; };
  await Y.initialiser(S.reglages.cle); await aller('jour');
  if (Y.etat.connecte && navigator.onLine) synchroniser().then(() => { if (!$('dialog[open]') && courante === 'jour') rafraichir(); }).catch((e) => console.warn(e));
})();
