/* Calorys : application principale (journal, jeûne, recettes, analyse, profil).
   Le moteur métier (objectifs, moteur adaptatif, sèche, séances, gamification) vient de Nutravyn : js/engine.js. */
(function () {
  'use strict';
  const N = window.Nutrition, C = window.Charts, P = window.Platform, E = window.Engine, CAT = window.Catalog;
  const NV = window.NUTRAVYN || { cats: [], foods: [], recipes: [] };
  const APP_VERSION = '1.9.0';
  const $ = (s, r) => (r || document).querySelector(s);

  /* ---------- Icônes ---------- */
  const IC = {
    plus: 'M12 5v14M5 12h14', minus: 'M5 12h14', chevL: 'M15 18l-6-6 6-6', chevR: 'M9 6l6 6-6 6',
    close: 'M6 6l12 12M18 6L6 18', check: 'M5 12l5 5 9-10',
    search: 'M11 4a7 7 0 1 0 0 14 7 7 0 0 0 0-14zM16.5 16.5L21 21',
    star: 'M12 3l2.8 5.7 6.2.9-4.5 4.4 1 6.2L12 17.3 6.5 20.2l1-6.2L3 9.6l6.2-.9z',
    trash: 'M4 7h16M10 11v6M14 11v6M6 7l1 13h10l1-13M9 7V4h6v3',
    barcode: 'M4 5v14M7 5v14M10 5v10M13 5v14M16 5v10M20 5v14M10 18v1M16 18v1',
    flame: 'M12 3c3 4 6 6 6 11a6 6 0 0 1-12 0c0-3 2-5 3-7 1 2 2 3 3 3 0-3-1-5 0-7z',
    drop: 'M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z',
    scale: 'M5 4h14a1 1 0 0 1 1 1v14a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1zM8 10a4 4 0 0 1 8 0M12 10l1.5-2',
    edit: 'M4 20h4L19 9l-4-4L4 16zM13.5 6.5l4 4',
    breakfast: 'M4 9h12v5a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5zM16 10h2a2 2 0 0 1 0 4h-2M8 3v3M12 3v3',
    lunch: 'M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8zM12 2v3M12 19v3M2 12h3M19 12h3M5 5l2 2M17 17l2 2M5 19l2-2M17 7l2-2',
    dinner: 'M20 14A8 8 0 1 1 10 4a6 6 0 0 0 10 10z',
    snack: 'M12 7c-2-2-7-2-7 4 0 5 3 9 5 9 1 0 1.5-.5 2-.5s1 .5 2 .5c2 0 5-4 5-9 0-6-5-6-7-4zM12 7c0-2 1-4 3-4',
    run: 'M14 3a2 2 0 1 0 0 4 2 2 0 0 0 0-4zM6 21l4-7 3 3v4M6 12l3-4 4 1 2 3h3M10 14l-1-4',
    clock: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM12 7v5l3 2',
    copy: 'M9 9h11v11H9zM5 15V4h11', camera: 'M4 8h3l2-3h6l2 3h3v11H4zM12 10a3.5 3.5 0 1 0 0 7 3.5 3.5 0 0 0 0-7z',
    bolt: 'M13 2L4 14h7l-1 8 9-12h-7z', recipe: 'M6 3h12v18H6zM9 7h6M9 11h6M9 15h4',
    download: 'M12 4v11M7 10l5 5 5-5M5 20h14', upload: 'M12 16V5M7 10l5-5 5 5M5 20h14',
    share: 'M18 3a3 3 0 1 0 0 6 3 3 0 0 0 0-6zM6 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6zM18 15a3 3 0 1 0 0 6 3 3 0 0 0 0-6zM8.6 13.5l6.8 4M15.4 6.5l-6.8 4',
    globe: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM3 12h18M12 3c3 3 3 15 0 18M12 3c-3 3-3 15 0 18',
    sliders: 'M4 6h9M17 6h3M4 12h3M11 12h9M4 18h11M19 18h1M15 4v4M9 10v4M17 16v4',
    info: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM12 11v6M12 7.5v.5', folder: 'M3 6h6l2 2h10v11H3z',
    food: 'M7 3v8M5 3v5a2 2 0 0 0 4 0V3M7 11v10M17 3c-2 2-3 5-3 8h3v10',
    belt: 'M3 10h18v4H3zM10 10l-3 9M14 10l3 9M10 10h4v4h-4z', trophy: 'M8 4h8v5a4 4 0 0 1-8 0zM8 6H5a3 3 0 0 0 3 4M16 6h3a3 3 0 0 1-3 4M12 13v4M8 21h8M9 17h6',
    report: 'M6 3h9l4 4v14H6zM14 3v5h5M9 12h7M9 16h7M9 8h2', bell: 'M6 16V11a6 6 0 0 1 12 0v5l2 2H4zM10 20a2 2 0 0 0 4 0',
    sparkle: 'M12 3l1.8 5.2L19 10l-5.2 1.8L12 17l-1.8-5.2L5 10l5.2-1.8zM19 15l.8 2.2L22 18l-2.2.8L19 21l-.8-2.2L16 18l2.2-.8z',
    cart: 'M3 4h2l2.4 11h10.2L20 8H6.2M9 20a1 1 0 1 0 0-2 1 1 0 0 0 0 2zM17 20a1 1 0 1 0 0-2 1 1 0 0 0 0 2z',
    target: 'M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM12 7a5 5 0 1 0 0 10 5 5 0 0 0 0-10zM12 11a1 1 0 1 0 0 2 1 1 0 0 0 0-2z',
    box: 'M3 7l9-4 9 4v10l-9 4-9-4zM3 7l9 4 9-4M12 11v10', key: 'M15 4a5 5 0 1 0 0 10 5 5 0 0 0 0-10zM11.5 12.5L3 21M6 18l2 2M8 16l2 2',
    timer: 'M12 5a8 8 0 1 0 0 16 8 8 0 0 0 0-16zM12 9v4l2 2M10 2h4'
  };
  const icon = (n, cls) => `<svg class="ic ${cls || ''}" viewBox="0 0 24 24" aria-hidden="true"><path d="${IC[n]}"/></svg>`;

  const MEALS = [
    { id: 'breakfast', label: 'Petit-déjeuner', share: 0.25 },
    { id: 'lunch', label: 'Déjeuner', share: 0.35 },
    { id: 'dinner', label: 'Dîner', share: 0.3 },
    { id: 'snack', label: 'Collations', share: 0.1 }
  ];
  const mealLabel = id => (MEALS.find(m => m.id === id) || MEALS[3]).label;

  const ACTIVITY_LEVELS = [
    [1.2, 'Sédentaire', 'Travail assis, peu ou pas de sport'],
    [1.375, 'Peu actif', 'Sport léger 1 à 3 fois par semaine'],
    [1.55, 'Actif', 'Sport modéré 3 à 5 fois par semaine'],
    [1.725, 'Très actif', 'Sport intense 6 à 7 fois par semaine'],
    [1.9, 'Extrêmement actif', 'Travail physique et entraînement quotidien']
  ];
  const FAST_PLANS = ['12:12', '14:10', '16:8', '18:6', '20:4', '23:1'];
  const FAST_STAGES = [
    [0, 'Digestion', 'Le corps utilise l\'énergie du dernier repas.'],
    [4, 'Baisse de la glycémie', 'Le taux de sucre sanguin redescend et se stabilise.'],
    [12, 'Mobilisation des graisses', 'Les réserves de glycogène diminuent, les graisses prennent le relais.'],
    [16, 'Cétose légère', 'Production de corps cétoniques, en général à partir de 16 h.'],
    [24, 'Jeûne prolongé', 'Au-delà de 24 h, demande l\'avis d\'un professionnel de santé.']
  ];

  /* ---------- Outils ---------- */
  const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
  const num = v => { const n = parseFloat(String(v == null ? '' : v).replace(',', '.').replace(/\s/g, '')); return isFinite(n) ? n : null; };
  const r0 = v => Math.round(v || 0);
  const fr = (v, d) => (v == null ? '–' : Number(v).toLocaleString('fr-FR', { maximumFractionDigits: d == null ? 1 : d, minimumFractionDigits: 0 }));
  const kcal = v => r0(v).toLocaleString('fr-FR');
  const uid = () => Date.now().toString(36) + Math.random().toString(36).slice(2, 7);
  const pad2 = n => String(n).padStart(2, '0');
  const dkey = d => d.getFullYear() + '-' + pad2(d.getMonth() + 1) + '-' + pad2(d.getDate());
  const pkey = k => { const [y, m, d] = k.split('-').map(Number); return new Date(y, m - 1, d); };
  const addDays = (k, n) => { const d = pkey(k); d.setDate(d.getDate() + n); return dkey(d); };
  const today = () => dkey(new Date());
  function dayLabel(k) {
    const t = today();
    if (k === t) return 'Aujourd\'hui';
    if (k === addDays(t, -1)) return 'Hier';
    if (k === addDays(t, 1)) return 'Demain';
    const s = pkey(k).toLocaleDateString('fr-FR', { weekday: 'long', day: 'numeric', month: 'long' });
    return s.charAt(0).toUpperCase() + s.slice(1);
  }
  function defaultMeal() {
    const h = new Date().getHours();
    return h < 10 ? 'breakfast' : h < 15 ? 'lunch' : h < 18 ? 'snack' : 'dinner';
  }
  function dur(ms) {
    const m = Math.max(0, Math.floor(ms / 60000));
    return Math.floor(m / 60) + ' h ' + pad2(m % 60);
  }

  /* ---------- État ---------- */
  function defaults() {
    return {
      v: 1,
      profile: { onboarded: false, name: '', sex: 'm', age: 30, height: 175, weight: 75, targetWeight: 70, activity: 1.375,
        goal: 'lose', pace: 0.5, weighIn: '', preset: 'balanced', split: { c: 50, p: 20, f: 30 }, kcalOverride: null,
        adaptive: true, exercisePct: 50, waterAuto: true, waterGoal: 2000, glass: 250, stepsGoal: 8000 },
      days: {}, weights: [], foods: [], recipes: [], off: {}, favs: [], recents: [],
      fasting: { plan: '16:8', active: null, history: [] },
      shopping: [], favRecipes: [], program: null, measures: [], lifts: [], planWeeks: [], planShop: {},
      settings: { theme: 'auto', accent: 'emerald', vivid: true, game: true, geminiKey: '', seenBelt: 'white', seenBadges: [],
        reminders: { on: false, meals: true, breakfast: '08:00', lunch: '12:30', dinner: '19:30', water: true, weigh: false, weighAt: '07:30', fastEnd: true,
          waterMode: 'interval', waterEvery: 2, waterFrom: '08:00', waterTo: '20:00', waterTimes: '10:30, 15:00, 17:30', waterOverProgram: false, preMeal: false, voice: false, voiceMode: 'title', weekly: true },
        scale: { hc: false, last: 0, pick: 'first', apps: [] } }
    };
  }
  function migrate(s) {
    const d = defaults();
    if (!s || typeof s !== 'object') return d;
    const out = Object.assign(d, s);
    out.profile = Object.assign(defaults().profile, s.profile || {});
    out.profile.split = Object.assign({ c: 50, p: 20, f: 30 }, (s.profile || {}).split || {});
    out.fasting = Object.assign(defaults().fasting, s.fasting || {});
    out.settings = Object.assign(defaults().settings, s.settings || {});
    out.settings.reminders = Object.assign(defaults().settings.reminders, (s.settings || {}).reminders || {});
    out.settings.scale = Object.assign(defaults().settings.scale, (s.settings || {}).scale || {});
    // Semaines importées : revérifiées comme à l'import (identifiant d'origine conservé).
    out.planWeeks = (Array.isArray(out.planWeeks) ? out.planWeeks : []).map(w => { const r = validateWeek(Object.assign({}, w, { format: 'calorys-semaine' })); return r.ok ? Object.assign(r.week, { id: String(w.id || r.week.id).replace(/[^a-z0-9]/gi, '').slice(0, 24) || r.week.id, imported: w.imported || r.week.imported }) : null; }).filter(Boolean);
    if (!out.planShop || typeof out.planShop !== 'object' || Array.isArray(out.planShop)) out.planShop = {};
    const okDate = x => x && /^\d{4}-\d{2}-\d{2}$/.test(x.date);
    out.measures = (Array.isArray(out.measures) ? out.measures : []).filter(okDate).sort((a, b) => (a.date < b.date ? -1 : 1));
    out.lifts = (Array.isArray(out.lifts) ? out.lifts : []).filter(l => okDate(l) && l.kg > 0 && l.reps > 0).map(l => Object.assign(l, { name: String(l.name || '').slice(0, 60), id: String(l.id || '').replace(/[^a-z0-9]/gi, '') }));
    // Données venues d'un fichier (sauvegarde, synchro) : on ne garde que des pesées bien formées.
    out.weights = (Array.isArray(out.weights) ? out.weights : []).filter(w => w && /^\d{4}-\d{2}-\d{2}$/.test(w.date) && typeof w.kg === 'number' && w.kg > 20 && w.kg < 400)
      .map(w => { if (w.src != null) w.src = String(w.src).slice(0, 40); return w; }).sort((a, b) => (a.date < b.date ? -1 : 1));
    if (!out.days || typeof out.days !== 'object' || Array.isArray(out.days)) out.days = {};
    for (const k of Object.keys(out.days)) if (!/^\d{4}-\d{2}-\d{2}$/.test(k)) delete out.days[k];
    // v1.0 -> v1.1 : "ajouter les calories des activités" (tout ou rien) devient un pourcentage (50 % conseillé).
    const sp = (s.profile || {});
    if (sp.exercisePct == null && sp.addExercise === false) out.profile.exercisePct = 0;
    if (sp.waterAuto == null && sp.waterGoal && sp.waterGoal !== 2000) out.profile.waterAuto = false;
    if (sp.preset == null && sp.split && (sp.split.c !== 50 || sp.split.p !== 20 || sp.split.f !== 30)) out.profile.preset = 'custom';
    delete out.profile.addExercise;
    return out;
  }

  let S = defaults();
  const ui = { tab: 'journal', date: today(), statsRange: 7, ob: null, obStep: 0 };
  let saveTimer = null;
  function save() {
    goalsMemo = null; gameMemo = null; clearTimeout(saveTimer);
    saveTimer = setTimeout(() => {
      Sync.stamp(S);
      // Navigateur : si le stockage est plein, on le dit au lieu de perdre les données en silence.
      if (P.save(S) === false && !ui.saveWarned) { ui.saveWarned = true; toast('Stockage du navigateur plein : fais une sauvegarde (Profil > Sauvegarder mes données).'); }
      if (Sync.hosting) Sync.hostOffer();
      pushWidget();
    }, 250);
  }

  /* Android : résumé du jour pour le widget d'écran d'accueil, et reprise des verres ajoutés depuis le widget. */
  function pushWidget() {
    if (!(window.CalorysNative && window.CalorysNative.setWidget) || !S.profile.onboarded) return;
    try {
      const keep = ui.date; ui.date = today(); goalsMemo = null;
      const g = goals(), t = dayTotals(today()), F = S.fasting, p = prog();
      ui.date = keep; goalsMemo = null;
      let info = '';
      if (!F.active && p && p.fasting) info = 'Repas de ' + p.fasting.eatStart + ' à ' + p.fasting.eatEnd;
      window.CalorysNative.setWidget(JSON.stringify({ date: today(), left: Math.round(g.kcal - t.eaten + credited(t)), goal: Math.round(g.kcal), water: Math.round(t.water), waterGoal: Math.round(g.water),
        glass: S.profile.glass, fastStart: F.active ? F.active.start : 0, fastGoalH: F.active ? parseInt(F.active.plan, 10) || 16 : 0, info }));
    } catch (e) { /* le widget est facultatif */ }
  }
  function takeWidgetWater() {
    if (!(window.CalorysNative && window.CalorysNative.takeWidgetWater) || !S.profile.onboarded) return;
    let o = null;
    try { o = JSON.parse(window.CalorysNative.takeWidgetWater() || 'null'); } catch (e) { /* ignore */ }
    if (!o || !(o.ml > 0) || !/^\d{4}-\d{2}-\d{2}$/.test(o.date) || o.date > today()) return;
    const d = dayMut(o.date); d.water = (d.water || 0) + Math.min(6000, Math.round(o.ml));
    save(); render();
  }
  function emptyDay() { return { meals: { breakfast: [], lunch: [], dinner: [], snack: [] }, water: 0, acts: [], steps: 0 }; }
  function dayGet(k) { return S.days[k] || emptyDay(); }
  function dayMut(k) {
    if (!S.days[k]) S.days[k] = emptyDay();
    const d = S.days[k];
    for (const m of MEALS) if (!d.meals[m.id]) d.meals[m.id] = [];
    return d;
  }

  function currentWeight() {
    if (!S.weights.length) return S.profile.weight;
    return S.weights[S.weights.length - 1].kg;
  }
  /* Répartition des macros : preset Nutravyn ou répartition personnalisée. */
  function splitOf(p) {
    if (p.preset && p.preset !== 'custom' && E.PRESETS[p.preset]) return E.PRESETS[p.preset];
    return { p: p.split.p / 100, c: p.split.c / 100, f: p.split.f / 100 };
  }
  function intakeWindow(days) {
    const intake = {}, t = today();
    for (let i = 1; i <= days; i++) {
      const k = addDays(t, -i), tt = dayTotals(k);
      if (tt.count) intake[k] = tt.eaten;
    }
    return intake;
  }
  /* Objectif du jour : formule (Mifflin-St Jeor) ou dépense réelle mesurée (moteur adaptatif),
     puis cible selon l'objectif, bornée seulement en mode sèche. Mémorisé pendant un rendu. */
  /* Sueur estimée des séances et activités du jour (à boire en plus de la base). */
  function daySweat(d) {
    return (d.acts || []).reduce((n, a) => {
      if (a.sweat) return n + a.sweat;
      const act = N.ACTIVITIES.find(x => x.name === a.name);
      return n + (act && a.min ? E.sweatFromMet(act.met, a.min) : 0);
    }, 0);
  }
  let goalsMemo = null;
  /* Masse grasse récente (60 jours) d'une balance impédancemètre → masse maigre au poids actuel. */
  function bodyComp(force) {
    if (!force && S.profile.useComp === false) return null;
    const lim = addDays(today(), -60);
    for (let i = S.weights.length - 1; i >= 0; i--) {
      const x = S.weights[i];
      if (x.date < lim) break;
      if (x.fat != null) { const w = currentWeight(); return { fat: x.fat, lbm: Math.round(w * (1 - x.fat / 100) * 10) / 10, date: x.date }; }
    }
    return null;
  }
  /* Alerte : la masse maigre baisse nettement (≥ 1 kg et plus de 40 % de la perte, ou sans perte de poids). */
  /* Écart réel entre la dernière pesée et la précédente, et évolution de la tendance lissée sur la même période. */
  const sgn = v => { const r = Math.round(v * 10) / 10; return (r > 0 ? '+' : r < 0 ? '−' : '±') + fr(Math.abs(r)); };
  function weightChange() {
    const n = S.weights.length;
    if (n < 2) return null;
    const last = S.weights[n - 1], prev = S.weights[n - 2], tr = E.smooth(S.weights);
    return { last, prev, diff: last.kg - prev.kg, trend: tr[n - 1].kg, trendDiff: tr[n - 1].kg - tr[n - 2].kg };
  }
  /* Carte Poids du journal : gros chiffre, écart en pastille, mini-courbe, progression vers l'objectif, composition. */
  function weightCardHtml() {
    const W = S.weights, n = W.length, p = S.profile;
    const head = `<header class="meal-head"><span class="meal-ic weight">${icon('scale')}</span><div class="grow"><h3>Poids</h3><p class="muted">${n ? 'Pesée du ' + pkey(W[n - 1].date).toLocaleDateString('fr-FR', { weekday: 'long', day: 'numeric', month: 'long' }) : 'Aucune pesée pour l\'instant'}</p></div>
      <button class="add-btn" data-act="addWeight" aria-label="Ajouter une pesée">${icon('plus')}</button></header>`;
    if (!n) return `<section class="card wcard">${head}<p class="muted small">Pèse-toi le matin à jeun, ou importe les pesées de ta balance (Profil > Balance connectée).</p></section>`;
    const last = W[n - 1], c = weightChange(), gain = p.goal === 'gain';
    const good = d => (gain ? d > 0 : d < 0);
    const pill = c ? `<span class="wdelta ${Math.abs(c.diff) < 0.05 ? 'flat' : good(c.diff) ? 'good' : 'bad'}">${c.diff < -0.04 ? '▼' : c.diff > 0.04 ? '▲' : '='} ${sgn(c.diff)} kg</span><small class="wsince">depuis le ${pkey(c.prev.date).toLocaleDateString('fr-FR', { day: 'numeric', month: 'short' })}</small>` : '';
    // Mini-courbe : 14 dernières pesées (points) et tendance lissée (trait).
    const pts = W.slice(-14), tr = E.smooth(W).slice(-14);
    let spark = '';
    if (pts.length >= 2) {
      const xs = pts.map(w => pkey(w.date).getTime()), ys = pts.map(w => w.kg).concat(tr.map(t => t.kg));
      const x0 = Math.min(...xs), x1 = Math.max(...xs), lo = Math.min(...ys) - 0.3, hi = Math.max(...ys) + 0.3;
      const X = t => 4 + (x1 > x0 ? (t - x0) / (x1 - x0) : 1) * 112, Y = v => 40 - (v - lo) / (hi - lo) * 34;
      // Trait plein : les pesées ; pointillés : la tendance lissée.
      const raw = pts.map((w, i) => (i ? 'L' : 'M') + X(xs[i]).toFixed(1) + ' ' + Y(w.kg).toFixed(1)).join(' ');
      const trend = tr.map((t, i) => (i ? 'L' : 'M') + X(pkey(t.date).getTime()).toFixed(1) + ' ' + Y(t.kg).toFixed(1)).join(' ');
      spark = `<svg class="wspark" viewBox="0 0 120 44" aria-hidden="true"><defs><linearGradient id="wg" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="var(--weight)" stop-opacity=".30"/><stop offset="1" stop-color="var(--weight)" stop-opacity="0"/></linearGradient></defs>
        <path d="${raw} L${X(x1).toFixed(1)} 44 L${X(x0).toFixed(1)} 44 Z" fill="url(#wg)"/>
        <path d="${trend}" fill="none" stroke="var(--muted)" stroke-width="1.3" stroke-dasharray="3 3" opacity=".7"/>
        <path d="${raw}" fill="none" stroke="var(--weight)" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/>
        ${pts.map((w, i) => `<circle cx="${X(xs[i]).toFixed(1)}" cy="${Y(w.kg).toFixed(1)}" r="${i === pts.length - 1 ? 3.4 : 1.8}" class="${i === pts.length - 1 ? 'last' : ''}"/>`).join('')}</svg>`;
    }
    // Progression : de la première pesée vers l'objectif.
    const start = W[0].kg, target = p.targetWeight, total = target - start, done = last.kg - start;
    let prog = '';
    if (target && Math.abs(total) >= 0.5 && p.goal !== 'maintain') {
      const pct = Math.max(0, Math.min(100, done / total * 100));
      prog = `<div class="wprog"><div class="wbar"><i style="width:${pct.toFixed(1)}%"></i></div>
        <div class="wprog-l"><span><b>${sgn(done)} kg</b> depuis le ${pkey(W[0].date).toLocaleDateString('fr-FR', { day: 'numeric', month: 'short' })}</span><span><b>${Math.round(pct)} %</b> · reste ${fr(Math.abs(Math.round((target - last.kg) * 10) / 10))} kg → ${fr(target)}</span></div></div>`;
    }
    const chips = [];
    if (n > 2 && c) chips.push(`<span class="wchip" data-act="compGo" data-m="kg" role="button">Tendance <b>${fr(Math.round(c.trend * 10) / 10)} kg</b> <em class="${Math.abs(c.trendDiff) < 0.05 ? '' : good(c.trendDiff) ? 'g' : 'b'}">${sgn(c.trendDiff)}</em></span>`);
    if (last.fat != null) chips.push(`<button class="wchip" data-act="compGo" data-m="fat">Masse grasse <b>${fr(last.fat)} %</b></button>`);
    if (last.muscle != null) chips.push(`<button class="wchip" data-act="compGo" data-m="muscle">Muscle <b>${fr(last.muscle)} kg</b></button>`);
    if (p.height) chips.push(`<span class="wchip">IMC <b>${fr(N.bmi(last.kg, p.height))}</b></span>`);
    if (last.src) chips.push(`<span class="wchip src">${esc(last.src)}</span>`);
    const a = leanAlert();
    return `<section class="card wcard">${head}
      <div class="wmain"><div><div class="wbig">${last.kg.toLocaleString('fr-FR', { minimumFractionDigits: 1, maximumFractionDigits: 1 })}<span>kg</span></div><div class="wpill">${pill}</div></div>${spark}</div>
      ${prog}${chips.length ? `<div class="wchips">${chips.join('')}</div>` : ''}
      ${a ? `<p class="target-note">${icon('info')}<span>${esc(a.text)}</span></p>` : ''}</section>`;
  }
  const hasCompData = () => S.weights.some(w => w.fat != null && w.date >= addDays(today(), -60));
  function leanAlert() {
    const t = E.leanTrend(S.weights, today());
    if (!t || t.leanDrop < 1 || (t.weightLoss > 0 && t.share < 0.4)) return null;
    const prot = goals().p;
    return Object.assign(t, { text: 'Ta masse maigre baisse : −' + fr(t.leanDrop) + ' kg en ' + Math.round(t.weeks) + ' semaines' +
      (t.weightLoss <= 0 ? ' sans perte de poids' : t.share >= 0.95 ? ', presque toute ta perte de poids' : ', soit ' + Math.round(t.share * 100) + ' % de ta perte de poids') +
      '. Pour garder ton muscle : atteins bien tes ' + prot + ' g de protéines par jour, garde la musculation 2 à 3 fois par semaine' +
      (S.profile.goal !== 'maintain' && S.profile.pace > 0.5 ? ' et ralentis à 0,5 kg par semaine' : '') + '. (Les balances varient avec l\'hydratation : confirme sur plusieurs pesées le matin à jeun.)' });
  }
  function goals() {
    if (goalsMemo) return goalsMemo;
    const p = S.profile, w = currentWeight(), comp = bodyComp();
    const b = comp ? E.katch(comp.lbm) : E.bmr(p.sex, w, p.height, p.age), theo = b * p.activity;
    const since = addDays(today(), -28);
    const ad = E.adaptive(p, intakeWindow(28), S.weights.filter(x => x.date >= since), w, theo, b);
    const expenditure = p.adaptive && ad.reliable ? ad.measured : theo;
    const cut = p.goal === 'cut' && p.weighIn ? E.cutPlan(p, w, expenditure, b) : null;
    const rate = p.goal === 'maintain' ? 0 : p.pace;
    const calc = cut ? cut.target : E.dailyTarget(expenditure, p.goal, rate, p.sex, b);
    const ov = S.program ? window.Program.override(S.program.p, pkey(ui.date)) : null;
    const k = ov && ov.kcal ? ov.kcal : p.kcalOverride || calc;
    const m = E.macros(k, splitOf(p), w, p.goal === 'cut' ? 1.8 : 0, comp && comp.lbm, p.goal);
    const sweat = daySweat(dayGet(ui.date));
    const water = p.waterAuto ? E.waterGoalMl(p.sex, w, sweat) : p.waterGoal;
    const info = E.describe(k, expenditure, b, cut ? Math.min(cut.required, cut.safe) : rate, w);
    goalsMemo = { kcal: k, calc, comp, bmr: Math.round(b), tdee: Math.round(theo), expenditure: Math.round(expenditure),
      p: m.p, c: m.c, f: m.f, water, adaptive: ad, cut, info: p.kcalOverride || (ov && ov.kcal) ? Object.assign({}, info, { note: null }) : info };
    return goalsMemo;
  }

  function dayTotals(k) {
    const d = dayGet(k);
    const all = [];
    for (const m of MEALS) for (const e of d.meals[m.id] || []) all.push(e.n);
    const n = N.sumNutrients(all);
    const w = currentWeight();
    const actK = (d.acts || []).reduce((a, x) => a + x.kcal, 0) + (d.steps ? N.stepsKcal(d.steps, w) : 0);
    return { n, eaten: n.e, burned: actK, count: all.length, water: d.water || 0 };
  }
  /* Calories d'activité rendues à l'objectif : 50 % par défaut (les estimations de dépense sont généreuses). */
  const credited = t => Math.round(t.burned * (S.profile.exercisePct || 0) / 100);

  /* ---------- Aliments ---------- */
  /* Aliments courants de Nutravyn (noms usuels, valeurs pour 100 g) et ses 72 recettes. */
  const BASE = new Map();
  for (const [id, name, cat, e, pr, c, f] of NV.foods) {
    const per100 = {}; for (const k of N.NKEYS) per100[k] = null;
    Object.assign(per100, { e, p: pr, c, f });
    BASE.set('n:' + id, { key: 'n:' + id, name, group: NV.cats[cat], per100, src: 'base' });
  }
  const BASE_LIST = Array.from(BASE.values());
  function nvRecipeFood(r) {
    const tg = r.items.reduce((a, [, g]) => a + g, 0) || 1;
    const tot = N.sumNutrients(r.items.map(([id, g]) => { const f = BASE.get('n:' + id); return f ? N.forGrams(f.per100, g) : null; }));
    const per100 = {}; for (const k of N.NKEYS) per100[k] = tot[k] ? Math.round(tot[k] * 100 / tg * 100) / 100 : (k === 'e' || k === 'p' || k === 'c' || k === 'f' ? 0 : null);
    return { key: 'nr:' + r.id, name: r.name, brand: 'Recette Calorys', per100, src: 'nvrecipe', nv: r,
      portions: [{ l: 'portion (1/' + r.servings + ')', g: Math.round(tg / r.servings) }] };
  }
  const NV_RECIPES = new Map(NV.recipes.map(r => [r.id, r]));
  const NV_RECIPE_FOODS = NV.recipes.map(nvRecipeFood);
  const tempFoods = new Map(); // résultats catalogue / en ligne affichés, avant mise en cache
  function recipeFood(r) {
    const tg = r.items.reduce((a, i) => a + i.g, 0) || 1;
    const tot = N.sumNutrients(r.items.map(i => N.forGrams(i.per100, i.g)));
    const per100 = {};
    for (const k of N.NKEYS) per100[k] = Math.round(tot[k] * 100 / tg * 100) / 100;
    return { key: 'r:' + r.id, name: r.name, brand: 'Recette', per100, src: 'recipe',
      portions: [{ l: 'portion (1/' + r.servings + ')', g: Math.round(tg / r.servings) }], recipe: r };
  }
  function foodByKey(key) {
    if (!key) return null;
    const t = key.slice(0, 2), id = key.slice(2);
    if (t === 'c:') return N.ciqual.get(key) || null;
    if (t === 'u:') { const f = S.foods.find(x => x.id === id); return f ? Object.assign({ key, src: 'custom' }, f) : null; }
    if (t === 'o:') return S.off[id] || tempFoods.get(key) || null;
    if (t === 'r:') { const r = S.recipes.find(x => x.id === id); return r ? recipeFood(r) : null; }
    if (t === 'n:') return BASE.get(key) || null;
    if (key.startsWith('nr:')) { const r = NV_RECIPES.get(+key.slice(3)); return r ? nvRecipeFood(r) : null; }
    if (key.startsWith('pl:')) return planFoodObj(key.slice(3)) || null;
    return tempFoods.get(key) || null;
  }
  function extraFoods() {
    return S.foods.map(f => Object.assign({ key: 'u:' + f.id, src: 'custom' }, f))
      .concat(Object.values(S.off))
      .concat(S.recipes.map(recipeFood))
      .concat(BASE_LIST)
      .concat(NV_RECIPE_FOODS);
  }
  function foodSub(f) {
    const parts = [];
    if (f.brand) parts.push(f.brand);
    else if (f.src === 'ciqual') parts.push(f.group);
    else if (f.src === 'custom') parts.push('Mon aliment');
    else if (f.src === 'base') parts.push('Aliment courant');
    if (f.per100 && f.per100.e != null) parts.push(kcal(f.per100.e) + ' kcal / 100 g');
    return parts.join(' · ');
  }
  function lastGrams(key) {
    const r = S.recents.find(x => x.key === key);
    if (r) return r.g;
    const f = foodByKey(key);
    const p = f ? N.portionsFor(f) : [];
    return p.length ? p[0].g : 100;
  }
  function pushRecent(key, g) {
    S.recents = [{ key, g, t: Date.now() }].concat(S.recents.filter(x => x.key !== key)).slice(0, 60);
  }
  function boost(key) {
    let b = 0;
    if (S.favs.includes(key)) b += 90;
    const i = S.recents.findIndex(x => x.key === key);
    if (i >= 0) b += 70 - i;
    return b;
  }
  function makeEntry(food, grams, extra) {
    return Object.assign({ id: uid(), key: food.key, name: food.name, brand: food.brand || '', g: grams,
      n: N.forGrams(food.per100, grams) }, extra || {});
  }
  function logFood(food, grams, meal, day) {
    const d = dayMut(day || ui.date);
    d.meals[meal].push(makeEntry(food, grams));
    pushRecent(food.key, grams);
    save();
    P.vibrate(12);
  }

  /* ---------- Gamification (Nutravyn) : recalculée depuis l'historique ---------- */
  let gameMemo = null;
  function game() {
    if (gameMemo) return gameMemo;
    const keys = Object.keys(S.days).sort();
    const fasts = {};
    for (const f of S.fasting.history) if (f.end - f.start >= f.goalH * 3600000) { const k = dkey(new Date(f.end)); fasts[k] = (fasts[k] || 0) + 1; }
    const weighed = new Set(S.weights.map(w => w.date));
    const all = new Set(keys.concat(Object.keys(fasts), Array.from(weighed)));
    const g = goals();
    const days = Array.from(all).sort().map(k => {
      const d = dayGet(k), t = dayTotals(k);
      const meals = MEALS.filter(m => (d.meals[m.id] || []).length).length;
      const photos = MEALS.reduce((a, m) => a + (d.meals[m.id] || []).filter(e => e.ai).length, 0);
      return { date: k, meals, kcal: t.eaten, protein: t.n.p, water: t.water, trainings: (d.acts || []).length,
        weighed: weighed.has(k), fastsDone: fasts[k] || 0, photos };
    });
    const trend = E.smooth(S.weights);
    const loss = trend.length ? Math.max(0, trend[0].kg - Math.min(...trend.map(x => x.kg))) : 0;
    const p = S.profile;
    const cutDone = p.goal === 'cut' && p.weighIn && p.weighIn <= today() && S.weights.some(w => w.date === p.weighIn && w.kg <= p.targetWeight);
    gameMemo = E.game(days, () => ({ kcal: g.kcal, p: g.p, water: g.water }), S.weights.length, loss, cutDone);
    return gameMemo;
  }
  /* Félicitations quand une ceinture ou un badge vient d'être gagné. */
  function celebrate() {
    if (!S.settings.game || !S.profile.onboarded) return;
    const gm = game(), st = S.settings;
    const newBadges = Array.from(gm.badges).filter(b => !st.seenBadges.includes(b));
    const beltIdx = E.BELTS.findIndex(b => b.id === gm.belt.id), seenIdx = E.BELTS.findIndex(b => b.id === st.seenBelt);
    if (beltIdx > seenIdx) {
      st.seenBelt = gm.belt.id; save();
      if (st.accent === 'belt') applyTheme();
      setTimeout(() => toast('Nouvelle ceinture : ' + gm.belt.label + ' !', { label: 'Voir', fn: openProgress }), 400);
    } else if (beltIdx < seenIdx) { st.seenBelt = gm.belt.id; save(); }
    if (newBadges.length) {
      st.seenBadges = st.seenBadges.concat(newBadges); save();
      const b = E.BADGES.find(x => x.code === newBadges[0]);
      if (beltIdx <= seenIdx && b) setTimeout(() => toast('Badge débloqué : ' + b.label, { label: 'Voir', fn: openProgress }), 400);
    }
  }

  /* ---------- Feuilles (fenêtres modales) ---------- */
  const sheets = [];
  function openSheet(render, opts) {
    opts = opts || {};
    const wrap = document.createElement('div');
    wrap.className = 'sheet-wrap' + (opts.full ? ' full' : '');
    wrap.innerHTML = '<div class="backdrop"></div><section class="sheet" role="dialog" aria-modal="true"></section>';
    const sheet = { wrap, el: wrap.querySelector('.sheet'), render, opts, data: opts.data || {} };
    sheet.refresh = () => { sheet.el.innerHTML = sheet.render(sheet); if (opts.mount) opts.mount(sheet); };
    wrap.querySelector('.backdrop').addEventListener('click', () => closeSheet(sheet));
    $('#sheets').appendChild(wrap);
    sheets.push(sheet);
    sheet.refresh();
    requestAnimationFrame(() => wrap.classList.add('open'));
    const f = sheet.el.querySelector('[autofocus]');
    if (f && !matchMedia('(pointer: coarse)').matches) setTimeout(() => f.focus(), 60);
    return sheet;
  }
  function closeSheet(sheet) {
    sheet = sheet || sheets[sheets.length - 1];
    if (!sheet) return;
    const i = sheets.indexOf(sheet);
    if (i >= 0) sheets.splice(i, 1);
    if (sheet.opts.onClose) sheet.opts.onClose(sheet);
    sheet.wrap.classList.remove('open');
    setTimeout(() => sheet.wrap.remove(), 220);
  }
  function topSheet() { return sheets[sheets.length - 1]; }
  const sheetHead = (title, sub) => `<header class="sheet-head"><div><h2>${title}</h2>${sub ? `<p class="muted">${sub}</p>` : ''}</div>
    <button class="icon-btn" data-act="close" aria-label="Fermer">${icon('close')}</button></header>`;

  function confirmBox(msg, ok, danger) {
    return new Promise(res => {
      let done = false;
      const s = openSheet(() => `<div class="confirm"><p>${msg}</p><div class="row gap">
        <button class="btn ghost grow" data-act="cfNo">Annuler</button>
        <button class="btn grow ${danger ? 'danger' : ''}" data-act="cfYes">${ok || 'Confirmer'}</button></div></div>`,
      { onClose: () => { if (!done) res(false); } });
      s.data.resolve = v => { done = true; res(v); closeSheet(s); };
    });
  }

  let toastTimer = null;
  function toast(msg, action) {
    const t = $('#toast');
    t.innerHTML = `<span>${esc(msg)}</span>` + (action ? `<button data-act="toastAction">${esc(action.label)}</button>` : '');
    t._action = action ? action.fn : null;
    t.classList.add('show');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => t.classList.remove('show'), action ? 5000 : 2600);
  }

  /* ---------- Rendu principal ---------- */
  function render() {
    goalsMemo = null; gameMemo = null;
    const view = $('#view');
    document.body.classList.toggle('onboarding', !S.profile.onboarded);
    if (!S.profile.onboarded) { view.innerHTML = renderOnboarding(); return; }
    document.querySelectorAll('#tabbar [data-tab]').forEach(b => b.classList.toggle('active', b.dataset.tab === ui.tab));
    const fn = { journal: renderJournal, fasting: renderFasting, recipes: renderRecipes, stats: renderStats, profile: renderProfile }[ui.tab];
    view.innerHTML = fn();
    celebrate();
    for (const s of sheets) if (s.opts.live) s.refresh();
  }

  /* ---------- Journal ---------- */
  function renderJournal() {
    const g = goals(), t = dayTotals(ui.date), d = dayGet(ui.date);
    const burned = credited(t);
    const left = g.kcal - t.eaten + burned;
    const pct = t.eaten / (g.kcal + burned || 1);
    const macro = (k, label, cls) => {
      const v = t.n[k], goal = g[k];
      return `<div class="macro ${cls}"><div class="macro-top"><span>${label}</span><span><b>${r0(v)}</b> / ${goal} g</span></div>
        <div class="bar"><i style="width:${Math.min(100, v / goal * 100)}%"></i></div></div>`;
    };
    let h = `<div class="topbar"><button class="icon-btn" data-act="day" data-n="-1" aria-label="Jour précédent">${icon('chevL')}</button>
      <label class="day-label"><span>${dayLabel(ui.date)}</span><input type="date" value="${ui.date}" data-act="pickDay" aria-label="Choisir une date"></label>
      <button class="icon-btn" data-act="day" data-n="1" aria-label="Jour suivant">${icon('chevR')}</button>
      <button class="icon-btn" data-act="report" aria-label="Rapport du jour" title="Rapport du jour">${icon('report')}</button></div>`;
    if (S.settings.game) {
      const gm = game();
      h += `<button class="belt-bar" data-act="progress" style="--belt:${gm.belt.color}">
        <span class="belt-chip">${icon('belt')}</span>
        <span class="grow"><b>Ceinture ${gm.belt.label.toLowerCase()}</b><span class="muted">${gm.next ? kcal(gm.toNext) + ' XP avant la ' + gm.next.label.toLowerCase() : 'Grade maximum atteint'}</span>
        <i class="belt-prog"><i style="width:${Math.round(gm.progress * 100)}%"></i></i></span>
        <span class="streak">${icon('flame')}<b>${gm.streak}</b></span></button>`;
    }
    h += weekBanner();
    h += programCard();
    if (g.cut) h += cutCard(g);
    h += `<section class="card summary">
      <div class="sum-side"><b>${kcal(t.eaten)}</b><span>mangées</span></div>
      <div class="sum-ring ${left < 0 ? 'over' : ''}">${C.ring(pct, 168, 14)}<div class="ring-center"><b>${kcal(Math.abs(left))}</b><span>${left < 0 ? 'en trop' : 'restantes'}</span></div></div>
      <div class="sum-side"><b>${kcal(t.burned)}</b><span>brûlées${t.burned && S.profile.exercisePct < 100 ? ` (${S.profile.exercisePct} % rendues)` : ''}</span></div>
      <div class="macros">${macro('c', 'Glucides', 'carb')}${macro('p', 'Protéines', 'prot')}${macro('f', 'Lipides', 'fat')}</div>
      ${g.info.note ? `<p class="target-note">${icon('info')}<span>${esc(g.info.note)}</span></p>` : ''}
      ${left >= 80 && t.count ? `<button class="sugg-btn" data-act="suggest">${icon('sparkle')}Que manger avec ce qu'il me reste ?</button>` : ''}
    </section>`;
    if (!t.count && ui.date >= today()) h += `<button class="plan-banner" data-act="plan">${icon('recipe')}<span class="grow"><b>Pas d'idée ? Suis la journée type</b><span>Repas calculés pour ton objectif, liste de courses à moins de 40 € par semaine</span></span>${icon('chevR')}</button>`;
    for (const m of MEALS) {
      const list = d.meals[m.id] || [];
      const mk = list.reduce((a, e) => a + (e.n.e || 0), 0);
      const yest = (dayGet(addDays(ui.date, -1)).meals[m.id] || []).length;
      const share = mealShare(m);
      if (!share && !list.length) {
        h += `<section class="card meal off"><header class="meal-head"><span class="meal-ic ${m.id}">${icon(m.id)}</span>
          <div class="grow"><h3>${m.label}</h3><p class="muted">Pas prévu dans ton programme</p></div>
          <button class="icon-btn" data-act="addFood" data-meal="${m.id}" aria-label="Ajouter quand même">${icon('plus')}</button></header></section>`;
        continue;
      }
      h += `<section class="card meal"><header class="meal-head">
        <span class="meal-ic ${m.id}">${icon(m.id)}</span>
        <div class="grow"><h3>${m.label}</h3><p class="muted">${kcal(mk)} / ${kcal(g.kcal * share)} kcal</p></div>
        ${!list.length && yest ? `<button class="chip" data-act="copyMeal" data-meal="${m.id}" title="Reprendre le repas de la veille">${icon('copy')}Comme hier</button>` : ''}
        <button class="add-btn" data-act="addFood" data-meal="${m.id}" aria-label="Ajouter au ${m.label}">${icon('plus')}</button></header>`;
      if (list.length) {
        h += '<ul class="entries">' + list.map(e => `<li data-act="editEntry" data-meal="${m.id}" data-id="${e.id}">${e.key && e.key.startsWith('o:') ? pimg(foodByKey(e.key), 100) : ''}
          <div class="grow"><b>${esc(e.name)}</b><span class="muted">${entryQty(e)}${e.brand ? ' · ' + esc(e.brand) : ''}</span></div>
          <span class="kc">${kcal(e.n.e)}</span></li>`).join('') + '</ul>';
      }
      h += '</section>';
    }
    const glass = S.profile.glass, wg = g.water;
    const nG = Math.max(1, Math.ceil(wg / glass)), filled = Math.floor(t.water / glass);
    let cups = '';
    for (let i = 0; i < Math.max(nG, filled + 1); i++) cups += `<button class="cup ${i < filled ? 'full' : ''}" data-act="cup" data-i="${i}" aria-label="Verre ${i + 1}">${icon('drop')}</button>`;
    h += `<section class="card water"><header class="meal-head"><span class="meal-ic water">${icon('drop')}</span>
      <div class="grow"><h3>Eau</h3><p class="muted">${fr(t.water / 1000, 2)} / ${fr(wg / 1000, 2)} L${S.profile.waterAuto ? (daySweat(d) ? ' · dont ' + fr(Math.round(daySweat(d) / 50) * 50 / 1000, 2) + ' L pour tes séances' : ' · objectif auto') : ''}</p></div>
      <button class="icon-btn" data-act="water" data-n="-1" aria-label="Retirer un verre">${icon('minus')}</button>
      <button class="add-btn" data-act="water" data-n="1" aria-label="Ajouter un verre">${icon('plus')}</button></header>
      <div class="cups">${cups}</div>${waterPlanHtml(d)}</section>`;
    const w = currentWeight();
    h += `<section class="card"><header class="meal-head"><span class="meal-ic act">${icon('run')}</span>
      <div class="grow"><h3>Séances et activités</h3><p class="muted">${kcal(t.burned)} kcal brûlées · ${kcal(burned)} rendues à l'objectif</p></div>
      <button class="add-btn" data-act="addActivity" aria-label="Ajouter une activité">${icon('plus')}</button></header>
      <ul class="entries">${(d.acts || []).map(a => `<li data-act="editActivity" data-id="${a.id}"><div class="grow"><b>${esc(a.name)}</b><span class="muted">${a.min ? a.min + ' min' : 'saisie manuelle'}${a.rpe ? ' · RPE ' + a.rpe + '/10' : ''}${a.sweat ? ' · ≈ ' + fr(a.sweat / 1000, 1) + ' L de sueur' : ''}${actSteps(a) ? ' · ≈ ' + actSteps(a).toLocaleString('fr-FR') + ' pas' : ''}</span></div><span class="kc">${kcal(a.kcal)}</span></li>`).join('')}
      <li class="steps"><div class="grow"><b>Pas</b><span class="muted">${stepsLine(d, w)}</span></div>
      <input class="steps-input" inputmode="numeric" data-act="steps" value="${d.steps || ''}" placeholder="0" aria-label="Nombre de pas"></li></ul></section>`;
    h += weightCardHtml();
    h += `<p class="foot muted">Nutriments : ${esc(N.source)}</p>`;
    return h;
  }
  /* Pas estimés d'une activité de marche ou de course (taille actuelle du profil). */
  const actSteps = a => (a.min ? N.activitySteps(a.name, a.min, S.profile.height) : 0);
  function stepsLine(d, w) {
    const est = (d.acts || []).reduce((n, a) => n + actSteps(a), 0);
    const total = (d.steps || 0) + est, goal = S.profile.stepsGoal;
    let t = (est ? total.toLocaleString('fr-FR') + ' / ' : 'objectif ') + goal.toLocaleString('fr-FR');
    if (est) t += ' · dont ≈ ' + est.toLocaleString('fr-FR') + ' estimés (marche, course)';
    if (d.steps) t += ' · ' + kcal(N.stepsKcal(d.steps, w)) + ' kcal';
    if (total >= goal) t += ' · objectif atteint';
    return t;
  }
  function cutCard(g) {
    const c = g.cut, p = S.profile;
    const cls = { ontrack: 'ok', tight: 'warn', unrealistic: 'bad', done: 'ok' }[c.status];
    return `<button class="card cut-card ${cls}" data-act="cutInfo"><div class="cut-days"><b>J-${c.days}</b><span>pesée</span></div>
      <div class="grow"><b>${c.toLose > 0 ? fr(c.toLose) + ' kg à perdre pour ' + fr(p.targetWeight) + ' kg' : 'Dans la catégorie'}</b>
      <span class="muted">${esc(c.message)}</span></div>${icon('chevR', 'chev')}</button>`;
  }
  function entryQty(e) {
    if (e.key === 'q') return 'ajout rapide';
    if (e.pl) return fr(e.pc) + ' × ' + esc(e.pl) + ' (' + fr(e.g, 0) + ' g)';
    return fr(e.g, 0) + ' g';
  }

  /* ---------- Ajout d'aliments ---------- */
  function openAddFood(meal, opts) {
    opts = opts || {};
    const mode = opts.pick ? 'pick' : 'log';
    return openSheet(s => {
      const q = s.data.q || '';
      let h = `<header class="sheet-head search-head">
        <div class="grow">${mode === 'log' ? `<select class="meal-select" data-act="setMeal" aria-label="Repas">${MEALS.map(m => `<option value="${m.id}" ${m.id === s.data.meal ? 'selected' : ''}>${m.label}</option>`).join('')}</select>` : '<h2>Ajouter un ingrédient</h2>'}</div>
        <button class="icon-btn" data-act="close" aria-label="Fermer">${icon('close')}</button></header>
        <div class="search">${icon('search')}<input type="search" id="foodQ" placeholder="Rechercher un aliment…" value="${esc(q)}" autofocus autocomplete="off" aria-label="Rechercher un aliment"></div>
        <div class="quick-actions">
          <button class="qa" data-act="scan">${icon('barcode')}<span>Scanner</span></button>
          ${mode === 'log' ? `<button class="qa" data-act="photoAi">${icon('sparkle')}<span>Photo IA</span></button>` : ''}
          ${mode === 'log' ? `<button class="qa" data-act="quickAdd">${icon('bolt')}<span>Ajout rapide</span></button>` : ''}
          <button class="qa" data-act="newFood">${icon('edit')}<span>Créer un aliment</span></button>
          <button class="qa" data-act="labelAi">${icon('report')}<span>Étiquette IA</span></button>
          ${mode === 'log' ? `<button class="qa" data-act="newRecipe">${icon('recipe')}<span>Recette</span></button>` : ''}
        </div><div class="results" id="results"></div>`;
      return h;
    }, {
      full: true,
      data: { meal: meal || defaultMeal(), q: '', tab: 'recent', mode, pick: opts.pick },
      mount: s => {
        const inp = $('#foodQ', s.el);
        inp.addEventListener('input', () => { s.data.q = inp.value; s.data.offRes = null; renderResults(s); });
        inp.addEventListener('keydown', e => {
          if (e.key === 'Enter') { const first = $('.results [data-act="openFood"]', s.el); if (first) first.click(); }
        });
        renderResults(s);
      }
    });
  }
  /* Photo du produit (en ligne, Open Food Facts), masquée sans connexion. */
  function pimg(f, size, cls) {
    const u = N.productImage(f, size);
    if (!u) return '';
    return `<img class="${cls || 'pimg'}" src="${esc(u.src)}" alt="" loading="lazy" decoding="async" referrerpolicy="no-referrer" data-rm>`;
  }
  function resultRow(f, s) {
    const plus = s.data.mode === 'log' ? `<button class="add-btn sm" data-act="quickLog" data-key="${esc(f.key)}" aria-label="Ajouter directement">${icon('plus')}</button>` : '';
    const ns = f.nutriscore ? `<i class="ns ns-${f.nutriscore}" title="Nutri-Score ${f.nutriscore.toUpperCase()}">${f.nutriscore.toUpperCase()}</i>` : '';
    return `<li>${pimg(f, 100)}<button class="res" data-act="openFood" data-key="${esc(f.key)}"><b>${esc(f.name)}</b><span class="muted">${ns}${esc(foodSub(f))}</span></button>${plus}</li>`;
  }
  /* Bloc "produits de marque" : catalogue hors ligne s'il est installé, sinon invitation à l'installer. */
  function catalogBlock(s, q) {
    const st = CAT.status();
    if (st.state === 'ready') {
      if (s.data.catQ !== q) {
        s.data.catQ = q; s.data.catRes = null;
        CAT.search(q, 30).then(list => {
          if (s.data.catQ !== q) return;
          list.forEach(f => tempFoods.set(f.key, f));
          s.data.catRes = list; renderResults(s);
        }).catch(() => { s.data.catRes = []; renderResults(s); });
      }
      if (!s.data.catRes) return `<h4 class="sec">Produits de marque</h4><p class="empty">Recherche dans ${st.count.toLocaleString('fr-FR')} produits…</p>`;
      return `<h4 class="sec">Produits de marque (${st.count.toLocaleString('fr-FR')} hors ligne)</h4>` +
        (s.data.catRes.length ? `<ul class="res-list">${s.data.catRes.map(f => resultRow(f, s)).join('')}</ul>` : '<p class="empty">Aucun produit de marque trouvé.</p>');
    }
    if (st.state === 'downloading') return `<p class="cat-hint">${icon('box')}<span>Installation du catalogue : ${Math.round(st.progress * 100)} %</span></p>`;
    if (!st.available) return '';
    return `<button class="cat-hint" data-act="catalog">${icon('box')}<span><b>Installer le catalogue de ${st.count.toLocaleString('fr-FR')} produits de marque</b><br>Recherche et scan sans connexion (${st.sizeMb} Mo à télécharger une fois)</span></button>`;
  }
  function renderResults(s) {
    const box = $('#results', s.el);
    if (!box) return;
    const q = (s.data.q || '').trim();
    let h = '';
    if (q) {
      const list = N.search(q, extraFoods(), boost).slice(0, 40);
      h += list.length ? `<ul class="res-list">${list.map(f => resultRow(f, s)).join('')}</ul>` : `<p class="empty">Aucun aliment générique trouvé.</p>`;
      h += catalogBlock(s, q);
      if (s.data.offRes) {
        h += `<h4 class="sec">Open Food Facts</h4>` + (s.data.offRes.length ? `<ul class="res-list">${s.data.offRes.map(f => resultRow(f, s)).join('')}</ul>` : '<p class="empty">Aucun produit trouvé en ligne.</p>');
      } else {
        h += `<button class="btn ghost wide" data-act="offSearch" ${s.data.offLoading ? 'disabled' : ''}>${icon('globe')}${s.data.offLoading ? 'Recherche en ligne…' : CAT.status().state === 'ready' ? 'Produit introuvable ? Chercher en ligne (Open Food Facts)' : 'Chercher les produits de marque (Open Food Facts, en ligne)'}</button>`;
      }
    } else {
      const tabs = [['recent', 'Récents'], ['fav', 'Favoris'], ['mine', 'Mes aliments'], ['recipes', 'Recettes']];
      h += `<div class="tabs">${tabs.map(([id, l]) => `<button class="${s.data.tab === id ? 'on' : ''}" data-act="resTab" data-tab="${id}">${l}</button>`).join('')}</div>`;
      let list = [];
      if (s.data.tab === 'recent') list = S.recents.map(r => foodByKey(r.key)).filter(Boolean);
      if (s.data.tab === 'fav') list = S.favs.map(foodByKey).filter(Boolean);
      if (s.data.tab === 'mine') list = S.foods.map(f => foodByKey('u:' + f.id)).concat(Object.values(S.off));
      if (s.data.tab === 'recipes') list = S.recipes.map(recipeFood).concat(S.favRecipes.map(id => foodByKey('nr:' + id)).filter(Boolean), NV_RECIPE_FOODS.filter(f => !S.favRecipes.includes(f.nv.id)));
      const empty = { recent: 'Les aliments que tu ajoutes apparaîtront ici.', fav: 'Touche l\'étoile d\'un aliment pour l\'ajouter aux favoris.',
        mine: 'Crée tes propres aliments ou scanne un code-barres.', recipes: 'Crée une recette pour l\'ajouter en une fois.' }[s.data.tab];
      h += list.length ? `<ul class="res-list">${list.map(f => resultRow(f, s)).join('')}</ul>` : `<p class="empty">${empty}</p>`;
    }
    box.innerHTML = h;
  }

  function openFood(food, opts) {
    opts = opts || {};
    const portions = N.portionsFor(food);
    const entry = opts.entry;
    let unit = 'g', count = opts.grams || lastGrams(food.key);
    if (entry && entry.pl) { const i = portions.findIndex(p => p.l === entry.pl); if (i >= 0) { unit = String(i); count = entry.pc; } }
    else if (entry) count = entry.g;
    else if (!opts.grams) {
      const r = S.recents.find(x => x.key === food.key);
      if (!r && portions.length) { unit = '0'; count = 1; }
    }
    return openSheet(s => {
      const grams = gramsOf(s);
      const n = N.forGrams(food.per100, grams);
      const fav = S.favs.includes(food.key);
      const rows = ['p', 'c', 'su', 'f', 'sa', 'fi', 'sl', 'ca', 'fe', 'mg', 'po', 'vc', 'vd', 'b12']
        .filter(k => food.per100[k] != null)
        .map(k => `<tr class="${N.NUTRIENTS[k].sub ? 'sub' : ''}"><td>${N.NUTRIENTS[k].label}</td><td>${fr(n[k], 2)} ${N.NUTRIENTS[k].unit}</td><td class="muted">${N.RDA[k] ? r0(n[k] / N.RDA[k] * 100) + ' %' : ''}</td></tr>`).join('');
      const tot = (n.p || 0) * 4 + (n.c || 0) * 4 + (n.f || 0) * 9 || 1;
      return sheetHead(esc(food.name), (food.nutriscore ? `<i class="ns ns-${food.nutriscore}">Nutri-Score ${food.nutriscore.toUpperCase()}</i> ` : '') + esc(foodSub(food)) + (food.qty ? ' · ' + esc(food.qty) : '')) + `
        ${pimg(food, 400, 'pimg-big')}
        <div class="food-hero">
          <div class="food-kcal"><b>${kcal(n.e)}</b><span>kcal</span></div>
          <div class="food-macros">
            <div class="fm carb"><b>${fr(n.c)} g</b><span>Glucides</span><i style="width:${(n.c || 0) * 400 / tot}%"></i></div>
            <div class="fm prot"><b>${fr(n.p)} g</b><span>Protéines</span><i style="width:${(n.p || 0) * 400 / tot}%"></i></div>
            <div class="fm fat"><b>${fr(n.f)} g</b><span>Lipides</span><i style="width:${(n.f || 0) * 900 / tot}%"></i></div>
          </div>
          <button class="icon-btn star ${fav ? 'on' : ''}" data-act="fav" aria-label="Favori">${icon('star')}</button>
        </div>
        <div class="qty">
          <input id="qtyN" inputmode="decimal" value="${fr(s.data.count, 2)}" aria-label="Quantité">
          <select id="qtyU" aria-label="Unité">
            <option value="g" ${s.data.unit === 'g' ? 'selected' : ''}>g / ml</option>
            ${portions.map((p, i) => `<option value="${i}" ${s.data.unit === String(i) ? 'selected' : ''}>${esc(p.l)} (${fr(p.g, 0)} g)</option>`).join('')}
          </select>
        </div>
        <div class="presets">${[50, 100, 150, 200, 250].map(v => `<button class="chip" data-act="preset" data-g="${v}">${v} g</button>`).join('')}</div>
        ${opts.mode === 'pick' ? '' : `<label class="field"><span>Repas</span><select id="mealSel">${MEALS.map(m => `<option value="${m.id}" ${m.id === s.data.meal ? 'selected' : ''}>${m.label}</option>`).join('')}</select></label>`}
        <table class="nutri"><thead><tr><th>Pour ${fr(grams, 0)} g</th><th></th><th class="muted">AR*</th></tr></thead><tbody>${rows}</tbody></table>
        <p class="muted small">*Apports de référence d'un adulte (8 400 kJ / 2 000 kcal). ${food.src === 'off' ? 'Données Open Food Facts (ODbL).' : food.src === 'ciqual' ? 'Données Ciqual, ANSES.' : ''}</p>
        <div class="sheet-actions">
          ${entry ? `<button class="btn ghost danger-text" data-act="delEntry">${icon('trash')}Supprimer</button>` : ''}
          ${food.src === 'custom' ? `<button class="btn ghost" data-act="editCustom">${icon('edit')}Modifier</button>` : ''}
          <button class="btn grow" data-act="confirmFood">${icon('check')}${entry ? 'Enregistrer' : opts.mode === 'pick' ? 'Ajouter à la recette' : 'Ajouter'}</button>
        </div>`;
    }, {
      data: { food, unit, count, meal: opts.meal || defaultMeal(), opts },
      mount: s => {
        const inp = $('#qtyN', s.el), sel = $('#qtyU', s.el), ms = $('#mealSel', s.el);
        const upd = () => { s.data.count = num(inp.value) || 0; s.data.unit = sel.value; const pos = inp.selectionStart; s.refresh(); const i2 = $('#qtyN', s.el); i2.focus(); try { i2.setSelectionRange(pos, pos); } catch (e) { /* ignore */ } };
        inp.addEventListener('input', upd);
        inp.addEventListener('keydown', e => { if (e.key === 'Enter') $('[data-act="confirmFood"]', s.el).click(); });
        sel.addEventListener('change', () => { s.data.unit = sel.value; s.data.count = sel.value === 'g' ? r0(gramsOfPortion(s, s.data.prevUnit)) : 1; s.data.prevUnit = sel.value; s.refresh(); });
        s.data.prevUnit = s.data.unit;
        if (ms) ms.addEventListener('change', () => { s.data.meal = ms.value; });
        inp.addEventListener('focus', () => inp.select());
      }
    });
    function gramsOfPortion(s, u) {
      if (u == null || u === 'g') return s.data.count;
      return (portions[+u] ? portions[+u].g : 100) * s.data.count;
    }
    function gramsOf(s) {
      return s.data.unit === 'g' ? s.data.count : (portions[+s.data.unit] ? portions[+s.data.unit].g : 100) * s.data.count;
    }
  }
  function sheetFoodGrams(s) {
    const food = s.data.food;
    const portions = N.portionsFor(food);
    if (s.data.unit === 'g') return { g: s.data.count };
    const p = portions[+s.data.unit];
    return { g: Math.round(p.g * s.data.count * 10) / 10, pl: p.l, pc: s.data.count };
  }

  function openQuickAdd(meal) {
    openSheet(() => sheetHead('Ajout rapide', mealLabel(meal)) + `
      <div class="form">
        <label class="field"><span>Nom (facultatif)</span><input id="qaName" placeholder="Ex. Repas au restaurant"></label>
        <label class="field"><span>Calories (kcal)</span><input id="qaK" inputmode="decimal" autofocus></label>
        <div class="grid3">
          <label class="field"><span>Glucides (g)</span><input id="qaC" inputmode="decimal"></label>
          <label class="field"><span>Protéines (g)</span><input id="qaP" inputmode="decimal"></label>
          <label class="field"><span>Lipides (g)</span><input id="qaF" inputmode="decimal"></label>
        </div></div>
      <div class="sheet-actions"><button class="btn grow" data-act="saveQuick">${icon('check')}Ajouter</button></div>`, { data: { meal } });
  }

  /* Aliment personnalisé */
  function openCustomFood(existing, prefill, after) {
    const f = existing || Object.assign({ name: '', brand: '', barcode: '', per100: {}, portions: [] }, prefill || {});
    const v = k => (f.per100 && f.per100[k] != null ? fr(f.per100[k], 2) : '');
    const fld = (id, label, k) => `<label class="field"><span>${label}</span><input id="cf_${k}" inputmode="decimal" value="${v(k)}"></label>`;
    const p0 = (f.portions || [])[0] || {};
    openSheet(() => sheetHead(existing ? 'Modifier l\'aliment' : 'Créer un aliment', 'Valeurs pour 100 g ou 100 ml (voir l\'étiquette)') + `
      <div class="form">
        <label class="field"><span>Nom *</span><input id="cf_name" value="${esc(f.name)}" autofocus></label>
        <div class="grid2"><label class="field"><span>Marque</span><input id="cf_brand" value="${esc(f.brand || '')}"></label>
        <label class="field"><span>Code-barres</span><input id="cf_barcode" inputmode="numeric" value="${esc(f.barcode || '')}"></label></div>
        <div class="grid2">${fld(0, 'Énergie (kcal) *', 'e')}${fld(0, 'Protéines (g)', 'p')}${fld(0, 'Glucides (g)', 'c')}${fld(0, 'dont sucres (g)', 'su')}
        ${fld(0, 'Lipides (g)', 'f')}${fld(0, 'dont AG saturés (g)', 'sa')}${fld(0, 'Fibres (g)', 'fi')}${fld(0, 'Sel (g)', 'sl')}</div>
        <div class="grid2"><label class="field"><span>Portion (nom)</span><input id="cf_pl" value="${esc(p0.l || '')}" placeholder="Ex. barre, pot, part"></label>
        <label class="field"><span>Portion (g)</span><input id="cf_pg" inputmode="decimal" value="${p0.g ? fr(p0.g) : ''}"></label></div>
      </div>
      <div class="sheet-actions">${existing ? `<button class="btn ghost danger-text" data-act="delCustom">${icon('trash')}Supprimer</button>` : ''}
      <button class="btn grow" data-act="saveCustom">${icon('check')}Enregistrer</button></div>`, { data: { existing, after } });
  }
  function readCustom(s) {
    const g = id => { const el = $('#cf_' + id, s.el); return el ? el.value.trim() : ''; };
    const name = g('name');
    const per100 = {};
    for (const k of N.NKEYS) per100[k] = null;
    for (const k of ['e', 'p', 'c', 'su', 'f', 'sa', 'fi', 'sl']) per100[k] = num(g(k));
    if (per100.e == null && (per100.p != null || per100.c != null || per100.f != null)) {
      per100.e = Math.round((per100.p || 0) * 4 + (per100.c || 0) * 4 + (per100.f || 0) * 9 + (per100.fi || 0) * 2);
    }
    if (!name) { toast('Donne un nom à l\'aliment.'); return null; }
    if (per100.e == null) { toast('Indique au moins les calories pour 100 g.'); return null; }
    const pg = num(g('pg'));
    return { name, brand: g('brand'), barcode: g('barcode').replace(/\D/g, ''), per100,
      portions: pg ? [{ l: g('pl') || 'portion', g: pg }] : [] };
  }

  /* Recettes */
  function openRecipe(existing) {
    const r = existing ? JSON.parse(JSON.stringify(existing)) : { id: uid(), name: '', servings: 2, items: [] };
    openSheet(s => {
      const rr = s.data.r;
      const food = rr.items.length ? recipeFood(rr) : null;
      const per = food ? N.forGrams(food.per100, food.portions[0].g) : null;
      return sheetHead(existing ? 'Modifier la recette' : 'Nouvelle recette') + `
        <div class="form"><label class="field"><span>Nom *</span><input id="rcName" value="${esc(rr.name)}" placeholder="Ex. Bolognaise maison"></label>
        <label class="field"><span>Nombre de portions</span><input id="rcServ" inputmode="numeric" value="${rr.servings}"></label></div>
        <h4 class="sec">Ingrédients</h4>
        <ul class="entries ing">${rr.items.map((it, i) => `<li><div class="grow"><b>${esc(it.name)}</b><span class="muted">${kcal(N.forGrams(it.per100, it.g).e)} kcal</span></div>
          <input class="g-input" inputmode="decimal" data-act="ingG" data-i="${i}" value="${fr(it.g, 1)}" aria-label="Grammes"><span class="muted">g</span>
          <button class="icon-btn" data-act="ingDel" data-i="${i}" aria-label="Retirer">${icon('trash')}</button></li>`).join('') || '<li class="empty">Aucun ingrédient pour l\'instant.</li>'}</ul>
        <button class="btn ghost wide" data-act="ingAdd">${icon('plus')}Ajouter un ingrédient</button>
        ${per ? `<p class="recipe-total">Par portion : <b>${kcal(per.e)} kcal</b> · G ${fr(per.c)} g · P ${fr(per.p)} g · L ${fr(per.f)} g</p>` : ''}
        <div class="sheet-actions">${existing ? `<button class="btn ghost danger-text" data-act="delRecipe">${icon('trash')}Supprimer</button>` : ''}
        <button class="btn grow" data-act="saveRecipe">${icon('check')}Enregistrer</button></div>`;
    }, {
      data: { r, existing },
      mount: s => {
        const n = $('#rcName', s.el), sv = $('#rcServ', s.el);
        n.addEventListener('input', () => { s.data.r.name = n.value; });
        sv.addEventListener('change', () => { s.data.r.servings = Math.max(1, Math.round(num(sv.value) || 1)); s.refresh(); });
      }
    });
  }

  /* Scanner de code-barres */
  let zxingLoading = null;
  function loadZxing() {
    if (window.ZXing) return Promise.resolve();
    if (!zxingLoading) zxingLoading = new Promise((res, rej) => {
      const sc = document.createElement('script'); sc.src = 'js/vendor/zxing.min.js';
      sc.onload = res; sc.onerror = () => rej(new Error('ZXing indisponible')); document.head.appendChild(sc);
    });
    return zxingLoading;
  }
  function openScanner(meal, opts) {
    const s = openSheet(() => sheetHead('Scanner un code-barres', 'Vise le code-barres du produit') + `
      <div class="scan-box"><video id="scanVideo" playsinline muted></video><div class="scan-frame"></div><p class="scan-msg" id="scanMsg">Démarrage de la caméra…</p></div>
      <div class="row gap"><input id="scanCode" class="grow" inputmode="numeric" placeholder="Ou saisis le code (EAN)" aria-label="Code-barres">
      <button class="btn" data-act="scanManual">${icon('search')}</button></div>
      <button class="btn ghost wide" data-act="scanPhoto">${icon('camera')}Prendre une photo du code-barres</button>`,
    { data: { meal, opts }, onClose: sh => stopScan(sh) });
    startScan(s);
  }
  async function startScan(s) {
    const msg = t => { const m = $('#scanMsg', s.el); if (m) m.textContent = t; };
    try {
      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) throw new Error('nocam');
      const stream = await navigator.mediaDevices.getUserMedia({ video: { facingMode: 'environment', width: { ideal: 1280 }, height: { ideal: 720 } }, audio: false });
      if (!sheets.includes(s)) { stream.getTracks().forEach(t => t.stop()); return; }
      s.data.stream = stream;
      const v = $('#scanVideo', s.el);
      v.srcObject = stream; await v.play();
      msg('Recherche du code-barres…');
      const formats = ['ean_13', 'ean_8', 'upc_a', 'upc_e', 'code_128'];
      let detector = null;
      if ('BarcodeDetector' in window) {
        try { const sup = await BarcodeDetector.getSupportedFormats(); if (sup.includes('ean_13')) detector = new BarcodeDetector({ formats: formats.filter(f => sup.includes(f)) }); } catch (e) { detector = null; }
      }
      if (detector) {
        const tick = async () => {
          if (!sheets.includes(s) || s.data.found) return;
          try { const r = await detector.detect(v); if (r.length) return onCode(s, r[0].rawValue); } catch (e) { /* image pas prête */ }
          s.data.timer = setTimeout(tick, 180);
        };
        tick();
      } else {
        await loadZxing();
        const hints = new Map();
        hints.set(ZXing.DecodeHintType.POSSIBLE_FORMATS, [ZXing.BarcodeFormat.EAN_13, ZXing.BarcodeFormat.EAN_8, ZXing.BarcodeFormat.UPC_A, ZXing.BarcodeFormat.UPC_E, ZXing.BarcodeFormat.CODE_128]);
        const reader = new ZXing.BrowserMultiFormatReader(hints, 200);
        s.data.reader = reader;
        reader.decodeFromVideoElementContinuously(v, res => { if (res && !s.data.found) onCode(s, res.getText()); });
      }
    } catch (e) {
      msg(e && e.name === 'NotAllowedError' ? 'Accès à la caméra refusé. Autorise-le dans les réglages, ou prends une photo.' : 'Caméra indisponible. Saisis le code ou prends une photo.');
    }
  }
  function stopScan(s) {
    clearTimeout(s.data.timer);
    if (s.data.reader) try { s.data.reader.reset(); } catch (e) { /* ignore */ }
    if (s.data.stream) s.data.stream.getTracks().forEach(t => t.stop());
  }
  async function decodePhoto(file, s) {
    const msg = $('#scanMsg', s.el);
    if (msg) msg.textContent = 'Analyse de la photo…';
    const url = URL.createObjectURL(file);
    try {
      if ('BarcodeDetector' in window) {
        const img = await createImageBitmap(file);
        const r = await new BarcodeDetector().detect(img);
        if (r.length) return onCode(s, r[0].rawValue);
      }
      await loadZxing();
      const reader = new ZXing.BrowserMultiFormatReader();
      const res = await reader.decodeFromImageUrl(url);
      onCode(s, res.getText());
    } catch (e) {
      if (msg) msg.textContent = 'Aucun code-barres lisible sur la photo. Réessaie plus près et bien éclairé.';
    } finally { URL.revokeObjectURL(url); }
  }
  async function onCode(s, code) {
    code = String(code).replace(/\D/g, '');
    if (!code || s.data.found) return;
    s.data.found = true;
    P.vibrate(40);
    stopScan(s);
    const { meal, opts } = s.data;
    const msg = $('#scanMsg', s.el);
    if (msg) msg.textContent = 'Code ' + code + ' : recherche du produit…';
    let food = null;
    const mine = S.foods.find(f => f.barcode === code);
    if (mine) food = foodByKey('u:' + mine.id);
    else if (S.off[code]) food = S.off[code];
    else if ((food = await CAT.byBarcode(code))) { S.off[code] = food; save(); }
    else {
      try {
        food = await N.offByBarcode(code);
        if (food) { S.off[code] = food; save(); }
      } catch (e) {
        closeSheet(s);
        toast('Pas de connexion : impossible de chercher ce produit en ligne.');
        openCustomFood(null, { barcode: code });
        return;
      }
    }
    closeSheet(s);
    if (food) openFood(food, { meal, mode: opts && opts.pick ? 'pick' : 'log', pick: opts && opts.pick });
    else { toast('Produit inconnu : crée-le en recopiant l\'étiquette.'); openCustomFood(null, { barcode: code }); }
  }

  /* Activités */
  /* Séances (types de combat Nutravyn, avec RPE) et activités du quotidien (MET). */
  function openActivity(existing) {
    const isSession = existing ? !!existing.session : true;
    openSheet(s => {
      const d = s.data, w = currentWeight();
      const tabs = `<div class="seg wide"><button class="${d.mode === 'session' ? 'on' : ''}" data-act="actMode" data-m="session">Séance</button><button class="${d.mode === 'other' ? 'on' : ''}" data-act="actMode" data-m="other">Autre activité</button></div>`;
      let body;
      if (d.mode === 'session') {
        const sess = E.SESSIONS.find(x => x.name === d.sel);
        const k = sess ? E.sessionKcal(sess.met, d.min || 0, w, d.rpe) : 0;
        const sw = sess ? E.sweatMl(sess.sweat, d.min || 0, d.rpe) : 0;
        body = `<div class="chips-grid">${E.SESSIONS.map(x => `<button class="choice sm ${d.sel === x.name ? 'on' : ''}" data-act="pickAct" data-name="${esc(x.name)}"><b>${esc(x.name)}</b></button>`).join('')}</div>
          <label class="field"><span>Durée (min)</span><input id="acMin" inputmode="numeric" value="${d.min}"></label>
          <label class="slider"><span>Intensité perçue (RPE)<b>${d.rpe}/10 · ${['', 'très facile', 'très facile', 'facile', 'modérée', 'modérée', 'soutenue', 'difficile', 'très difficile', 'extrême', 'maximale'][d.rpe]}</b></span>
          <input type="range" min="1" max="10" step="1" value="${d.rpe}" id="acRpe"></label>
          ${sess ? `<p class="recipe-total">${kcal(k)} kcal brûlées · ≈ ${fr(sw / 1000, 2)} L de sueur : bois-en autant en plus.</p>` : ''}`;
      } else {
        const q = N.norm(d.q || '');
        const list = N.ACTIVITIES.filter(a => !q || N.norm(a.name).includes(q));
        body = `<div class="grid2"><label class="field"><span>Durée (min)</span><input id="acMin" inputmode="numeric" value="${d.min}"></label>
          <label class="field"><span>Ou calories (kcal)</span><input id="acK" inputmode="numeric" value="${d.k || ''}" placeholder="auto"></label></div>
          <div class="search">${icon('search')}<input id="acQ" placeholder="Rechercher une activité" value="${esc(d.q || '')}"></div>
          <ul class="res-list acts">${list.map(a => `<li><button class="res ${d.sel === a.name ? 'on' : ''}" data-act="pickAct" data-name="${esc(a.name)}"><b>${esc(a.name)}</b><span class="muted">${kcal(N.activityKcal(a.met, d.min || 0, w))} kcal${a.gait ? ' · ≈ ' + N.activitySteps(a.name, d.min || 0, S.profile.height).toLocaleString('fr-FR') + ' pas' : ''}</span></button></li>`).join('')}</ul>`;
      }
      return sheetHead(existing ? 'Modifier l\'activité' : 'Ajouter une séance ou activité', 'Calcul selon ton poids (' + fr(w) + ' kg)') + tabs + body + `
        <div class="sheet-actions">${existing ? `<button class="btn ghost danger-text" data-act="delAct">${icon('trash')}Supprimer</button>` : ''}
        <button class="btn grow" data-act="saveAct" ${d.sel || d.k ? '' : 'disabled'}>${icon('check')}${d.sel ? esc(d.sel) : 'Choisis une activité'}</button></div>`;
    }, {
      data: { existing, mode: isSession ? 'session' : 'other', q: '', min: existing ? existing.min || 60 : 60, rpe: existing && existing.rpe ? existing.rpe : 7,
        sel: existing ? existing.name : null, k: existing && !existing.min ? existing.kcal : null },
      mount: s => {
        const m = $('#acMin', s.el), k = $('#acK', s.el), q = $('#acQ', s.el), r = $('#acRpe', s.el);
        if (m) m.addEventListener('change', () => { s.data.min = Math.round(num(m.value) || 0); s.data.k = null; s.refresh(); });
        if (k) k.addEventListener('change', () => { s.data.k = Math.round(num(k.value) || 0) || null; s.refresh(); });
        if (r) r.addEventListener('input', () => { s.data.rpe = +r.value; s.refresh(); });
        if (q) q.addEventListener('input', () => { s.data.q = q.value; const pos = q.selectionStart; s.refresh(); const q2 = $('#acQ', s.el); q2.focus(); q2.setSelectionRange(pos, pos); });
      }
    });
  }

  function lastWaist() { for (let i = S.weights.length - 1; i >= 0; i--) if (S.weights[i].waist) return S.weights[i].waist; return null; }
  /* Mesures de composition corporelle (balances impédancemètres : Fit Profile, Fitdays, Renpho, Withings…). */
  const BODY_FIELDS = [['fat', 'Masse grasse', '%', 2, 75], ['muscle', 'Muscle squelettique', 'kg', 10, 120], ['water', 'Eau corporelle', '%', 25, 80],
    ['visc', 'Graisse viscérale', 'indice', 1, 60], ['bmr', 'Métabolisme de base', 'kcal', 800, 4000], ['bone', 'Masse osseuse', 'kg', 0.5, 8], ['mage', 'Âge métabolique', 'ans', 10, 100]];
  const BODY_KEYS = BODY_FIELDS.map(x => x[0]);
  function cleanBody(o) {
    const r = {};
    for (const [k, , , lo, hi] of BODY_FIELDS) { const v = typeof o[k] === 'number' ? o[k] : num(o[k]); if (v >= lo && v <= hi) r[k] = Math.round(v * 10) / 10; }
    return r;
  }

  /* Rapport de balance (PDF ou capture d'écran) lu par Gemini, avec la clé de l'utilisateur. */
  const REPORT_SCHEMA = { type: 'OBJECT', properties: { date: { type: 'STRING' }, time: { type: 'STRING' }, app: { type: 'STRING' }, weight_kg: { type: 'NUMBER' },
    body_fat_pct: { type: 'NUMBER' }, skeletal_muscle_kg: { type: 'NUMBER' }, body_water_pct: { type: 'NUMBER' }, visceral_fat: { type: 'NUMBER' },
    bmr_kcal: { type: 'NUMBER' }, bone_kg: { type: 'NUMBER' }, metabolic_age: { type: 'NUMBER' } }, required: ['weight_kg'] };
  async function geminiReport(b64, mime) {
    let r;
    try {
      r = await geminiPost({ contents: [{ role: 'user', parts: [{ text: 'Ce document est un rapport de balance impédancemètre. Recopie exactement les valeurs MESURÉES (pas les plages normales). ' +
        'date au format AAAA-MM-JJ, time au format HH:MM, app = nom de l\'application si indiqué. body_fat_pct = pourcentage de graisse corporelle (PBF), skeletal_muscle_kg = muscle squelettique en kg, ' +
        'body_water_pct = eau corporelle en %, visceral_fat = indice de graisse viscérale, bmr_kcal = métabolisme de base. Omet une valeur absente.' }, { inline_data: { mime_type: mime, data: b64 } }] }],
        generationConfig: { temperature: 0, responseMimeType: 'application/json', responseSchema: REPORT_SCHEMA } });
    } catch (e) { throw new Error(e && /Gemini/.test(e.message) ? e.message : 'Pas de connexion Internet : la lecture du rapport a besoin du réseau.'); }
    if (!r) throw new Error('Aucun modèle Gemini disponible actuellement.');
    if (!r.ok) throw await geminiError(r, 'Lecture du rapport échouée');
    let o;
    try {
      const gt = geminiText(await r.json());
      if (gt.block) throw new Error(gt.block === 'vide' ? 'Gemini n\'a rien renvoyé.' : 'Rapport refusé par Gemini (' + gt.block + ').');
      o = JSON.parse(gt.text);
    } catch (e) { throw new Error(/Gemini/.test(e.message) ? e.message : 'Réponse de Gemini illisible. Réessaie, ou saisis la pesée à la main.'); }
    if (!(o.weight_kg > 20 && o.weight_kg < 400)) throw new Error('Aucun poids trouvé dans ce document.');
    const date = /^\d{4}-\d{2}-\d{2}$/.test(o.date || '') && o.date <= today() ? o.date : today();
    return Object.assign({ date, kg: Math.round(o.weight_kg * 100) / 100, app: (o.app || '').trim() },
      cleanBody({ fat: o.body_fat_pct, muscle: o.skeletal_muscle_kg, water: o.body_water_pct, visc: o.visceral_fat, bmr: o.bmr_kcal, bone: o.bone_kg, mage: o.metabolic_age }));
  }
  function pickReportFile() {
    const inp = document.createElement('input');
    inp.type = 'file'; inp.accept = 'application/pdf,image/*'; inp.hidden = true;
    document.body.appendChild(inp);
    inp.addEventListener('change', () => { const f = inp.files[0]; inp.remove(); if (f) readReportFile(f); });
    inp.click();
  }
  async function readReportFile(f) {
      const wait = openSheet(() => sheetHead('Lecture du rapport…', 'Gemini recopie les mesures de ta balance') + '<div class="dl busy"><i></i></div>');
      try {
        let b64, mime;
        if (/pdf/i.test(f.type) || /\.pdf$/i.test(f.name)) {
          if (f.size > 15e6) throw new Error('PDF trop lourd (15 Mo maximum).');
          b64 = await new Promise((res, rej) => { const fr2 = new FileReader(); fr2.onload = () => res(String(fr2.result).split(',')[1]); fr2.onerror = rej; fr2.readAsDataURL(f); });
          mime = 'application/pdf';
        } else { b64 = (await shrinkImage(f, 2400)).split(',')[1]; mime = 'image/jpeg'; }
        const res = await geminiReport(b64, mime);
        closeSheet(wait);
        openReportReview(res);
      } catch (e) { closeSheet(wait); openReportError(e.message, f); }
  }
  /* L'erreur reste affichée (un toast passe trop vite), avec « Réessayer » et la saisie manuelle. */
  function openReportError(msg, f) {
    openSheet(() => sheetHead('Lecture du rapport impossible', esc(f && f.name ? f.name : '')) + `<div class="form">
      <p class="target-note">${icon('info')}<span>${esc(msg)}</span></p>
      <p class="muted small">Si ça recommence, envoie-moi ce message. En attendant, tu peux taper la pesée à la main (Nouvelle pesée > Composition corporelle).</p></div>
      <div class="sheet-actions"><button class="btn ghost" data-act="reportManual">Saisir à la main</button><button class="btn grow" data-act="reportRetry">Réessayer</button></div>`, { data: { f } });
  }
  /* Android : fichier partagé vers Calorys depuis une autre appli (Fit Profile, Fitdays…). */
  window.__calorysShared = () => {
    let o = null;
    try { o = JSON.parse(window.CalorysNative.takeShared() || 'null'); } catch (e) { /* ignore */ }
    if (!o || !o.b64) return;
    if (!S.profile.onboarded) { toast('Termine d\'abord la configuration de Calorys.'); return; }
    const bin = atob(o.b64), bytes = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
    // Type inconnu (application/octet-stream) : un PDF commence toujours par « %PDF ».
    if (bytes[0] === 0x25 && bytes[1] === 0x50 && bytes[2] === 0x44 && bytes[3] === 0x46) o.mime = 'application/pdf';
    const f = new File([bytes], o.name || 'fichier', { type: o.mime || '' });
    if (/csv|comma|text/i.test(o.mime) || /\.csv$/i.test(o.name)) { f.text().then(t => importScaleCsv(t, o.name)); return; }
    if (!S.settings.geminiKey) { openGeminiKey(() => readReportFile(f)); return; }
    readReportFile(f);
  };
  function openReportReview(m) {
    openSheet(() => sheetHead('Rapport de balance', 'Vérifie les valeurs avant d\'enregistrer') + `<div class="form">
      <div class="grid2"><label class="field"><span>Poids (kg)</span><input id="rr_kg" inputmode="decimal" value="${fr(m.kg)}"></label>
      <label class="field"><span>Date</span><input id="rr_date" type="date" value="${m.date}" max="${today()}"></label></div>
      <div class="grid2">${BODY_FIELDS.map(([k, l, u]) => `<label class="field"><span>${l} (${u})</span><input id="rr_${k}" inputmode="decimal" value="${m[k] != null ? fr(m[k]) : ''}"></label>`).join('')}</div>
      <p class="muted small">Lu par Gemini${m.app ? ' dans un rapport ' + esc(m.app) : ''}. Les balances impédancemètres donnent des tendances : compare tes mesures dans le temps, à la même heure.</p></div>
      <div class="sheet-actions"><button class="btn grow" data-act="saveReport">${icon('check')}Enregistrer la pesée</button></div>`, { data: { m } });
  }

  /* ---------- Balance connectée : Health Connect (Android 14+) et import CSV (partout) ---------- */
  const SCALE_APPS = {
    'com.fitdays.fitdays': 'Fitdays', 'com.qingniu.renpho': 'Renpho', 'com.renpho.health': 'Renpho', 'com.withings.wiscale2': 'Withings',
    'com.xiaomi.hm.health': 'Zepp Life', 'com.huami.watch.hmwatchmanager': 'Zepp', 'com.mi.health': 'Mi Fitness', 'com.xiaomi.wearable': 'Mi Fitness',
    'com.huawei.health': 'Huawei Santé', 'com.fitbit.FitbitMobile': 'Fitbit', 'com.google.android.apps.fitness': 'Google Fit',
    'com.samsung.android.app.shealth': 'Samsung Health', 'com.eufylife.smarthome': 'eufy Life', 'com.garmin.android.apps.connectmobile': 'Garmin Connect',
    'com.polar.polarflow': 'Polar Flow', 'com.omronhealthcare.omronconnect': 'Omron Connect', 'com.yolanda.health.qnscale': 'Feelfit', 'com.myfitnesspal.android': 'MyFitnessPal',
    'cn.icomon.icofit': 'Fitdays', 'com.icomon.fitdays': 'Fitdays', 'com.lefu.healthu': 'Lefu', 'com.oppo.health': 'OPPO Santé', 'com.heytap.health.international': 'HeyTap Santé'
  };
  const scaleAppName = pkg => SCALE_APPS[pkg] || (pkg ? pkg.split('.').filter(x => !/^(com|android|app|apps|mobile|health|international|cn)$/.test(x)).pop() || pkg : 'Balance');
  const hasHealth = () => !!(window.CalorysNative && window.CalorysNative.healthStatus);
  function healthStatus() { try { return JSON.parse(window.CalorysNative.healthStatus()); } catch (e) { return {}; } }
  function scaleSummary() {
    const sc = S.settings.scale, n = S.weights.filter(w => w.src).length;
    if (sc.hc) return 'Health Connect' + (sc.last ? ' · ' + new Date(sc.last).toLocaleDateString('fr-FR') : '');
    return n ? n + ' pesée(s) importée(s)' : 'Health Connect ou fichier CSV';
  }
  /* Fusionne des mesures [{t (ms), kg, fat?, src}] : une pesée par jour (la première du matin ou la dernière).
     Une pesée saisie à la main n'est jamais remplacée. */
  function mergeScale(list, fats) {
    const pick = S.settings.scale.pick, byDay = new Map();
    for (const m of list) {
      if (!(m.kg > 20 && m.kg < 400) || !(m.t > 0)) continue;
      const k = dkey(new Date(m.t)), cur = byDay.get(k);
      if (!cur || (pick === 'last' ? m.t > cur.t : m.t < cur.t)) byDay.set(k, m);
    }
    // Masse grasse : mesure la plus proche le même jour (même pesée en général).
    const fatByDay = new Map();
    for (const f of fats || []) { if (!(f.pct > 2 && f.pct < 75)) continue; const k = dkey(new Date(f.t)); (fatByDay.get(k) || fatByDay.set(k, []).get(k)).push(f); }
    let added = 0, updated = 0;
    const apps = new Set(S.settings.scale.apps);
    const tday = today();
    for (const [date, m] of byDay) {
      if (date > tday) continue;
      const ex = S.weights.find(w => w.date === date);
      if (ex && !ex.src) continue;
      const rec = { date, kg: Math.round(m.kg * 10) / 10, src: m.src };
      if (m.fat > 0) rec.fat = Math.round(m.fat * 10) / 10;
      const fl = fatByDay.get(date);
      if (!rec.fat && fl) rec.fat = Math.round(fl.reduce((a, f) => Math.abs(f.t - m.t) < Math.abs(a.t - m.t) ? f : a).pct * 10) / 10;
      if (ex && ex.waist) rec.waist = ex.waist;
      if (ex) for (const k of BODY_KEYS) if (rec[k] == null && ex[k] != null) rec[k] = ex[k];
      if (ex) { if (ex.kg === rec.kg && ex.fat === rec.fat && ex.src === rec.src) continue; Object.keys(ex).forEach(x => delete ex[x]); Object.assign(ex, rec); updated++; }
      else { S.weights.push(rec); added++; }
      apps.add(m.src);
    }
    if (added || updated) { S.weights.sort((a, b) => (a.date < b.date ? -1 : 1)); S.settings.scale.apps = [...apps].slice(0, 8); }
    return { added, updated };
  }
  function healthSync(quiet) {
    if (!hasHealth()) return;
    const sc = S.settings.scale;
    // Première fois : tout l'historique disponible ; ensuite, depuis la dernière synchro (avec 3 jours de marge).
    const since = sc.last ? sc.last - 3 * 86400000 : Date.now() - 3 * 365 * 86400000;
    ui.healthQuiet = !!quiet;
    window.CalorysNative.healthRead(since);
  }
  window.__calorysHealth = (kind, json) => {
    if (kind === 'perm') {
      const st = healthStatus();
      if (st.steps && window.CalorysNative.healthSteps) window.CalorysNative.healthSteps(30);
      if (st.weight) { S.settings.scale.hc = true; save(); healthSync(false); } else toast('Autorisation refusée : active Calorys dans Health Connect.', { label: 'Ouvrir', fn: () => window.CalorysNative.healthSettings() });
      for (const sh of sheets) if (sh.opts.scale) sh.refresh();
      return;
    }
    if (kind === 'steps') {
      // Pas lus dans Health Connect : ils remplacent la valeur du jour, sauf si elle a été tapée à la main.
      let d = {}, n = 0;
      try { d = JSON.parse(json); } catch (e) { /* ignore */ }
      for (const x of d.steps || []) {
        if (!/^\d{4}-\d{2}-\d{2}$/.test(x.d) || !(x.n > 0) || x.d > today()) continue;
        const cur = S.days[x.d];
        if (cur && cur.stepsSrc === 'manual') continue;
        const v = Math.min(200000, Math.round(x.n));
        if (cur && cur.steps === v) continue;
        const day = dayMut(x.d); day.steps = v; day.stepsSrc = 'hc'; n++;
      }
      if (n) { save(); render(); }
      return;
    }
    if (kind !== 'data') return;
    let d = {};
    try { d = JSON.parse(json); } catch (e) { /* ignore */ }
    if (d.error) { if (!ui.healthQuiet) toast('Health Connect : ' + d.error); return; }
    const r = mergeScale((d.weights || []).map(w => ({ t: w.t, kg: w.kg, src: scaleAppName(w.src) })), d.fats || []);
    S.settings.scale.last = Date.now(); save(); render();
    for (const sh of sheets) if (sh.opts.scale) sh.refresh();
    if (!ui.healthQuiet || r.added) toast(r.added || r.updated ? (r.added + ' pesée(s) ajoutée(s)' + (r.updated ? ', ' + r.updated + ' mise(s) à jour' : '')) : 'Aucune nouvelle pesée', null);
  };
  /* Synchro automatique au démarrage et au retour dans l'appli. */
  function healthAuto() {
    if (!hasHealth() || !S.settings.scale.hc || Date.now() - (ui.healthAt || 0) < 60000) return;
    ui.healthAt = Date.now();
    const st = healthStatus();
    if (st.weight) healthSync(true);
    if (st.steps && window.CalorysNative.healthSteps) window.CalorysNative.healthSteps(7);
  }

  /* Import CSV : exports de Fitdays, Renpho, Withings, Zepp, Garmin, Excel… Colonnes reconnues : date, poids, masse grasse. */
  function parseScaleCsv(text) {
    text = String(text).replace(/^\uFEFF/, '');
    const lines = text.split(/\r?\n/).filter(l => l.trim());
    if (lines.length < 2) return { error: 'fichier vide' };
    const delim = [';', '\t', ','].map(c => [c, lines[0].split(c).length]).sort((a, b) => b[1] - a[1])[0][0];
    const cells = l => { const out = []; let cur = '', q = false; for (let i = 0; i < l.length; i++) { const ch = l[i]; if (ch === '"') { if (q && l[i + 1] === '"') { cur += '"'; i++; } else q = !q; } else if (ch === delim && !q) { out.push(cur.trim()); cur = ''; } else cur += ch; } out.push(cur.trim()); return out; };
    const norm = x => x.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '');
    let hi = -1, cD = -1, cW = -1, cF = -1, lb = false;
    for (let i = 0; i < Math.min(6, lines.length) && hi < 0; i++) {
      const h = cells(lines[i]).map(norm);
      const w = h.findIndex(x => /weight|poids|gewicht|peso|masse corporelle|\bkg\b/.test(x) && !/lean|muscle|bone|water|fat|maigre|muscul|osseu|eau|grais|grasse|target|objectif|goal|bmi|imc|protein/.test(x));
      if (w >= 0) {
        hi = i; cW = w; lb = /lb|livre|pound/.test(h[w]);
        cD = h.findIndex(x => /date|time|heure|jour|horodatage|timestamp|datum|fecha/.test(x));
        cF = h.findIndex(x => /(body ?fat|graisse|masse grasse|fat ?(rate|%|percent)|\bmg\b|bfr|fett)/.test(x) && !/kg|lb/.test(x));
        if (cF < 0) cF = h.findIndex(x => /fat|grais|grasse/.test(x) && /%/.test(x));
      }
    }
    if (hi < 0 || cD < 0) return { error: 'colonnes « date » et « poids » introuvables' };
    const num2 = v => { v = String(v || '').replace(/[^0-9,.\-]/g, ''); if (v.includes(',') && !v.includes('.')) v = v.replace(',', '.'); else v = v.replace(/,/g, ''); return parseFloat(v); };
    const parseDate = v => {
      v = String(v || '').trim();
      if (/^\d{10}(\d{3})?$/.test(v)) return new Date(v.length === 10 ? +v * 1000 : +v).getTime();
      let m = v.match(/^(\d{4})[-/.](\d{1,2})[-/.](\d{1,2})(?:[ T,]+(\d{1,2})[:h](\d{2})(?::(\d{2}))?)?/);
      if (m) return new Date(+m[1], +m[2] - 1, +m[3], +(m[4] || 8), +(m[5] || 0), +(m[6] || 0)).getTime();
      m = v.match(/^(\d{1,2})[-/.](\d{1,2})[-/.](\d{2,4})(?:[ T,]+(\d{1,2})[:h](\d{2})(?::(\d{2}))?\s*(am|pm)?)?/i);
      if (m) {
        let a = +m[1], b = +m[2], y = +m[3]; if (y < 100) y += 2000;
        let day = a, mon = b; if (b > 12 && a <= 12) { day = b; mon = a; }
        let h = +(m[4] || 8); if (m[7] && /pm/i.test(m[7]) && h < 12) h += 12; if (m[7] && /am/i.test(m[7]) && h === 12) h = 0;
        return new Date(y, mon - 1, day, h, +(m[5] || 0), +(m[6] || 0)).getTime();
      }
      const t = Date.parse(v); return isNaN(t) ? 0 : t;
    };
    const out = [];
    for (let i = hi + 1; i < lines.length; i++) {
      const c = cells(lines[i]); let kg = num2(c[cW]); if (lb) kg *= 0.45359237;
      const t = parseDate(c[cD]); if (!t || !(kg > 20 && kg < 400)) continue;
      const fat = cF >= 0 ? num2(c[cF]) : NaN;
      out.push(Object.assign({ t, kg }, fat > 2 && fat < 75 ? { fat } : {}));
    }
    return out.length ? { list: out } : { error: 'aucune pesée lisible' };
  }
  async function importScaleCsv(text, name) {
    const r = parseScaleCsv(text);
    if (r.error) { toast('Import impossible : ' + r.error + '.'); return; }
    const src = /fitdays/i.test(name) ? 'Fitdays' : /renpho/i.test(name) ? 'Renpho' : /withings/i.test(name) ? 'Withings' : /zepp|mi ?fit/i.test(name) ? 'Zepp' : /garmin/i.test(name) ? 'Garmin' : 'Import CSV';
    const res = mergeScale(r.list.map(m => Object.assign(m, { src })), []);
    save(); render();
    for (const sh of sheets) if (sh.opts.scale) sh.refresh();
    toast(r.list.length + ' mesure(s) lue(s) : ' + res.added + ' pesée(s) ajoutée(s)' + (res.updated ? ', ' + res.updated + ' mise(s) à jour' : ''));
  }
  function openScale() {
    openSheet(() => {
      const sc = S.settings.scale, st = hasHealth() ? healthStatus() : null, n = S.weights.filter(w => w.src).length;
      let hc;
      if (!st) hc = `<p class="muted small">${P.kind === 'windows' ? 'Sur PC : importe un fichier CSV, ou synchronise avec ton téléphone (Profil > Synchroniser) pour récupérer ses pesées.' : 'Health Connect est disponible dans l\'appli Android.'}</p>`;
      else if (!st.available) hc = `<p class="muted small">Health Connect est intégré à Android 14 et plus. Sur ce téléphone (Android ${st.sdk >= 33 ? '13' : 'plus ancien'}), utilise l'import CSV ci-dessous.</p>`;
      else if (!st.weight || !sc.hc) hc = `<p class="small">Ton appli de balance (Fitdays, Renpho, Withings, Zepp Life, Huawei Santé, Fitbit, Samsung Health…) envoie tes pesées à <b>Health Connect</b>, et Calorys les récupère toutes seules.</p>
          <ol class="small muted"><li>Dans l'appli de ta balance, active le partage avec « Health Connect » (parfois « Google Fit » ou « Santé Connect »).</li><li>Appuie sur le bouton ci-dessous et autorise Calorys à lire le poids et la masse grasse.</li></ol>
          <button class="btn grow" data-act="healthConnect">${icon('scale')}Connecter Health Connect</button>`;
      else hc = `<p class="small"><b>Connectée</b>${sc.apps.length ? ' · ' + sc.apps.map(esc).join(', ') : ''}<br><span class="muted">Dernière synchro : ${sc.last ? new Date(sc.last).toLocaleString('fr-FR', { dateStyle: 'short', timeStyle: 'short' }) : 'jamais'} · automatique à chaque ouverture</span></p>
          <div class="row-btns"><button class="btn grow" data-act="healthSync">Synchroniser maintenant</button><button class="btn ghost" data-act="healthPerms">Autorisations</button></div>
          <button class="btn ghost" data-act="healthOff">Déconnecter</button>`;
      return sheetHead('Balance connectée', 'Poids et masse grasse de ta balance') + `<div class="form">
        <div class="wset"><p><b>Health Connect</b> (Android)</p>${hc}
          ${st && st.available && sc.hc ? `<p class="small ${st.steps ? 'muted' : 'warn-text'}">${st.steps ? 'Pas : importés automatiquement chaque jour (téléphone ou montre). Une valeur tapée à la main n\'est pas remplacée.' : 'Pas : pas encore autorisés.'}</p>${st.steps ? '' : '<button class="btn ghost" data-act="healthConnect">Importer aussi mes pas</button>'}` : ''}</div>
        <div class="wset"><p><b>Fichier CSV</b> (Android et PC)</p>
          <p class="small muted">Exporte tes pesées depuis l'appli de ta balance (souvent Profil > Exporter les données, ou par e-mail), puis importe le fichier. Colonnes reconnues : date, poids (kg ou lb), masse grasse (%).</p>
          <button class="btn ghost" data-act="scaleCsv">${icon('download')}Importer un fichier CSV</button></div>
        <div class="wset"><p><b>Rapport de balance</b> (PDF ou capture d'écran)</p>
          <p class="small muted">Ton appli ne partage pas ses données (Fit Profile par exemple) ? Partage son rapport en PDF ou fais une capture : Gemini recopie poids, masse grasse, muscle, eau, graisse viscérale et métabolisme (avec ta clé Gemini, tu vérifies avant d'enregistrer).</p>
          <button class="btn ghost" data-act="scaleReport">${icon('sparkle')}Lire un rapport de balance</button></div>
        <label class="field"><span>S'il y a plusieurs pesées le même jour</span><select id="scPick"><option value="first" ${sc.pick !== 'last' ? 'selected' : ''}>Garder la première (le matin à jeun)</option><option value="last" ${sc.pick === 'last' ? 'selected' : ''}>Garder la dernière</option></select></label>
        <p class="muted small">${n} pesée(s) venant d'une balance. Une pesée saisie à la main n'est jamais remplacée. Rien ne quitte ton appareil.</p>
      </div>`;
    }, { scale: true, mount: sh => { const el = $('#scPick', sh.el); if (el) el.addEventListener('change', () => { S.settings.scale.pick = el.value; save(); }); } });
  }

  /* Carte « Composition corporelle » (Analyse) : dernières mesures, évolution, masse grasse et masse maigre. */
  /* Courbes de composition : une pastille par mesure disponible, la courbe choisie avec sa couleur. */
  const METRICS = [
    ['kg', 'Poids', 'kg', w => w.kg, 'var(--weight)', 'down'],
    ['fat', 'Masse grasse', '%', w => w.fat, 'var(--carb)', 'down'],
    ['fatkg', 'Graisse', 'kg', w => (w.fat != null ? w.kg * w.fat / 100 : null), 'var(--act)', 'down'],
    ['lean', 'Masse maigre', 'kg', w => (w.fat != null ? w.kg * (1 - w.fat / 100) : null), 'var(--brand)', 'up'],
    ['muscle', 'Muscle', 'kg', w => w.muscle, 'var(--prot)', 'up'],
    ['water', 'Eau', '%', w => w.water, 'var(--water)', 'up'],
    ['visc', 'Graisse viscérale', '', w => w.visc, 'var(--warn)', 'down'],
    ['bmr', 'Métabolisme', 'kcal', w => w.bmr, 'var(--fat)', 'up'],
    ['bone', 'Os', 'kg', w => w.bone, 'var(--muted)', ''],
    ['mage', 'Âge métabolique', 'ans', w => w.mage, 'var(--muted)', 'down']
  ];
  /* Fait défiler la rangée de pastilles jusqu'à la mesure choisie. */
  function showChips() { document.querySelectorAll('.mchip.on').forEach(on => { const r = on.parentElement; r.scrollLeft = on.offsetLeft - (r.clientWidth - on.offsetWidth) / 2; }); }
  function bodyCard(since) {
    const list = S.weights.filter(w => w.fat != null || w.muscle != null);
    if (!list.length) return '';
    const last = list[list.length - 1], first = list[0];
    const fatKg = w => (w.fat != null ? w.kg * w.fat / 100 : null);
    const diff = (a, b, u) => (a != null && b != null && list.length > 1 ? `<span class="muted small">${a - b > 0 ? '+' : ''}${fr(a - b)} ${u}</span>` : '');
    const cell = (l, v, u, d) => (v != null ? `<div><span class="muted">${l}</span><b>${fr(v)} ${u}</b>${d || ''}</div>` : '');
    const lean = last.fat != null ? last.kg - fatKg(last) : null, leanFirst = first.fat != null ? first.kg - fatKg(first) : null;
    const explorer = metricExplorer(since);
    return `<section class="card"><h3>Composition corporelle</h3><p class="muted">Dernière mesure le ${pkey(last.date).toLocaleDateString('fr-FR')}${last.src ? ' · ' + esc(last.src) : ''}${list.length > 1 ? ' · évolution depuis le ' + pkey(first.date).toLocaleDateString('fr-FR') : ''}</p>
      <div class="stats-grid">${cell('Masse grasse', last.fat, '%', diff(last.fat, first.fat, 'pt'))}${cell('Graisse', fatKg(last) != null ? Math.round(fatKg(last) * 10) / 10 : null, 'kg', diff(fatKg(last), fatKg(first), 'kg'))}
        ${cell('Masse maigre', lean != null ? Math.round(lean * 10) / 10 : null, 'kg', diff(lean, leanFirst, 'kg'))}${cell('Muscle squelettique', last.muscle, 'kg', diff(last.muscle, first.muscle, 'kg'))}
        ${cell('Eau', last.water, '%')}${cell('Graisse viscérale', last.visc, '')}${cell('Métabolisme de base', last.bmr, 'kcal')}${cell('Âge métabolique', last.mage, 'ans')}</div>
      ${explorer}
      ${(() => { const a = leanAlert(); return a ? `<p class="target-note">${icon('info')}<span>${esc(a.text)}</span></p>` : ''; })()}
      ${goals().comp ? `<p class="muted small">Ton métabolisme (${kcal(goals().bmr)} kcal) et tes protéines (${goals().p} g) sont calculés sur ta masse maigre de ${fr(goals().comp.lbm)} kg.</p>` : ''}
      <p class="muted small">En perte de poids, l'idéal est de voir baisser la graisse en kilos tout en gardant la masse maigre. Les balances impédancemètres varient avec l'hydratation : pèse-toi le matin à jeun et regarde la tendance.</p></section>`;
  }

  function openWeight() {
    const lastW = currentWeight();
    openSheet(() => sheetHead('Nouvelle pesée') + `<div class="form">
      <label class="field"><span>Poids (kg)</span><input id="wKg" inputmode="decimal" value="${fr(lastW)}" autofocus></label>
      <label class="field"><span>Tour de taille (cm, facultatif)</span><input id="wWaist" inputmode="decimal" placeholder="${lastWaist() ? fr(lastWaist()) : 'au niveau du nombril'}"></label>
      <label class="field"><span>Date</span><input id="wDate" type="date" value="${ui.date > today() ? today() : ui.date}" max="${today()}"></label>
      <details class="wset"><summary><b>Composition corporelle</b> <span class="muted small">(balance impédancemètre, facultatif)</span></summary>
        <div class="grid2">${BODY_FIELDS.map(([k, l, u]) => `<label class="field"><span>${l} (${u})</span><input id="wc_${k}" inputmode="decimal"></label>`).join('')}</div>
        <button class="btn ghost" data-act="scaleReport">${icon('sparkle')}Lire un rapport de balance (PDF ou capture)</button>
      </details>
      <p class="muted small">Pèse-toi le matin, à jeun, après être passé aux toilettes. La courbe lissée gomme les variations d'eau.</p></div>
      <div class="sheet-actions"><button class="btn grow" data-act="saveWeight">${icon('check')}Enregistrer</button></div>`);
  }

  /* ---------- Jeûne ---------- */
  function renderFasting() {
    const F = S.fasting;
    const goalH = parseInt((F.active ? F.active.plan : F.plan), 10);
    let h = '<div class="topbar"><h1>Jeûne intermittent</h1></div>';
    const pgm = prog();
    if (pgm && pgm.fasting) h += `<p class="pg-note">${icon('recipe')}<span>Piloté par ton programme « ${esc(pgm.name)} » : repas de ${pgm.fasting.eatStart} à ${pgm.fasting.eatEnd}${pgm.fasting.autoStart ? ', jeûne lancé et arrêté automatiquement' : ''}.</span></p>`;
    if (F.active) {
      const el = Date.now() - F.active.start, pct = el / (goalH * 3600000);
      const stage = FAST_STAGES.filter(s => el / 3600000 >= s[0]).pop();
      const end = new Date(F.active.start + goalH * 3600000);
      h += `<section class="card fast"><div class="fast-ring ${pct >= 1 ? 'done' : ''}">${C.ring(pct, 230, 16)}
        <div class="ring-center"><span>${pct >= 1 ? 'Objectif atteint' : 'Temps écoulé'}</span><b id="fastEl">${dur(el)}</b>
        <span id="fastLeft">${pct >= 1 ? '+' + dur(el - goalH * 3600000) : 'encore ' + dur(goalH * 3600000 - el)}</span></div></div>
        <div class="fast-times"><div><span class="muted">Début</span><b>${new Date(F.active.start).toLocaleString('fr-FR', { weekday: 'short', hour: '2-digit', minute: '2-digit' })}</b><button class="link" data-act="fastEdit">modifier</button></div>
        <div><span class="muted">Fin prévue</span><b>${end.toLocaleString('fr-FR', { weekday: 'short', hour: '2-digit', minute: '2-digit' })}</b></div></div>
        <div class="stage"><b>${stage[1]}</b><p class="muted">${stage[2]}</p></div>
        <button class="btn wide ${pct >= 1 ? '' : 'ghost'}" data-act="fastStop">${pct >= 1 ? 'Terminer le jeûne' : 'Arrêter maintenant'}</button></section>`;
    } else {
      const last = F.history[F.history.length - 1];
      h += `<section class="card fast"><p class="muted center">Choisis ton rythme</p>
        <div class="plans">${FAST_PLANS.map(p => `<button class="plan ${p === F.plan ? 'on' : ''}" data-act="fastPlan" data-plan="${p}"><b>${p}</b><span>${parseInt(p, 10)} h de jeûne</span></button>`).join('')}</div>
        <div class="fast-ring idle">${C.ring(0, 230, 16)}<div class="ring-center"><span>Prêt</span><b>${parseInt(F.plan, 10)} h</b><span>${last ? 'dernier repas il y a ' + dur(Date.now() - last.end) : 'de jeûne'}</span></div></div>
        <button class="btn wide" data-act="fastStart">${icon('clock')}Commencer le jeûne</button></section>`;
    }
    const hist = F.history.slice(-14).reverse();
    const ok = F.history.filter(x => x.end - x.start >= x.goalH * 3600000).length;
    h += `<section class="card"><h3>Historique</h3><p class="muted">${F.history.length} jeûne(s), ${ok} objectif(s) atteint(s)</p>
      <ul class="entries">${hist.map((x, i) => { const d = x.end - x.start, okk = d >= x.goalH * 3600000; return `<li><div class="grow"><b>${new Date(x.start).toLocaleDateString('fr-FR', { weekday: 'short', day: 'numeric', month: 'short' })}</b><span class="muted">${x.plan} · ${new Date(x.start).toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' })} → ${new Date(x.end).toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' })}</span></div><span class="kc ${okk ? 'ok' : ''}">${dur(d)}</span><button class="icon-btn" data-act="fastDel" data-i="${F.history.length - 1 - i}" aria-label="Supprimer">${icon('trash')}</button></li>`; }).join('') || '<li class="empty">Aucun jeûne terminé pour l\'instant.</li>'}</ul></section>
      <p class="foot muted">Le jeûne intermittent ne convient pas à tout le monde (grossesse, diabète, troubles alimentaires…). Demande conseil à un médecin en cas de doute.</p>`;
    return h;
  }
  setInterval(() => {
    if (ui.tab === 'fasting' && S.fasting.active && !document.hidden && S.profile.onboarded) {
      const el = $('#fastEl');
      if (el) { const prev = el.textContent; const n = dur(Date.now() - S.fasting.active.start); if (prev !== n) render(); }
    }
  }, 5000);

  /* ---------- Analyse ---------- */
  function renderStats() {
    const R = ui.statsRange, g = goals(), t = today();
    const keys = [];
    for (let i = R - 1; i >= 0; i--) keys.push(addDays(t, -i));
    const tots = keys.map(k => ({ k, t: dayTotals(k) }));
    const logged = tots.filter(x => x.t.count > 0);
    const avg = f => logged.length ? logged.reduce((a, x) => a + f(x.t), 0) / logged.length : 0;
    const aK = avg(x => x.eaten), aP = avg(x => x.n.p), aC = avg(x => x.n.c), aF = avg(x => x.n.f);
    const fmtLabel = k => { const d = pkey(k); return R <= 7 ? d.toLocaleDateString('fr-FR', { weekday: 'short' }).slice(0, 3) : d.getDate() + '/' + (d.getMonth() + 1); };
    const data = tots.map(x => ({ label: fmtLabel(x.k), value: x.t.eaten, title: dayLabel(x.k) + ' : ' + kcal(x.t.eaten) + ' kcal' }));
    let h = `<div class="topbar"><h1>Analyse</h1><div class="seg">${[7, 30, 90].map(r => `<button class="${R === r ? 'on' : ''}" data-act="range" data-r="${r}">${r} j</button>`).join('')}</div></div>
      <div class="stat-actions"><button class="chip" data-act="weekReview">${icon('report')}Bilan de la semaine</button><button class="chip" data-act="monthReport">${icon('download')}Rapport du mois</button><button class="chip" data-act="coach">${icon('sparkle')}Coach IA</button></div>`;
    h += `<section class="card"><h3>Calories</h3><p class="muted">Moyenne ${kcal(aK)} kcal / jour sur ${logged.length} jour(s) renseigné(s)</p>${C.bars(data, g.kcal, { label: 'Calories par jour' })}</section>`;
    const ad = g.adaptive;
    h += `<section class="card adaptive"><header class="meal-head"><span class="meal-ic act">${icon('target')}</span><div class="grow"><h3>Dépense réelle</h3>
      <p class="muted">${ad.reliable ? 'Mesurée sur ton journal et tes pesées (28 j)' : 'En calibrage'}</p></div></header>
      <div class="stats-grid three"><div><span class="muted">Formule</span><b>${kcal(g.tdee)}</b></div>
      <div><span class="muted">Mesurée</span><b>${ad.reliable ? kcal(ad.measured) : '–'}</b></div>
      <div><span class="muted">Retenue</span><b>${kcal(g.expenditure)}</b></div></div>
      <p class="verdict">${esc(ad.verdict)}</p>
      ${!S.profile.adaptive ? '<p class="muted small">Ajustement automatique désactivé dans Objectifs nutritionnels.</p>' : ''}</section>`;
    const kp = aP * 4, kc = aC * 4, kf = aF * 9, kt = kp + kc + kf || 1;
    h += `<section class="card"><h3>Répartition des macronutriments</h3><div class="donut-row">${C.donut([{ value: kc, cls: 'd-carb' }, { value: kp, cls: 'd-prot' }, { value: kf, cls: 'd-fat' }], 150)}
      <ul class="legend">
        <li><i class="carb"></i>Glucides <b>${r0(aC)} g</b><span class="muted">${r0(kc / kt * 100)} % (objectif ${Math.round(splitOf(S.profile).c * 100)} %)</span></li>
        <li><i class="prot"></i>Protéines <b>${r0(aP)} g</b><span class="muted">${r0(kp / kt * 100)} % (objectif ${Math.round(splitOf(S.profile).p * 100)} %)</span></li>
        <li><i class="fat"></i>Lipides <b>${r0(aF)} g</b><span class="muted">${r0(kf / kt * 100)} % (objectif ${Math.round(splitOf(S.profile).f * 100)} %)</span></li></ul></div></section>`;
    const nutr = [['fi', 'Fibres', 30, 'min'], ['su', 'Sucres', 90, 'max'], ['sa', 'AG saturés', 20, 'max'], ['sl', 'Sel', 5, 'max']];
    h += `<section class="card"><h3>Qualité de l'alimentation</h3><p class="muted">Moyennes journalières comparées aux repères (ANSES, OMS)</p>
      ${nutr.map(([k, l, ref, kind]) => { const v = avg(x => x.n[k]); const bad = kind === 'min' ? v < ref : v > ref; return `<div class="macro ${bad && logged.length ? 'warn' : 'good'}"><div class="macro-top"><span>${l}</span><span><b>${fr(v)}</b> g · ${kind === 'min' ? 'au moins' : 'au plus'} ${ref} g</span></div><div class="bar"><i style="width:${Math.min(100, v / ref * 100)}%"></i></div></div>`; }).join('')}</section>`;
    const since = pkey(addDays(t, -(R - 1))).getTime();
    const ws = S.weights.filter(w => pkey(w.date).getTime() >= since);
    const cw = currentWeight(), b = N.bmi(cw, S.profile.height);
    const first = S.weights[0];
    const trendAll = E.smooth(S.weights);
    const trendWin = trendAll.filter(x => pkey(x.date).getTime() >= since);
    const tNow = trendAll.length ? trendAll[trendAll.length - 1].kg : cw;
    const waist = lastWaist();
    h += `<section class="card"><header class="meal-head"><div class="grow"><h3>Poids</h3><p class="muted">${fr(cw)} kg (tendance lissée ${fr(Math.round(tNow * 10) / 10)} kg) · IMC ${fr(b)} (${N.bmiLabel(b)})${first && S.weights.length > 1 ? ' · <b>' + sgn(S.weights[S.weights.length - 1].kg - first.kg) + ' kg</b> depuis le ' + pkey(first.date).toLocaleDateString('fr-FR') : ''}${waist ? ' · taille ' + fr(waist) + ' cm' : ''}</p></div>
      <button class="add-btn" data-act="addWeight" aria-label="Ajouter une pesée">${icon('plus')}</button></header>
      ${ws.length >= 1 ? C.line(ws.map(w => ({ x: pkey(w.date).getTime(), y: w.kg, title: pkey(w.date).toLocaleDateString('fr-FR') + ' : ' + fr(w.kg) + ' kg' })), S.profile.targetWeight,
        { label: 'Évolution du poids', trend: ws.length >= 3 ? trendWin.map(x => ({ x: pkey(x.date).getTime(), y: x.kg })) : null }) : '<p class="empty">Ajoute des pesées pour voir ta courbe.</p>'}
      ${ws.length >= 3 ? '<p class="legend-line"><i class="lg-raw"></i>pesées <i class="lg-trend"></i>tendance lissée</p><p class="muted small">La tendance lissée ne retient qu\'un quart de chaque nouvelle pesée : elle gomme l\'eau et la digestion (souvent ±1 kg d\'un jour à l\'autre). C\'est elle qui sert à ajuster ton objectif.</p>' : ''}
      ${S.weights.length ? `<details><summary>Toutes les pesées (${S.weights.length})</summary><ul class="entries">${S.weights.slice().reverse().map(w => `<li><div class="grow"><b>${fr(w.kg)} kg</b><span class="muted">${pkey(w.date).toLocaleDateString('fr-FR')}${w.waist ? ' · taille ' + fr(w.waist) + ' cm' : ''}${w.fat ? ' · ' + fr(w.fat) + ' % de masse grasse' : ''}${w.muscle ? ' · muscle ' + fr(w.muscle) + ' kg' : ''}${w.src ? ' · ' + esc(w.src) : ''}</span></div><button class="icon-btn" data-act="delWeight" data-date="${w.date}" aria-label="Supprimer">${icon('trash')}</button></li>`).join('')}</ul></details>` : ''}</section>`;
    h += bodyCard(since);
    h += measuresCard(since);
    h += liftsCard(since);
    const aW = avg(x => x.water);
    const fasts = S.fasting.history.filter(x => x.end >= since);
    h += `<section class="card stats-grid">
      <div><span class="muted">Eau / jour</span><b>${fr(aW / 1000, 2)} L</b></div>
      <div><span class="muted">Jours renseignés</span><b>${logged.length} / ${R}</b></div>
      <div><span class="muted">Dans l'objectif (±10 %)</span><b>${logged.filter(x => Math.abs(x.t.eaten - g.kcal) <= g.kcal * 0.1).length}</b></div>
      <div><span class="muted">Jeûnes terminés</span><b>${fasts.length}</b></div></section>`;
    return h;
  }

  /* ---------- Profil ---------- */
  function renderProfile() {
    const p = S.profile, g = goals();
    const goalTxt = { lose: 'Perdre du poids', maintain: 'Maintenir mon poids', gain: 'Prendre du poids', cut: 'Faire le poids' }[p.goal];
    const lvl = ACTIVITY_LEVELS.find(a => a[0] === p.activity) || ACTIVITY_LEVELS[1];
    const row = (act, ic, label, val) => `<li><button data-act="${act}">${icon(ic)}<span class="grow">${label}</span>${val ? `<span class="muted">${val}</span>` : ''}${icon('chevR', 'chev')}</button></li>`;
    return `<div class="topbar"><h1>Profil</h1></div>
      <section class="card profile-card"><div class="avatar">${esc((p.name || 'C').charAt(0).toUpperCase())}</div>
        <div class="grow"><h3>${esc(p.name || 'Mon profil')}</h3><p class="muted">${p.sex === 'f' ? 'Femme' : 'Homme'} · ${p.age} ans · ${p.height} cm · ${fr(currentWeight())} kg</p></div>
        <button class="icon-btn" data-act="editProfile" aria-label="Modifier le profil">${icon('edit')}</button></section>
      <section class="card goals-card"><div><span class="muted">Objectif</span><b>${goalTxt}</b></div><div><span class="muted">Calories / jour</span><b>${kcal(g.kcal)} kcal</b></div>
        <div><span class="muted">G / P / L</span><b>${g.c} / ${g.p} / ${g.f} g</b></div><div><span class="muted">${g.adaptive.reliable && S.profile.adaptive ? 'Dépense mesurée' : 'Dépense estimée'}</span><b>${kcal(g.expenditure)} kcal</b></div></section>
      <ul class="menu card">
        ${row('editProfile', 'scale', 'Profil et objectif', goalTxt)}
        ${row('editGoals', 'sliders', 'Objectifs nutritionnels', kcal(g.kcal) + ' kcal')}
        ${row('manageFoods', 'food', 'Mes aliments et recettes', (S.foods.length + Object.keys(S.off).length) + ' / ' + S.recipes.length)}
        ${row('catalog', 'box', 'Catalogue produits hors ligne', { ready: 'installé', downloading: Math.round(CAT.status().progress * 100) + ' %', error: 'erreur', none: 'non installé' }[CAT.status().state])}
        ${row('gemini', 'sparkle', 'Analyse photo (Gemini)', S.settings.geminiKey ? 'activée' : 'à configurer')}
        ${row('programs', 'recipe', 'Programmes', S.program ? esc(S.program.p.name) : 'aucun')}
        ${row('scale', 'scale', P.kind === 'android' ? 'Balance connectée et pas' : 'Balance connectée', scaleSummary())}
        ${row('plan', 'recipe', 'Ma semaine petit budget', 'moins de 40 €')}
        ${row('coach', 'sparkle', 'Coach IA', S.settings.geminiKey ? '' : 'clé Gemini requise')}
        ${row('weekReview', 'report', 'Bilan de la semaine')}
        ${row('monthReport', 'download', 'Rapport du mois (PDF)')}
        ${row('measures', 'scale', 'Mensurations', measRows().length ? measRows().length + ' mesure(s)' : '')}
        ${row('lifts', 'run', 'Carnet de musculation', (S.lifts || []).length ? S.lifts.length + ' série(s)' : '')}
        ${row('reminders', 'bell', 'Rappels', S.program ? 'pilotés par le programme' : S.settings.reminders.on ? 'activés' : 'désactivés')}
        ${row('sync', 'share', 'Synchroniser mes appareils', lastSyncText())}
        ${row('progress', 'belt', 'Ma progression', S.settings.game ? 'ceinture ' + game().belt.label.toLowerCase() : 'désactivée')}
        <li><label class="menu-select">${icon('trophy')}<span class="grow">Gamification (ceintures, défis)</span><input type="checkbox" class="toggle" data-act="gameToggleIn" ${S.settings.game ? 'checked' : ''}></label></li>
        ${row('appearance', 'sparkle', 'Apparence', (ACCENTS.find(a => a.id === (S.settings.accent || 'emerald')) || ACCENTS[0]).label + (S.settings.vivid === false ? '' : ', vives'))}
      </ul>
      <h4 class="sec">Données</h4>
      <ul class="menu card">
        ${row('exportCsv', 'download', 'Exporter le journal (CSV)')}
        ${row('exportWeights', 'download', 'Exporter les pesées (CSV)')}
        ${row('backup', 'upload', 'Sauvegarder mes données (JSON)')}
        ${P.canShare() ? row('shareBackup', 'share', 'Partager une sauvegarde') : ''}
        ${row('restore', 'download', 'Restaurer une sauvegarde')}
        ${P.kind === 'windows' ? row('openFolder', 'folder', 'Ouvrir le dossier Calorys') : ''}
        ${row('reset', 'trash', 'Tout effacer')}
      </ul>
      ${row('about', 'info', 'À propos et licences', 'v' + APP_VERSION).replace('<li>', '<ul class="menu card"><li>').replace('</li>', '</li></ul>')}
      <p class="foot muted">Calorys ${APP_VERSION} · QMTech · Tes données restent sur cet appareil.</p>`;
  }

  function openProfile() {
    const p = S.profile;
    openSheet(s => {
      const d = s.data.p;
      return sheetHead('Profil et objectif') + `<div class="form">
        <label class="field"><span>Prénom</span><input id="pf_name" value="${esc(d.name)}"></label>
        <div class="seg wide">${[['m', 'Homme'], ['f', 'Femme']].map(([v, l]) => `<button class="${d.sex === v ? 'on' : ''}" data-act="pfSet" data-k="sex" data-v="${v}">${l}</button>`).join('')}</div>
        <div class="grid3"><label class="field"><span>Âge</span><input id="pf_age" inputmode="numeric" value="${d.age}"></label>
        <label class="field"><span>Taille (cm)</span><input id="pf_height" inputmode="numeric" value="${d.height}"></label>
        <label class="field"><span>Poids cible (kg)</span><input id="pf_targetWeight" inputmode="decimal" value="${fr(d.targetWeight)}"></label></div>
        <label class="field"><span>Niveau d'activité</span><select id="pf_activity">${ACTIVITY_LEVELS.map(a => `<option value="${a[0]}" ${a[0] === d.activity ? 'selected' : ''}>${a[1]} : ${a[2]}</option>`).join('')}</select></label>
        <div class="seg wide goals4">${[['lose', 'Perdre'], ['maintain', 'Maintenir'], ['gain', 'Prendre'], ['cut', 'Faire le poids']].map(([v, l]) => `<button class="${d.goal === v ? 'on' : ''}" data-act="pfSet" data-k="goal" data-v="${v}">${l}</button>`).join('')}</div>
        ${d.goal === 'lose' || d.goal === 'gain' ? `<label class="field"><span>Rythme</span><select id="pf_pace">${[0.25, 0.5, 0.75, 1].map(v => `<option value="${v}" ${v === d.pace ? 'selected' : ''}>${fr(v, 2)} kg par semaine</option>`).join('')}</select></label>` : ''}
        ${d.goal === 'cut' ? `<label class="field"><span>Date de la pesée officielle</span><input id="pf_weighIn" type="date" min="${addDays(today(), 1)}" value="${d.weighIn || addDays(today(), 42)}"></label>
        <p class="muted small">Mode sèche : déficit plafonné à 25 %, plancher au métabolisme de base, protéines au moins 1,8 g/kg. Aucune coupe hydrique n'est planifiée par l'appli.</p>` : ''}
      </div><div class="sheet-actions"><button class="btn grow" data-act="saveProfile">${icon('check')}Enregistrer</button></div>`;
    }, { data: { p: JSON.parse(JSON.stringify(p)) } });
  }
  function readProfileForm(s) {
    const d = s.data.p;
    const v = id => { const el = $('#pf_' + id, s.el); return el ? el.value : null; };
    if (v('name') != null) d.name = v('name').trim();
    d.age = Math.round(num(v('age')) || d.age);
    d.height = Math.round(num(v('height')) || d.height);
    d.targetWeight = num(v('targetWeight')) || d.targetWeight;
    if (v('activity')) d.activity = Number(v('activity'));
    if (v('pace')) d.pace = Number(v('pace'));
    if (v('weighIn') != null) d.weighIn = v('weighIn');
  }

  function openGoals() {
    const p = S.profile;
    openSheet(s => {
      const d = s.data, w = currentWeight();
      const base = goals();
      const k = d.override ? d.kcal : base.calc;
      const split = d.preset === 'custom' ? { p: d.split.p / 100, c: d.split.c / 100, f: d.split.f / 100 } : E.PRESETS[d.preset];
      const comp = d.useComp ? bodyComp(true) : null;
      const m = E.macros(k, split, w, p.goal === 'cut' ? 1.8 : 0, comp && comp.lbm, p.goal);
      const sum = d.split.c + d.split.p + d.split.f;
      const sl = (key, label) => `<label class="slider"><span>${label}<b>${d.split[key]} % · ${m[key]} g</b></span><input type="range" min="5" max="75" step="5" value="${d.split[key]}" data-act="split" data-k="${key}"></label>`;
      const ok = d.preset !== 'custom' || sum === 100;
      return sheetHead('Objectifs nutritionnels', 'Métabolisme ' + kcal(base.bmr) + ' kcal' + (base.comp ? ' (masse maigre)' : '') + ' · dépense formule ' + kcal(base.tdee) + ' kcal' + (base.adaptive.reliable ? ' · mesurée ' + kcal(base.adaptive.measured) + ' kcal' : '')) + `<div class="form">
        <label class="switch"><input type="checkbox" id="gAd" ${d.adaptive ? 'checked' : ''}><span>Ajuster l'objectif selon ma dépense réelle (journal + pesées, après 2 semaines)</span></label>
        ${hasCompData() ? `<label class="switch"><input type="checkbox" id="gComp" ${d.useComp ? 'checked' : ''}><span>Utiliser ma masse grasse (balance) : métabolisme calculé sur ma masse maigre (Katch-McArdle) et protéines sur la masse maigre${base.comp ? ' · ' + fr(base.comp.lbm) + ' kg de masse maigre (' + fr(base.comp.fat) + ' % de graisse le ' + pkey(base.comp.date).toLocaleDateString('fr-FR') + ')' : ''}</span></label>` : ''}
        <label class="switch"><input type="checkbox" id="gOverride" ${d.override ? 'checked' : ''}><span>Définir mon objectif calorique moi-même</span></label>
        <label class="field"><span>Calories par jour</span><input id="gK" inputmode="numeric" value="${r0(k)}" ${d.override ? '' : 'disabled'}></label>
        <label class="field"><span>Répartition des macros</span><select id="gPreset">${Object.entries(E.PRESETS).map(([id, x]) => `<option value="${id}" ${d.preset === id ? 'selected' : ''}>${x.label} (P ${Math.round(x.p * 100)} / G ${Math.round(x.c * 100)} / L ${Math.round(x.f * 100)} %)</option>`).join('')}
          <option value="custom" ${d.preset === 'custom' ? 'selected' : ''}>Personnalisée</option></select></label>
        ${d.preset === 'custom' ? sl('c', 'Glucides') + sl('p', 'Protéines') + sl('f', 'Lipides') + `<p class="${sum === 100 ? 'muted' : 'warn-text'}">Total : ${sum} %${sum === 100 ? '' : ' (doit faire 100 %)'}</p>` : ''}
        <p class="recipe-total">Par jour : <b>${kcal(k)} kcal</b> · G ${m.c} g · P ${m.p} g · L ${m.f} g${comp ? '<br><span class="muted small">Protéines au moins ' + fr(E.proteinPerLbm(p.goal)) + ' g par kg de masse maigre (' + fr(comp.lbm) + ' kg).</span>' : p.goal === 'cut' ? '<br><span class="muted small">Mode sèche : protéines au moins 1,8 g/kg.</span>' : ''}</p>
        <label class="field"><span>Calories des séances rendues à l'objectif</span><select id="gEx">${[[0, 'Aucune'], [50, '50 % (conseillé)'], [75, '75 %'], [100, '100 %']].map(([v, l]) => `<option value="${v}" ${+d.exPct === v ? 'selected' : ''}>${l}</option>`).join('')}</select></label>
        <p class="muted small">Les estimations de dépense sont généreuses : « manger sa séance » est la première cause de plateau.</p>
        <label class="switch"><input type="checkbox" id="gWA" ${d.waterAuto ? 'checked' : ''}><span>Objectif d'eau automatique : ${fr(E.waterBaseMl(p.sex, w) / 1000, 2)} L les jours sans sport (repères EFSA, hors eau des aliments), plus la sueur estimée de tes séances</span></label>
        <div class="grid2">${d.waterAuto ? '' : `<label class="field"><span>Objectif d'eau (ml)</span><input id="gW" inputmode="numeric" value="${d.water}"></label>`}
        <label class="field"><span>Taille d'un verre (ml)</span><input id="gG" inputmode="numeric" value="${d.glass}"></label></div>
        <label class="field"><span>Objectif de pas</span><input id="gS" inputmode="numeric" value="${d.steps}"></label>
      </div><div class="sheet-actions"><button class="btn grow" data-act="saveGoals" ${ok ? '' : 'disabled'}>${icon('check')}Enregistrer</button></div>`;
    }, {
      data: { override: !!p.kcalOverride, kcal: p.kcalOverride || goals().calc, preset: p.preset || 'balanced', split: Object.assign({}, p.split),
        adaptive: p.adaptive !== false, useComp: p.useComp !== false, exPct: p.exercisePct, waterAuto: p.waterAuto, water: p.waterGoal, glass: p.glass, steps: p.stepsGoal },
      mount: s => {
        const keep = () => { const d = s.data; const g = id => $('#' + id, s.el);
          d.override = g('gOverride').checked; if (d.override) d.kcal = num(g('gK').value) || d.kcal;
          d.adaptive = g('gAd').checked; if (g('gComp')) d.useComp = g('gComp').checked; d.preset = g('gPreset').value; d.exPct = +g('gEx').value; d.waterAuto = g('gWA').checked;
          if (g('gW')) d.water = num(g('gW').value) || d.water;
          d.glass = num(g('gG').value) || d.glass; d.steps = num(g('gS').value) || d.steps; };
        s.data.keep = keep;
        ['gOverride', 'gAd', 'gComp', 'gPreset', 'gWA', 'gEx'].forEach(id => $('#' + id, s.el) && $('#' + id, s.el).addEventListener('change', () => { keep(); s.refresh(); }));
        s.el.querySelectorAll('input[type=range]').forEach(r => r.addEventListener('input', () => { keep(); s.data.split[r.dataset.k] = Number(r.value); s.refresh(); }));
      }
    });
  }

  function openManageFoods() {
    openSheet(() => sheetHead('Mes aliments et recettes') + `
      <h4 class="sec">Recettes</h4><ul class="entries">${S.recipes.map(r => { const f = recipeFood(r); return `<li data-act="editRecipe" data-id="${r.id}"><div class="grow"><b>${esc(r.name)}</b><span class="muted">${r.items.length} ingrédient(s) · ${r.servings} portion(s)</span></div><span class="kc">${kcal(N.forGrams(f.per100, f.portions[0].g).e)}</span></li>`; }).join('') || '<li class="empty">Aucune recette.</li>'}</ul>
      <button class="btn ghost wide" data-act="newRecipe">${icon('plus')}Nouvelle recette</button>
      <h4 class="sec">Mes aliments</h4><ul class="entries">${S.foods.map(f => `<li data-act="editCustomId" data-id="${f.id}"><div class="grow"><b>${esc(f.name)}</b><span class="muted">${esc(f.brand || '')} ${f.barcode ? '· ' + f.barcode : ''}</span></div><span class="kc">${kcal(f.per100.e)}</span></li>`).join('') || '<li class="empty">Aucun aliment personnel.</li>'}</ul>
      <button class="btn ghost wide" data-act="newFood">${icon('plus')}Créer un aliment</button>
      ${Object.keys(S.off).length ? `<h4 class="sec">Produits scannés (Open Food Facts)</h4><ul class="entries">${Object.values(S.off).map(f => `<li><div class="grow"><b>${esc(f.name)}</b><span class="muted">${esc(f.brand || '')} · ${f.barcode}</span></div><button class="icon-btn" data-act="delOff" data-code="${f.barcode}" aria-label="Supprimer">${icon('trash')}</button></li>`).join('')}</ul>` : ''}`,
    { live: true });
  }

  const PRIVACY_URL = 'https://docs.google.com/document/d/1VvGzBh47u9nN8BlWkMAGq6YrBVnhbmG-kdH4GWH0DHY/view';
  function openAbout() {
    openSheet(() => sheetHead('À propos de Calorys', 'Version ' + APP_VERSION + ' · QMTech') + `<div class="prose">
      <p>Calorys est un compteur de calories et un journal alimentaire qui fonctionne entièrement hors ligne. Tes données restent sur ton appareil : pas de compte, pas de serveur, pas de publicité.</p>
      <h4>Sources et licences</h4>
      <ul><li><b>Table Ciqual 2025</b> : ANSES, composition nutritionnelle de ${N.ciqual.size.toLocaleString('fr-FR')} aliments. Licence Ouverte / Open Licence Etalab 2.0.</li>
      <li><b>Open Food Facts</b> (recherche en ligne et codes-barres, facultatif) : base collaborative sous licence ODbL, contenus sous licence Database Contents. openfoodfacts.org</li>
      <li><b>ZXing</b> (lecture des codes-barres) : licence Apache 2.0.</li>
      <li><b>Dépense des activités</b> : valeurs MET du Compendium of Physical Activities.</li>
      ${P.kind === 'windows' ? '<li><b>Neutralinojs</b> : licence MIT.</li>' : ''}</ul>
      <h4>Calculs</h4><p>Métabolisme de base : équation de Mifflin-St Jeor. Objectif : dépense journalière ajustée de 7 700 kcal par kg visé, sans descendre sous 1 200 kcal (femme) ou 1 500 kcal (homme).</p>
      <p class="muted">Calorys ne remplace pas l'avis d'un médecin ou d'un diététicien.</p>
      <h4>Confidentialité</h4><p>Pas de compte, pas de publicité, pas de traceur : tes données restent sur ton appareil. Seules les fonctions facultatives (catalogue, recherche Open Food Facts, analyse photo par IA avec ta clé) se connectent à Internet.</p>
      <p><button class="btn ghost" data-act="openLink" data-url="${PRIVACY_URL}">Lire la politique de confidentialité</button></p>
      ${P.kind === 'windows' ? `<h4>Raccourcis clavier</h4><p>← / → : jour précédent / suivant · N ou Ctrl+F : ajouter un aliment · T : aujourd'hui · Ctrl+S : sauvegarde · Échap : fermer.<br>Tu peux aussi glisser un fichier de sauvegarde .json dans la fenêtre pour le restaurer.</p>` : ''}
      </div>`);
  }

  /* ---------- Accueil (onboarding) ---------- */
  function renderOnboarding() {
    const o = ui.ob || (ui.ob = JSON.parse(JSON.stringify(defaults().profile)));
    const st = ui.obStep;
    const steps = 5;
    const dots = `<div class="ob-dots">${Array.from({ length: steps }, (_, i) => `<i class="${i <= st ? 'on' : ''}"></i>`).join('')}</div>`;
    const nav = (next, label) => `<div class="ob-nav">${st ? '<button class="btn ghost" data-act="obBack">Retour</button>' : ''}<button class="btn grow" data-act="${next || 'obNext'}">${label || 'Continuer'}</button></div>`;
    let body = '';
    if (st === 0) body = `<div class="ob-hero"><img src="img/icon.svg" alt=""><h1>Bienvenue sur Calorys</h1><p>Compte tes calories, suis tes repas, ton eau, ton poids et ton jeûne. Tout reste sur ton appareil, même sans connexion.</p></div>
      <label class="field"><span>Ton prénom (facultatif)</span><input id="ob_name" value="${esc(o.name)}"></label>` + nav(null, 'Commencer') +
      (P.kind !== 'web' || location.protocol === 'http:' ? `<button class="link center-link" data-act="syncFirst">Déjà utilisateur sur un autre appareil ? Récupérer mes données</button>` : '');
    if (st === 1) body = `<h2>Parle-nous de toi</h2><p class="muted">Pour calculer tes besoins énergétiques.</p>
      <div class="seg wide">${[['m', 'Homme'], ['f', 'Femme']].map(([v, l]) => `<button class="${o.sex === v ? 'on' : ''}" data-act="obSet" data-k="sex" data-v="${v}">${l}</button>`).join('')}</div>
      <div class="grid3"><label class="field"><span>Âge</span><input id="ob_age" inputmode="numeric" value="${o.age}"></label>
      <label class="field"><span>Taille (cm)</span><input id="ob_height" inputmode="numeric" value="${o.height}"></label>
      <label class="field"><span>Poids (kg)</span><input id="ob_weight" inputmode="decimal" value="${fr(o.weight)}"></label></div>` + nav();
    if (st === 2) body = `<h2>Ton niveau d'activité</h2><p class="muted">En dehors des activités que tu ajouteras au journal.</p>
      <div class="choices">${ACTIVITY_LEVELS.map(a => `<button class="choice ${o.activity === a[0] ? 'on' : ''}" data-act="obSet" data-k="activity" data-v="${a[0]}"><b>${a[1]}</b><span>${a[2]}</span></button>`).join('')}</div>` + nav();
    if (st === 3) body = `<h2>Ton objectif</h2>
      <div class="choices">${[['lose', 'Perdre du poids', ''], ['maintain', 'Maintenir mon poids', ''], ['gain', 'Prendre du poids / du muscle', ''], ['cut', 'Faire le poids', 'Atteindre une catégorie pour une pesée officielle (compétition)']].map(([v, l, h]) => `<button class="choice ${o.goal === v ? 'on' : ''}" data-act="obSet" data-k="goal" data-v="${v}"><b>${l}</b>${h ? `<span>${h}</span>` : ''}</button>`).join('')}</div>
      ${o.goal !== 'maintain' ? `<div class="grid2"><label class="field"><span>${o.goal === 'cut' ? 'Poids de la catégorie (kg)' : 'Poids cible (kg)'}</span><input id="ob_targetWeight" inputmode="decimal" value="${fr(o.targetWeight)}"></label>
      ${o.goal === 'cut' ? `<label class="field"><span>Date de la pesée</span><input id="ob_weighIn" type="date" min="${addDays(today(), 1)}" value="${o.weighIn || addDays(today(), 42)}"></label>`
        : `<label class="field"><span>Rythme</span><select id="ob_pace">${[0.25, 0.5, 0.75, 1].map(v => `<option value="${v}" ${v === o.pace ? 'selected' : ''}>${fr(v, 2)} kg / semaine</option>`).join('')}</select></label>`}</div>` : ''}` + nav();
    if (st === 4) {
      const b = E.bmr(o.sex, o.weight, o.height, o.age), theo = E.tdee(o.sex, o.weight, o.height, o.age, o.activity);
      const cut = o.goal === 'cut' && o.weighIn ? E.cutPlan(o, o.weight, theo, b) : null;
      const target = cut ? cut.target : E.dailyTarget(theo, o.goal, o.goal === 'maintain' ? 0 : o.pace, o.sex, b);
      const preset = presetFor(o.goal);
      const m = E.macros(target, E.PRESETS[preset], o.weight, o.goal === 'cut' ? 1.8 : 0);
      const info = E.describe(target, theo, b, cut ? Math.min(cut.required, cut.safe) : o.pace, o.weight);
      const g = { kcal: target, bmr: Math.round(b), tdee: Math.round(theo) };
      const diff = Math.abs(o.weight - o.targetWeight);
      const weeks = o.goal === 'maintain' || o.goal === 'cut' || !diff ? 0 : Math.ceil(diff / o.pace);
      const eta = weeks ? new Date(Date.now() + weeks * 7 * 86400000).toLocaleDateString('fr-FR', { month: 'long', year: 'numeric' }) : '';
      body = `<h2>Ton plan${o.name ? ', ' + esc(o.name) : ''}</h2><div class="ob-plan"><div class="big"><b>${kcal(g.kcal)}</b><span>kcal par jour</span></div>
        <div class="grid3 plan-macros"><div class="carb"><b>${m.c} g</b><span>Glucides</span></div><div class="prot"><b>${m.p} g</b><span>Protéines</span></div><div class="fat"><b>${m.f} g</b><span>Lipides</span></div></div>
        <p class="muted">Métabolisme de base ${kcal(g.bmr)} kcal · dépense estimée ${kcal(g.tdee)} kcal${eta ? '<br>Objectif de ' + fr(o.targetWeight) + ' kg vers ' + eta : ''}
        <br>Répartition : ${E.PRESETS[preset].label}</p>
        ${cut ? `<p class="target-note">${icon('target')}<span>${esc(cut.message)}</span></p>` : info.note ? `<p class="target-note">${icon('info')}<span>${esc(info.note)}</span></p>` : ''}
        <p class="muted small">L'objectif se recale ensuite sur ta dépense réelle, mesurée à partir de ton journal et de tes pesées.</p></div>
        <p class="muted small">Tu pourras tout ajuster plus tard dans Profil.</p>` + nav('obDone', 'C\'est parti');
    }
    return `<div class="ob">${dots}${body}</div>`;
  }
  function readOb() {
    const o = ui.ob;
    const v = id => { const el = $('#ob_' + id); return el ? el.value : null; };
    if (v('name') != null) o.name = v('name').trim();
    if (v('age') != null) o.age = Math.min(110, Math.max(12, Math.round(num(v('age')) || o.age)));
    if (v('height') != null) o.height = Math.min(250, Math.max(100, Math.round(num(v('height')) || o.height)));
    if (v('weight') != null) o.weight = Math.min(350, Math.max(30, num(v('weight')) || o.weight));
    if (v('targetWeight') != null) o.targetWeight = num(v('targetWeight')) || o.targetWeight;
    if (v('pace') != null) o.pace = Number(v('pace'));
    if (v('weighIn') != null) o.weighIn = v('weighIn');
  }
  const presetFor = goal => (goal === 'cut' ? 'cut' : goal === 'gain' ? 'bulk' : 'balanced');

  /* ---------- Recettes (bibliothèque Nutravyn + recettes perso) ---------- */
  const RECIPE_TAGS = [['all', 'Toutes'], ['fav', 'Favorites'], ['mine', 'Mes recettes'], ['petit-dej', 'Petit-déj'], ['proteine', 'Protéinées'],
    ['rapide', 'Rapides'], ['seche', 'Sèche'], ['prise de masse', 'Prise de masse'], ['healthy', 'Healthy'], ['low-carb', 'Low-carb'],
    ['vegetarien', 'Végétarien'], ['batch', 'Batch cooking'], ['plaisir', 'Plaisir'], ['dessert', 'Desserts'], ['collation', 'Collations']];
  function renderRecipes() {
    const q = N.norm(ui.rq || ''), tag = ui.rtag || 'all';
    let list = [];
    if (tag === 'mine') list = S.recipes.map(r => ({ mine: true, r, f: recipeFood(r) }));
    else {
      list = NV.recipes.filter(r => tag === 'all' || (tag === 'fav' ? S.favRecipes.includes(r.id) : r.tags.includes(tag))).map(r => ({ r, f: foodByKey('nr:' + r.id) }));
      if (tag === 'all') list = S.recipes.map(r => ({ mine: true, r, f: recipeFood(r) })).concat(list);
    }
    if (q) list = list.filter(x => N.norm(x.r.name).includes(q) || (x.r.tags || []).some(t => N.norm(t).includes(q)));
    const shop = S.shopping.filter(i => !i.done).length;
    let h = `<div class="topbar"><h1>Recettes</h1><button class="chip" data-act="shopping">${icon('cart')}Courses${shop ? ' (' + shop + ')' : ''}</button></div>
      <button class="plan-banner" data-act="plan">${icon('recipe')}<span class="grow"><b>Ma semaine petit budget</b><span>Journées toutes prêtes et liste de courses à moins de 40 €</span></span>${icon('chevR')}</button>
      <div class="search">${icon('search')}<input id="rcQ" type="search" placeholder="Rechercher une recette" value="${esc(ui.rq || '')}" aria-label="Rechercher une recette"></div>
      <div class="tabs wrap">${RECIPE_TAGS.map(([id, l]) => `<button class="${tag === id ? 'on' : ''}" data-act="rtag" data-tag="${esc(id)}">${l}</button>`).join('')}</div>`;
    h += list.length ? `<div class="recipe-grid">${list.map(({ r, f, mine }) => {
      const per = f.per100 && f.portions[0] ? N.forGrams(f.per100, f.portions[0].g) : { e: 0, p: 0 };
      const fav = !mine && S.favRecipes.includes(r.id);
      return `<button class="card recipe-card" data-act="${mine ? 'editRecipe' : 'nvRecipe'}" data-id="${r.id}">
        <span class="rc-top"><b>${esc(r.name)}</b>${fav ? icon('star', 'fav-on') : ''}</span>
        <span class="rc-stats"><span><b>${kcal(per.e)}</b> kcal</span><span><b>${r0(per.p)} g</b> prot.</span>${r.minutes ? `<span>${icon('timer')}${r.minutes} min</span>` : ''}</span>
        <span class="rc-tags">${mine ? '<i>Ma recette</i>' : (r.tags || []).slice(0, 3).map(t => `<i>${esc(t)}</i>`).join('')}</span></button>`;
    }).join('')}</div>` : '<p class="empty">Aucune recette ne correspond.</p>';
    h += `<button class="btn ghost wide" data-act="newRecipe">${icon('plus')}Créer ma recette</button>`;
    return h;
  }
  function openNvRecipe(id, meal) {
    const r = NV_RECIPES.get(+id);
    if (!r) return;
    openSheet(s => {
      const k = s.data.servings / r.servings;
      const f = foodByKey('nr:' + r.id), portion = f.portions[0].g;
      const per = N.forGrams(f.per100, portion);
      const fav = S.favRecipes.includes(r.id);
      return sheetHead(esc(r.name), (r.minutes ? r.minutes + ' min · ' : '') + r.servings + ' portion(s) · ' + (r.tags || []).join(', ')) + `
        <div class="food-hero"><div class="food-kcal"><b>${kcal(per.e)}</b><span>kcal / portion</span></div>
          <div class="food-macros"><div class="fm carb"><b>${fr(per.c)} g</b><span>Glucides</span></div><div class="fm prot"><b>${fr(per.p)} g</b><span>Protéines</span></div><div class="fm fat"><b>${fr(per.f)} g</b><span>Lipides</span></div></div>
          <button class="icon-btn star ${fav ? 'on' : ''}" data-act="nvFav" aria-label="Favori">${icon('star')}</button></div>
        <div class="row gap servings"><span class="grow"><b>Ingrédients</b></span><button class="icon-btn" data-act="nvServ" data-n="-1" aria-label="Moins">${icon('minus')}</button>
          <b>${s.data.servings} portion(s)</b><button class="icon-btn" data-act="nvServ" data-n="1" aria-label="Plus">${icon('plus')}</button></div>
        <ul class="entries ing">${r.items.map(([fid, g]) => { const bf = BASE.get('n:' + fid); return `<li><div class="grow"><b>${esc(bf ? bf.name : 'Ingrédient')}</b></div><span class="kc">${fr(g * k, 0)} g</span></li>`; }).join('')}</ul>
        ${r.steps.length ? `<h4 class="sec">Préparation</h4><ol class="steps">${r.steps.map(t => `<li>${esc(t)}</li>`).join('')}</ol>` : ''}
        <label class="field"><span>Ajouter au journal</span><select id="nvMeal">${MEALS.map(m => `<option value="${m.id}" ${m.id === s.data.meal ? 'selected' : ''}>${m.label}</option>`).join('')}</select></label>
        <div class="sheet-actions"><button class="btn ghost" data-act="nvShop">${icon('cart')}Courses</button><button class="btn ghost" data-act="nvCopy" title="Copier dans mes recettes pour la modifier">${icon('copy')}Copier</button>
        <button class="btn grow" data-act="nvLog">${icon('plus')}1 portion</button></div>`;
    }, { data: { r, servings: r.servings, meal: meal || defaultMeal() }, mount: s => { $('#nvMeal', s.el).addEventListener('change', e => { s.data.meal = e.target.value; }); } });
  }
  function addToShopping(items, source) {
    for (const [name, g] of items) {
      const ex = S.shopping.find(i => !i.done && N.norm(i.name) === N.norm(name));
      if (ex) { ex.g += g; if (!ex.from.includes(source)) ex.from.push(source); }
      else S.shopping.push({ id: uid(), name, g, done: false, from: [source] });
    }
    save();
  }
  function openShopping() {
    openSheet(() => {
      const todo = S.shopping.filter(i => !i.done), done = S.shopping.filter(i => i.done);
      const row = i => `<li class="shop ${i.done ? 'done' : ''}" data-act="shopToggle" data-id="${i.id}"><span class="check">${i.done ? icon('check') : ''}</span>
        <div class="grow"><b>${esc(i.name)}</b><span class="muted">${i.from.map(esc).join(', ')}</span></div><span class="kc">${i.g ? fr(i.g, 0) + ' g' : ''}</span></li>`;
      return sheetHead('Liste de courses', todo.length + ' article(s) à acheter') + `
        <div class="row gap"><input id="shopNew" class="grow field-input" placeholder="Ajouter un article"><button class="btn" data-act="shopAdd">${icon('plus')}</button></div>
        <ul class="entries">${todo.map(row).join('') || '<li class="empty">Ajoute des recettes ou des articles à ta liste.</li>'}</ul>
        ${done.length ? `<h4 class="sec">Dans le panier</h4><ul class="entries">${done.map(row).join('')}</ul>` : ''}
        <div class="sheet-actions">${done.length ? `<button class="btn ghost" data-act="shopClear">${icon('trash')}Retirer cochés</button>` : ''}
        <button class="btn grow" data-act="shopShare" ${todo.length ? '' : 'disabled'}>${icon('share')}${P.canShare() ? 'Partager' : 'Copier'} la liste</button></div>`;
    }, { live: true, mount: s => { const i = $('#shopNew', s.el); i.addEventListener('keydown', e => { if (e.key === 'Enter') A.shopAdd(); }); } });
  }

  /* ---------- Progression (ceintures, badges, défis) ---------- */
  function openProgress() {
    openSheet(() => {
      const gm = game();
      return sheetHead('Ma progression', kcal(gm.xp) + ' XP · série de ' + gm.streak + ' jour(s) · record ' + gm.best) + `
        <div class="belt-hero" style="--belt:${gm.belt.color}"><span class="belt-big">${icon('belt')}</span><div><b>Ceinture ${gm.belt.label.toLowerCase()}</b>
          <span class="muted">${gm.next ? kcal(gm.toNext) + ' XP avant la ceinture ' + gm.next.label.toLowerCase() : 'Grade maximum : respect.'}</span>
          <i class="belt-prog"><i style="width:${Math.round(gm.progress * 100)}%"></i></i>
          <span class="muted small">Bonus de série × ${gm.multiplier.toFixed(2).replace('.', ',')} (plafonné à × 1,5). Casser une série ne fait perdre aucun XP.</span></div></div>
        <h4 class="sec">Défis de la semaine</h4>
        <ul class="entries">${gm.quests.map(q => `<li><div class="grow"><b>${q.label}</b><i class="belt-prog q"><i style="width:${Math.round(q.ratio * 100)}%"></i></i></div><span class="kc ${q.done ? 'ok' : ''}">${q.done ? icon('check') : q.progress + '/' + q.target}</span><span class="muted small">+${q.reward}</span></li>`).join('')}</ul>
        <h4 class="sec">Badges (${gm.badges.size}/${E.BADGES.length})</h4>
        <div class="badges">${E.BADGES.map(b => `<div class="badge ${gm.badges.has(b.code) ? 'on' : ''}">${icon('trophy')}<b>${b.label}</b><span>${b.hint}</span></div>`).join('')}</div>
        <h4 class="sec">Grades</h4>
        <div class="belts">${E.BELTS.map(b => `<span class="belt-step ${gm.xp >= b.xp ? 'on' : ''}" style="--belt:${b.color}"><i></i>${b.label}<small>${kcal(b.xp)}</small></span>`).join('')}</div>
        <h4 class="sec">Barème</h4>
        <p class="muted small">${Object.entries(E.XP).map(([k, v]) => E.XP_LABELS[k] + ' +' + v).join(' · ')}. Seuls les comportements sont récompensés, jamais un déficit plus creux que prévu.</p>`;
    });
  }

  /* ---------- Catalogue hors ligne ---------- */
  function openCatalog() {
    openSheet(() => {
      const st = CAT.status();
      return sheetHead('Catalogue produits hors ligne', st.count.toLocaleString('fr-FR') + ' produits vendus en France · Open Food Facts') + `<div class="prose">
        <p>Le catalogue permet de chercher un produit de marque et de scanner un code-barres <b>sans connexion</b> : en avion, au sous-sol d'un gymnase, partout.</p>
        <ul><li>Téléchargement unique : <b>${st.sizeMb} Mo</b> (Wi-Fi conseillé), ${P.kind === 'android' ? st.dbMb : st.sizeMb} Mo une fois installé.</li>
        <li>Version des données : ${st.version ? pkey(st.version).toLocaleDateString('fr-FR') : '–'}. Chaque morceau est vérifié (empreinte SHA-256).</li>
        <li>Données Open Food Facts, licence ODbL. Les produits sortis après cette date restent trouvables en ligne.</li></ul>
        ${st.state === 'downloading' ? `<div class="dl"><i style="width:${Math.round(st.progress * 100)}%"></i></div><p class="muted">${esc(st.message)} ${Math.round(st.progress * 100)} %</p>` : ''}
        ${st.state === 'error' ? `<p class="warn-text">Échec : ${esc(st.message)}</p>` : ''}
        ${st.state === 'ready' ? `<p class="ok-text">${icon('check')} Installé${st.outdated ? ' (une version plus récente est disponible)' : ''}.</p>` : ''}
        ${st.sessionOnly ? '<p class="warn-text">Ce navigateur n\'a pas assez d\'espace pour le garder : il sera téléchargé à nouveau à la prochaine ouverture. L\'appli Android ou Windows le conserve.</p>' : ''}
      </div><div class="sheet-actions">
        ${st.state === 'ready' ? `<button class="btn ghost danger-text" data-act="catRemove">${icon('trash')}Supprimer</button>` : ''}
        ${st.state !== 'ready' || st.outdated ? `<button class="btn grow" data-act="catInstall" ${st.state === 'downloading' ? 'disabled' : ''}>${icon('download')}${st.state === 'downloading' ? 'Installation…' : st.outdated ? 'Mettre à jour' : 'Installer (' + st.sizeMb + ' Mo)'}</button>` : ''}
      </div>`;
    }, { live: true, onClose: () => setTimeout(render, 0) });
  }

  /* ---------- Analyse photo (Gemini, en ligne, facultative) ---------- */
  const GEMINI_MODELS = ['gemini-3.5-flash-lite', 'gemini-3.1-flash-lite', 'gemini-flash-lite-latest', 'gemini-2.5-flash-lite'];
  const GEMINI_PROMPT = `Tu es un nutritionniste qui estime le contenu d'une assiette à partir d'une photo.
Règles:
- Identifie chaque aliment distinct visible, séparément (pas "assiette composée"). Noms en français.
- Estime la masse en grammes avec les repères visibles (assiette ~26 cm, couverts, verre, main) et précise dans "note" le repère utilisé.
- Donne les valeurs POUR LA PORTION ESTIMÉE, pas pour 100 g.
- Les sauces, huiles de cuisson et matières grasses visibles comptent comme des aliments à part entière.
- confidence: 0.9 si l'aliment et la portion sont évidents, 0.5 si la portion est incertaine, 0.3 si l'aliment lui-même est ambigu.
- Si la photo ne contient pas de nourriture, renvoie une liste foods vide.
- Ne surestime pas : en cas de doute sur la portion, donne la fourchette basse et signale-le dans "note".`;
  const GEMINI_SCHEMA = { type: 'OBJECT', properties: { meal_guess: { type: 'STRING' }, foods: { type: 'ARRAY', items: { type: 'OBJECT',
    properties: { name: { type: 'STRING' }, grams: { type: 'NUMBER' }, kcal: { type: 'NUMBER' }, protein_g: { type: 'NUMBER' }, carbs_g: { type: 'NUMBER' },
      fat_g: { type: 'NUMBER' }, confidence: { type: 'NUMBER' }, note: { type: 'STRING' } },
    required: ['name', 'grams', 'kcal', 'protein_g', 'carbs_g', 'fat_g', 'confidence'] } } }, required: ['foods'] };
  /* Essaie les modèles dans l'ordre : on passe au suivant si le modèle n'existe pas (ou plus), est saturé ou en
     quota dépassé ; on s'arrête sur une vraie erreur (clé refusée, demande invalide). Délai maximum 90 s par essai. */
  async function geminiPost(body) {
    const key = S.settings.geminiKey, payload = JSON.stringify(body);
    let last = null;
    for (const model of GEMINI_MODELS) {
      const ctl = typeof AbortController !== 'undefined' ? new AbortController() : null;
      const timer = ctl ? setTimeout(() => ctl.abort(), 90000) : null;
      let r;
      try {
        // Clé dans un en-tête, pas dans l'adresse (les adresses finissent dans les journaux réseau).
        r = await fetch('https://generativelanguage.googleapis.com/v1beta/models/' + model + ':generateContent',
          { method: 'POST', headers: { 'Content-Type': 'application/json', 'x-goog-api-key': key }, body: payload, signal: ctl ? ctl.signal : undefined });
      } catch (e) {
        clearTimeout(timer);
        if (e && e.name === 'AbortError') { last = { timeout: true }; continue; }
        throw e;
      }
      clearTimeout(timer);
      if (r.ok) return r;
      const msg = await googleMsg(r.clone());
      last = r;
      if ([404, 429, 500, 502, 503, 504].includes(r.status)) continue;
      if ((r.status === 400 || r.status === 403) && /model|not found|no longer|not available|not supported|unsupported|deprecat/i.test(msg) && !/api key/i.test(msg)) continue;
      return r;
    }
    if (last && last.timeout) throw new Error('Gemini ne répond pas (délai dépassé). Vérifie ta connexion et réessaie.');
    return last;
  }
  async function googleMsg(r) { try { const j = await r.json(); return (j.error && j.error.message) || ''; } catch (e) { return ''; } }
  /* Erreur HTTP de Gemini → message clair. */
  async function geminiError(r, what) {
    const msg = await googleMsg(r);
    if (r.status === 429) return new Error('Quota Gemini atteint sur tous les modèles. Réessaie dans quelques minutes, ou demain.' + (msg ? ' (' + msg.slice(0, 160) + ')' : ''));
    if ((r.status === 400 || r.status === 403) && /api key|api_key|permission|unregistered|referer/i.test(msg)) return new Error('Clé API refusée par Google (' + r.status + '). Vérifie-la dans Profil > Analyse photo (Gemini). ' + msg.slice(0, 200));
    if (r.status >= 500) return new Error('Gemini est indisponible pour le moment (' + r.status + '). Réessaie dans un moment.');
    return new Error(what + ' (erreur ' + r.status + '). ' + msg.slice(0, 240));
  }
  /* Texte de la réponse : on assemble les morceaux (hors « réflexion ») et on retire les balises de code. */
  function geminiText(root) {
    const c = (root.candidates || [])[0];
    if (!c) return { block: (root.promptFeedback && root.promptFeedback.blockReason) || 'vide' };
    const text = ((c.content || {}).parts || []).filter(p => !p.thought && typeof p.text === 'string').map(p => p.text).join('').trim()
      .replace(/^```[a-zA-Z]*\n?/, '').replace(/```$/, '').trim();
    return { text, finish: c.finishReason || '' };
  }
  async function geminiAnalyze(b64, mime, hint) {
    let r;
    try {
      r = await geminiPost({ system_instruction: { parts: [{ text: GEMINI_PROMPT }] },
        contents: [{ role: 'user', parts: [{ text: hint ? 'Analyse ce repas. Indice de l\'utilisateur : ' + hint : 'Analyse ce repas.' }, { inline_data: { mime_type: mime, data: b64 } }] }],
        generationConfig: { temperature: 0.2, responseMimeType: 'application/json', responseSchema: GEMINI_SCHEMA } });
    } catch (e) { throw new Error(e && /Gemini/.test(e.message) ? e.message : 'Pas de réseau. Saisis le repas à la main, tu pourras rescanner plus tard.'); }
    if (!r) throw new Error('Aucun modèle Gemini disponible actuellement. Saisis le repas à la main.');
    if (!r.ok) throw await geminiError(r, 'Analyse échouée');
    let root;
    try { root = await r.json(); } catch (e) { throw new Error('Réponse de Gemini illisible.'); }
    const gt = geminiText(root);
    if (gt.block) throw new Error(gt.block !== 'vide' ? 'Photo refusée par Gemini (' + gt.block + '). Recadre sur l\'assiette seule.' : 'Aucun aliment reconnu sur cette photo.');
    const text = gt.text;
    let payload;
    try { payload = JSON.parse(text); } catch (e) { throw new Error('Réponse de Gemini illisible. Réessaie, ou saisis le repas à la main.'); }
    const foods = (payload.foods || []).map(f => ({ name: String(f.name || 'Aliment').trim(), grams: +f.grams || 0, kcal: +f.kcal || 0, p: +f.protein_g || 0,
      c: +f.carbs_g || 0, f: +f.fat_g || 0, conf: Math.max(0, Math.min(1, +f.confidence || 0)), note: f.note || '' })).filter(f => f.kcal > 0 && f.grams > 0);
    if (!foods.length) throw new Error('Pas de nourriture détectée. Recadre l\'assiette de trois quarts, avec un couvert visible pour l\'échelle.');
    return { foods, guess: payload.meal_guess || '' };
  }
  function shrinkImage(file, maxSide) {
    return new Promise((res, rej) => {
      const url = URL.createObjectURL(file), img = new Image();
      img.onload = () => {
        const max = maxSide || 1280, k = Math.min(1, max / Math.max(img.width, img.height));
        const cv = document.createElement('canvas'); cv.width = Math.round(img.width * k); cv.height = Math.round(img.height * k);
        cv.getContext('2d').drawImage(img, 0, 0, cv.width, cv.height);
        URL.revokeObjectURL(url);
        res(cv.toDataURL('image/jpeg', 0.85));
      };
      img.onerror = () => { URL.revokeObjectURL(url); rej(new Error('Image illisible.')); };
      img.src = url;
    });
  }
  function openGeminiKey(after) {
    openSheet(() => sheetHead('Analyse photo des repas', 'Avec Gemini (Google), en ligne') + `<div class="prose">
      <p>Prends ton assiette en photo : chaque aliment est reconnu avec sa portion estimée, puis tu corriges avant d'ajouter.</p>
      <ul><li>Il faut une clé API gratuite Google AI Studio : <b>aistudio.google.com/apikey</b>. Elle reste enregistrée uniquement sur cet appareil.</li>
      <li>Palier gratuit : environ 1 000 analyses par jour, largement assez.</li>
      <li>Vie privée : sur le palier gratuit, Google peut utiliser tes photos pour améliorer ses modèles. Le reste de Calorys ne fait aucun envoi.</li></ul></div>
      <label class="field"><span>Clé API Gemini</span><input id="gemKey" value="${esc(S.settings.geminiKey)}" placeholder="AIza…" autocomplete="off" spellcheck="false"></label>
      <div class="sheet-actions">${S.settings.geminiKey ? `<button class="btn ghost danger-text" data-act="gemDel">${icon('trash')}Effacer</button>` : ''}
      <button class="btn ghost" data-act="gemTest">Tester</button><button class="btn grow" data-act="gemSave">${icon('check')}Enregistrer</button></div>`, { data: { after } });
  }
  function openPhotoReview(res, meal, dataUrl) {
    openSheet(s => {
      const d = s.data;
      const tot = d.items.reduce((a, x) => a + x.kcal * x.k, 0);
      return sheetHead('Repas détecté', (d.guess ? esc(d.guess) + ' · ' : '') + kcal(tot) + ' kcal · vérifie les portions') + `
        <img class="photo-prev" src="${d.img}" alt="">
        <ul class="entries ing">${d.items.map((x, i) => `<li><div class="grow"><b>${esc(x.name)}</b><span class="muted">${kcal(x.kcal * x.k)} kcal · P ${fr(x.p * x.k)} G ${fr(x.c * x.k)} L ${fr(x.f * x.k)}
          · <i class="conf c${x.conf >= 0.8 ? 3 : x.conf >= 0.5 ? 2 : 1}">${x.conf >= 0.8 ? 'sûr' : x.conf >= 0.5 ? 'portion incertaine' : 'à vérifier'}</i>${x.note ? ' · ' + esc(x.note) : ''}</span></div>
          <input class="g-input" inputmode="decimal" data-act="aiG" data-i="${i}" value="${fr(x.grams * x.k, 0)}" aria-label="Grammes"><span class="muted">g</span>
          <button class="icon-btn" data-act="aiDel" data-i="${i}" aria-label="Retirer">${icon('trash')}</button></li>`).join('')}</ul>
        <div class="row gap"><input id="aiHint" class="grow field-input" placeholder="Précision (ex. : riz complet, sans sauce)" value="${esc(d.hint || '')}"><button class="btn ghost" data-act="aiRetry">Réanalyser</button></div>
        <label class="field"><span>Repas</span><select id="aiMeal">${MEALS.map(m => `<option value="${m.id}" ${m.id === d.meal ? 'selected' : ''}>${m.label}</option>`).join('')}</select></label>
        <div class="sheet-actions"><button class="btn grow" data-act="aiAdd" ${d.items.length ? '' : 'disabled'}>${icon('check')}Ajouter ${d.items.length} aliment(s)</button></div>`;
    }, { data: { items: res.foods.map(x => Object.assign({ k: 1 }, x)), guess: res.guess, meal, img: dataUrl },
      mount: s => { $('#aiMeal', s.el).addEventListener('change', e => { s.data.meal = e.target.value; }); } });
  }
  async function runPhoto(file, meal, hint, sheet) {
    let dataUrl;
    try { dataUrl = await shrinkImage(file); } catch (e) { toast(e.message); return; }
    ui.lastPhoto = { file, meal };
    const wait = sheet || openSheet(() => sheetHead('Analyse en cours…', 'Gemini identifie les aliments') + `<img class="photo-prev" src="${dataUrl}" alt=""><div class="dl busy"><i></i></div>`);
    try {
      const res = await geminiAnalyze(dataUrl.split(',')[1], 'image/jpeg', hint);
      closeSheet(wait);
      openPhotoReview(res, meal, dataUrl);
    } catch (e) { closeSheet(wait); toast(e.message); }
  }

  /* ---------- Rapport du jour (imprimable / PDF) ---------- */
  function reportHtml(k) {
    const g = goals(), t = dayTotals(k), d = dayGet(k), w = S.weights.find(x => x.date === k);
    const row = (l, v) => `<div><span>${l}</span><b>${v}</b></div>`;
    let h = `<div class="report"><header><div><b>CALORYS</b><span>Rapport journalier</span></div><div class="r-date">${dayLabel(k)}<br>${pkey(k).toLocaleDateString('fr-FR', { day: 'numeric', month: 'long', year: 'numeric' })}</div></header>
      <div class="r-grid">${row('Calories', kcal(t.eaten) + ' / ' + kcal(g.kcal) + ' kcal')}${row('Brûlées', kcal(t.burned) + ' kcal')}${row('Eau', fr(t.water / 1000, 2) + ' L')}${w ? row('Poids', fr(w.kg) + ' kg') : ''}</div>
      <div class="r-grid">${row('Protéines', r0(t.n.p) + ' / ' + g.p + ' g')}${row('Glucides', r0(t.n.c) + ' / ' + g.c + ' g')}${row('Lipides', r0(t.n.f) + ' / ' + g.f + ' g')}${row('Fibres', fr(t.n.fi) + ' g')}</div>
      <h3>Journal alimentaire</h3>`;
    let any = false;
    for (const m of MEALS) {
      const list = d.meals[m.id] || [];
      if (!list.length) continue;
      any = true;
      h += `<h4>${m.label} <span>${kcal(list.reduce((a, e) => a + (e.n.e || 0), 0))} kcal</span></h4><table>${list.map(e => `<tr><td>${esc(e.name)}</td><td>${entryQty(e)}</td><td>P${r0(e.n.p)} G${r0(e.n.c)} L${r0(e.n.f)}</td><td>${kcal(e.n.e)} kcal</td></tr>`).join('')}</table>`;
    }
    if (!any) h += '<p>Rien de noté ce jour-là.</p>';
    h += '<h3>Sport</h3>' + ((d.acts || []).length ? `<table>${d.acts.map(a => `<tr><td>${esc(a.name)}</td><td>${a.min ? a.min + ' min' : ''}</td><td>${a.rpe ? 'RPE ' + a.rpe + '/10' : ''}</td><td>${kcal(a.kcal)} kcal</td></tr>`).join('')}</table>` : '<p>Aucune séance notée.</p>');
    const fasts = S.fasting.history.filter(f => dkey(new Date(f.end)) === k);
    if (fasts.length) h += '<h3>Jeûne</h3>' + fasts.map(f => `<p>${f.plan} : ${dur(f.end - f.start)}${f.end - f.start >= f.goalH * 3600000 ? ' (objectif atteint)' : ''}</p>`).join('');
    h += `<footer>${esc(S.profile.name || 'Calorys')} · généré le ${new Date().toLocaleString('fr-FR')}</footer></div>`;
    return h;
  }
  function openReport() {
    openSheet(() => sheetHead('Rapport du jour', dayLabel(ui.date)) + reportHtml(ui.date) + `
      <div class="sheet-actions"><button class="btn grow" data-act="printReport">${icon('download')}Imprimer / enregistrer en PDF</button></div>`, { full: true });
  }

  /* ---------- Courbes à pastilles (composition, mensurations, force) ---------- */
  /* metrics : [clé, libellé, unité, lecture(row), couleur, sens favorable 'up' | 'down' | ''] ; rows : [{date, …}] triées. */
  function seriesExplorer(id, metrics, rows, since, dflt, target) {
    const avail = metrics.filter(m => rows.some(w => m[3](w) != null));
    if (!avail.length) return '';
    const sel = (ui.ser || (ui.ser = {}))[id];
    const cur = avail.find(m => m[0] === sel) || avail.find(m => m[0] === dflt) || avail[0];
    const [key, label, unit, get, color, better] = cur;
    const pts = rows.filter(w => get(w) != null).map(w => ({ date: w.date, v: get(w) }));
    const inRange = pts.filter(x => pkey(x.date).getTime() >= since);
    const shown = inRange.length >= 2 ? inRange : pts.slice(-30);
    const r1 = v => Math.round(v * 10) / 10, last = shown[shown.length - 1], first = shown[0];
    const d = shown.length > 1 ? last.v - first.v : 0;
    const tone = Math.abs(d) < 0.05 || !better ? '' : (better === 'down' ? d < 0 : d > 0) ? 'good' : 'bad';
    const vals = shown.map(x => x.v);
    const chart = shown.length >= 2
      ? C.line(shown.map(x => ({ x: pkey(x.date).getTime(), y: r1(x.v), title: pkey(x.date).toLocaleDateString('fr-FR') + ' : ' + fr(r1(x.v)) + (unit ? ' ' + unit : '') })), target && target(key) || null, { label })
      : '<p class="empty">Il faut au moins deux mesures pour tracer la courbe.</p>';
    const du = unit === '%' ? 'pt' : unit;
    return `<div class="mexp" style="--mcol:${color}">
      <div class="mchips">${avail.map(m => `<button class="mchip ${m === cur ? 'on' : ''}" data-act="serMetric" data-s="${id}" data-m="${esc(m[0])}" style="--mc:${m[4]}">${esc(m[1])}</button>`).join('')}</div>
      <div class="mhead"><div><span class="muted small">${esc(label)}${inRange.length >= 2 ? '' : ' · toutes les mesures'}</span><div class="mval">${fr(r1(last.v))}<small>${unit}</small></div></div>
        ${shown.length > 1 ? `<div class="mside"><span class="wdelta ${tone}">${d < -0.04 ? '▼' : d > 0.04 ? '▲' : '='} ${sgn(d)}${du ? ' ' + du : ''}</span><small class="muted">depuis le ${pkey(first.date).toLocaleDateString('fr-FR', { day: 'numeric', month: 'short' })} · min ${fr(r1(Math.min(...vals)))} · max ${fr(r1(Math.max(...vals)))}</small></div>` : ''}</div>
      ${chart}</div>`;
  }
  function metricExplorer(since) {
    return seriesExplorer('comp', METRICS, S.weights, since, 'fat', k => (k === 'kg' ? S.profile.targetWeight : null));
  }

  /* ---------- Mensurations ---------- */
  const MEAS = [['waist', 'Tour de taille', 'var(--weight)'], ['hips', 'Hanches', 'var(--act)'], ['chest', 'Poitrine', 'var(--fat)'],
    ['arm', 'Bras', 'var(--prot)'], ['thigh', 'Cuisse', 'var(--carb)'], ['neck', 'Cou', 'var(--water)']];
  /* Les tours de taille saisis avec une pesée comptent aussi. */
  function measRows() {
    const by = new Map();
    for (const w of S.weights) if (w.waist) by.set(w.date, { date: w.date, waist: w.waist });
    for (const m of S.measures || []) by.set(m.date, Object.assign(by.get(m.date) || {}, m));
    return [...by.values()].sort((a, b) => (a.date < b.date ? -1 : 1));
  }
  function measuresCard(since) {
    const rows = measRows();
    const gain = S.profile.goal === 'gain';
    const metrics = MEAS.map(([k, l, c]) => [k, l, 'cm', r => r[k], c, k === 'arm' || k === 'chest' || k === 'thigh' ? (gain ? 'up' : '') : 'down']);
    return `<section class="card"><header class="meal-head"><div class="grow"><h3>Mensurations</h3><p class="muted">${rows.length ? 'Le mètre ruban montre ce que la balance ne voit pas' : 'Tour de taille, hanches, bras… une fois par semaine'}</p></div>
      <button class="add-btn" data-act="measures" aria-label="Ajouter des mensurations">${icon('plus')}</button></header>
      ${rows.length ? seriesExplorer('meas', metrics, rows, since, 'waist') : ''}</section>`;
  }
  function openMeasures() {
    const rows = measRows(), last = k => { for (let i = rows.length - 1; i >= 0; i--) if (rows[i][k]) return rows[i][k]; return null; };
    openSheet(() => sheetHead('Mensurations', 'En centimètres, le matin, toujours au même endroit') + `<div class="form">
      <div class="grid2">${MEAS.map(([k, l]) => `<label class="field"><span>${l} (cm)</span><input id="ms_${k}" inputmode="decimal" placeholder="${last(k) ? fr(last(k)) : ''}"></label>`).join('')}</div>
      <label class="field"><span>Date</span><input id="ms_date" type="date" value="${ui.date > today() ? today() : ui.date}" max="${today()}"></label>
      <p class="muted small">Taille : au niveau du nombril, ventre relâché. Bras et cuisse : au plus large, muscle détendu. Remplis seulement ce que tu mesures.</p>
      ${(S.measures || []).length ? `<details><summary>Historique (${S.measures.length})</summary><ul class="entries">${S.measures.slice().reverse().map(m => `<li><div class="grow"><b>${pkey(m.date).toLocaleDateString('fr-FR')}</b><span class="muted">${MEAS.filter(([k]) => m[k]).map(([k, l]) => l + ' ' + fr(m[k])).join(' · ')}</span></div><button class="icon-btn" data-act="delMeasure" data-date="${m.date}" aria-label="Supprimer">${icon('trash')}</button></li>`).join('')}</ul></details>` : ''}
      </div><div class="sheet-actions"><button class="btn grow" data-act="saveMeasures">${icon('check')}Enregistrer</button></div>`);
  }

  /* ---------- Carnet de musculation ---------- */
  const LIFT_NAMES = ['Squat', 'Développé couché', 'Soulevé de terre', 'Développé militaire', 'Tractions lestées', 'Rowing barre', 'Presse à cuisses', 'Hip thrust', 'Dips lestés', 'Curl biceps', 'Fentes', 'Tirage vertical'];
  /* Force estimée sur une répétition (formule d'Epley), pour comparer des séries différentes. */
  const e1rm = l => (l.reps > 1 ? l.kg * (1 + Math.min(l.reps, 15) / 30) : l.kg);
  function liftStats() {
    const by = new Map();
    for (const l of S.lifts || []) { const a = by.get(l.name) || []; a.push(l); by.set(l.name, a); }
    return [...by.entries()].map(([name, list]) => {
      const days = new Map();
      for (const l of list) days.set(l.date, Math.max(days.get(l.date) || 0, e1rm(l)));
      const pts = [...days.entries()].sort((a, b) => (a[0] < b[0] ? -1 : 1)).map(([date, v]) => ({ date, v }));
      return { name, n: pts.length, pts, last: pts[pts.length - 1], best: Math.max(...pts.map(p => p.v)) };
    }).sort((a, b) => b.n - a.n);
  }
  /* Baisse de force nette (≥ 7 % sous le record des 8 dernières semaines, après au moins 3 séances) pendant une perte de poids. */
  function liftAlert(stats) {
    if (S.profile.goal !== 'lose' && S.profile.goal !== 'cut') return null;
    const lim = addDays(today(), -56);
    for (const s of stats) {
      const rec = s.pts.filter(p => p.date >= lim);
      if (rec.length < 3 || s.last.date < addDays(today(), -14)) continue;
      const best = Math.max(...rec.slice(0, -1).map(p => p.v));
      if (s.last.v < best * 0.93) return 'Ta force baisse sur « ' + s.name + ' » (' + fr(Math.round(s.last.v)) + ' kg estimés contre ' + fr(Math.round(best)) + ' kg). En perte de poids, c\'est souvent le signe d\'un déficit trop fort ou d\'un manque de protéines ou de sommeil.';
    }
    return null;
  }
  function liftsCard(since) {
    const stats = liftStats().slice(0, 8);
    const rows = [], idx = new Map();
    stats.forEach((s, i) => s.pts.forEach(p => { let r = idx.get(p.date); if (!r) { r = { date: p.date }; idx.set(p.date, r); rows.push(r); } r['x' + i] = p.v; }));
    rows.sort((a, b) => (a.date < b.date ? -1 : 1));
    const cols = ['var(--prot)', 'var(--fat)', 'var(--carb)', 'var(--weight)', 'var(--brand)', 'var(--act)', 'var(--water)', 'var(--warn)'];
    const metrics = stats.map((s, i) => ['x' + i, s.name, 'kg', r => r['x' + i], cols[i % cols.length], 'up']);
    const a = liftAlert(stats);
    return `<section class="card"><header class="meal-head"><div class="grow"><h3>Force</h3><p class="muted">${stats.length ? 'Charge maximale estimée sur 1 répétition' : 'Note tes charges pour vérifier que tu gardes ta force'}</p></div>
      <button class="add-btn" data-act="lifts" aria-label="Ajouter un exercice">${icon('plus')}</button></header>
      ${stats.length ? seriesExplorer('lift', metrics, rows, since, 'x0') : ''}
      ${a ? `<p class="target-note">${icon('info')}<span>${esc(a)}</span></p>` : ''}</section>`;
  }
  function openLifts() {
    openSheet(s => {
      const names = Array.from(new Set(liftStats().map(x => x.name).concat(LIFT_NAMES)));
      const recent = (S.lifts || []).slice().sort((a, b) => (a.date === b.date ? (a.id < b.id ? 1 : -1) : a.date < b.date ? 1 : -1)).slice(0, 20);
      const prev = (S.lifts || []).filter(l => l.name === s.data.name).pop();
      return sheetHead('Carnet de musculation', 'Ta meilleure série de chaque exercice') + `<div class="form">
        <label class="field"><span>Exercice</span><input id="lf_name" list="lf_names" value="${esc(s.data.name || '')}" placeholder="Ex. Squat" autocomplete="off"><datalist id="lf_names">${names.map(n => `<option value="${esc(n)}">`).join('')}</datalist></label>
        <div class="grid3"><label class="field"><span>Charge (kg)</span><input id="lf_kg" inputmode="decimal" placeholder="${prev ? fr(prev.kg) : ''}"></label>
          <label class="field"><span>Répétitions</span><input id="lf_reps" inputmode="numeric" placeholder="${prev ? prev.reps : '8'}"></label>
          <label class="field"><span>Séries</span><input id="lf_sets" inputmode="numeric" placeholder="${prev ? prev.sets : '3'}"></label></div>
        <label class="field"><span>Date</span><input id="lf_date" type="date" value="${ui.date > today() ? today() : ui.date}" max="${today()}"></label>
        ${prev ? `<p class="muted small">Dernière fois (${pkey(prev.date).toLocaleDateString('fr-FR')}) : ${prev.sets} × ${prev.reps} à ${fr(prev.kg)} kg.</p>` : ''}
        <button class="btn" data-act="saveLift">${icon('plus')}Ajouter</button>
        ${recent.length ? `<ul class="entries">${recent.map(l => `<li><div class="grow"><b>${esc(l.name)}</b><span class="muted">${pkey(l.date).toLocaleDateString('fr-FR')} · ${l.sets} × ${l.reps} à ${fr(l.kg)} kg · ≈ ${fr(Math.round(e1rm(l)))} kg max</span></div><button class="icon-btn" data-act="delLift" data-id="${esc(l.id)}" aria-label="Supprimer">${icon('trash')}</button></li>`).join('')}</ul>` : ''}
      </div>`;
    }, { data: { name: '' }, mount: sh => { const el = $('#lf_name', sh.el); if (el) el.addEventListener('change', () => { sh.data.name = el.value.trim(); sh.refresh(); }); } });
  }

  /* ---------- Statistiques d'une période (bilan de la semaine, rapport du mois, coach) ---------- */
  function periodStats(from, to) {
    const keys = [];
    for (let k = from; k <= to; k = addDays(k, 1)) keys.push(k);
    // Objectif d'eau hors séance : celui du jour affiché dépend du sport d'aujourd'hui.
    const g = Object.assign({}, goals(), { water: S.profile.waterAuto ? E.waterBaseMl(S.profile.sex, currentWeight()) : S.profile.waterGoal });
    const tots = keys.map(k => ({ k, t: dayTotals(k), d: dayGet(k) })), logged = tots.filter(x => x.t.count > 0);
    const avg = f => (logged.length ? logged.reduce((a, x) => a + f(x), 0) / logged.length : 0);
    const mean = a => (a.length ? a.reduce((x, w) => x + w.kg, 0) / a.length : null);
    const ws = S.weights.filter(w => w.date >= from && w.date <= to);
    const prevFrom = addDays(from, -keys.length), wsPrev = S.weights.filter(w => w.date >= prevFrom && w.date < from);
    const wAvg = mean(ws), wPrev = mean(wsPrev);
    // Écart de poids : moyenne de la période contre la précédente ; à défaut, première et dernière pesées.
    const wDiff = wAvg != null && wPrev != null ? wAvg - wPrev : ws.length > 1 ? ws[ws.length - 1].kg - ws[0].kg : null;
    const comp = S.weights.filter(w => w.fat != null && w.date <= to);
    const c1 = comp.length && comp[comp.length - 1].date >= from ? comp[comp.length - 1] : null;
    const c0 = c1 ? comp.filter(w => w.date < from).pop() || comp.find(w => w.date >= from && w !== c1) || null : null;
    const fatKg = w => w.kg * w.fat / 100;
    const fasts = S.fasting.history.filter(f => { const k = dkey(new Date(f.end)); return k >= from && k <= to; });
    const acts = tots.reduce((a, x) => a.concat(x.d.acts || []), []);
    return { from, to, days: keys.length, logged: logged.length, goal: g,
      kcal: avg(x => x.t.eaten), p: avg(x => x.t.n.p), c: avg(x => x.t.n.c), f: avg(x => x.t.n.f), fi: avg(x => x.t.n.fi || 0),
      water: avg(x => x.t.water), steps: tots.reduce((a, x) => a + (x.d.steps || 0), 0) / keys.length,
      protDays: logged.filter(x => x.t.n.p >= g.p * 0.9).length, kcalDays: logged.filter(x => Math.abs(x.t.eaten - g.kcal) <= g.kcal * 0.1).length,
      weighIns: ws.length, wAvg, wPrev, wDiff, wLast: ws.length ? ws[ws.length - 1].kg : null,
      fat: c1 ? c1.fat : null, fatKgDiff: c1 && c0 ? fatKg(c1) - fatKg(c0) : null, leanDiff: c1 && c0 ? (c1.kg - fatKg(c1)) - (c0.kg - fatKg(c0)) : null,
      fasts: fasts.length, fastsOk: fasts.filter(f => f.end - f.start >= (f.goalH || parseInt(f.plan, 10) || 16) * 3600000).length,
      sessions: acts.length, actMin: acts.reduce((a, x) => a + (x.min || 0), 0), actKcal: acts.reduce((a, x) => a + (x.kcal || 0), 0) };
  }
  /* Conseils du bilan : [ton, texte], du plus important au moins important. */
  function weekAdvice(st) {
    const out = [], p = S.profile, w = currentWeight(), losing = p.goal === 'lose' || p.goal === 'cut';
    const perWeek = st.wDiff != null ? st.wDiff / st.days * 7 : null;
    if (st.logged < 5) out.push(['info', st.logged + ' jour(s) noté(s) sur ' + st.days + '. Plus tu notes, plus l\'objectif adaptatif et ce bilan sont justes.']);
    if (st.weighIns < 2) out.push(['info', 'Pèse-toi au moins 2 ou 3 fois par semaine, le matin à jeun : une seule pesée ne dit rien de la tendance.']);
    else if (losing && perWeek != null) {
      if (perWeek < -w * 0.01) out.push(['warn', 'Tu perds vite (' + sgn(perWeek) + ' kg par semaine, plus de 1 % de ton poids). Pour garder ton muscle, remonte un peu les calories ou vise ' + fr(Math.round(w * 0.007 * 10) / 10) + ' kg par semaine.']);
      else if (perWeek <= -0.2) out.push(['good', 'Bon rythme : ' + sgn(perWeek) + ' kg par semaine. Ne change rien.']);
      else if (st.logged >= 5) out.push(['warn', 'Le poids ne bouge presque pas (' + sgn(perWeek) + ' kg). Sur une seule semaine, c\'est souvent de l\'eau. Si ça dure 2 à 3 semaines : vérifie les oublis (huiles, sauces, boissons), ajoute 2 000 pas par jour ou retire 100 à 150 kcal.']);
    } else if (p.goal === 'gain' && perWeek != null) {
      out.push(perWeek >= 0.1 ? ['good', 'Prise de ' + sgn(perWeek) + ' kg par semaine : c\'est le bon sens.'] : ['warn', 'Pas de prise de poids cette semaine : ajoute 150 à 200 kcal par jour.']);
    } else if (p.goal === 'maintain' && perWeek != null) {
      out.push(Math.abs(perWeek) <= 0.3 ? ['good', 'Poids stable (' + sgn(perWeek) + ' kg) : objectif tenu.'] : ['info', 'Le poids a bougé de ' + sgn(perWeek) + ' kg : à surveiller la semaine prochaine.']);
    }
    if (st.logged >= 3) {
      if (st.protDays < Math.ceil(st.logged * 0.6)) out.push(['warn', 'Protéines atteintes ' + st.protDays + ' jour(s) sur ' + st.logged + ' (moyenne ' + r0(st.p) + ' g pour ' + st.goal.p + ' g visés). C\'est la priorité pour garder ton muscle : ajoute une source à chaque repas.']);
      else out.push(['good', 'Protéines atteintes ' + st.protDays + ' jour(s) sur ' + st.logged + ' : ton muscle est protégé.']);
      if (losing && st.kcal > st.goal.kcal * 1.1) out.push(['warn', 'Moyenne de ' + kcal(st.kcal) + ' kcal pour ' + kcal(st.goal.kcal) + ' visées : le déficit prévu n\'est pas là.']);
      if (losing && st.kcal < Math.min(st.goal.bmr, st.goal.kcal * 0.8)) out.push(['warn', 'Tu manges nettement sous ton objectif (' + kcal(st.kcal) + ' kcal en moyenne). Trop bas, on perd du muscle et on craque : remonte vers ' + kcal(st.goal.kcal) + ' kcal.']);
    }
    if (st.fatKgDiff != null && st.leanDiff != null) {
      if (st.fatKgDiff < -0.2 && st.leanDiff > -0.5) out.push(['good', 'Composition : ' + sgn(st.fatKgDiff) + ' kg de graisse, masse maigre ' + sgn(st.leanDiff) + ' kg. C\'est exactement ce qu\'on cherche.']);
      else if (st.leanDiff <= -1) out.push(['warn', 'Masse maigre ' + sgn(st.leanDiff) + ' kg d\'après ta balance. À confirmer sur plusieurs pesées (l\'hydratation joue beaucoup).']);
    }
    if (st.fasts && st.fastsOk < st.fasts) out.push(['info', 'Jeûnes tenus jusqu\'au bout : ' + st.fastsOk + ' sur ' + st.fasts + '.']);
    if (st.water && st.water < st.goal.water * 0.7) out.push(['info', 'Eau : ' + fr(st.water / 1000, 1) + ' L par jour en moyenne pour ' + fr(st.goal.water / 1000, 1) + ' L visés.']);
    if (!st.sessions && st.steps < 5000) out.push(['info', 'Aucune séance et peu de pas cette semaine : même 30 minutes de marche par jour comptent.']);
    return out;
  }
  /* Semaine terminée la plus récente (lundi à dimanche), décalée de off semaines. */
  function weekRange(off) {
    const t = pkey(today()), dow = (t.getDay() + 6) % 7; // 0 = lundi
    const end = addDays(today(), -dow - 1 + (off || 0) * 7), from = addDays(end, -6);
    return [from, end];
  }
  const rangeLabel = (a, b) => 'du ' + pkey(a).toLocaleDateString('fr-FR', { day: 'numeric', month: pkey(a).getMonth() === pkey(b).getMonth() ? undefined : 'long' }) + ' au ' + pkey(b).toLocaleDateString('fr-FR', { day: 'numeric', month: 'long' });
  function openWeekReview() {
    S.settings.weekSeen = weekRange(0)[1]; save(); render();
    openSheet(s => {
      const [from, to] = weekRange(s.data.off), st = periodStats(from, to), g = st.goal, adv = weekAdvice(st);
      const good = d => (S.profile.goal === 'gain' ? d > 0 : d < 0);
      const tile = (l, v, sub, tone) => `<div class="wtile ${tone || ''}"><span class="muted">${l}</span><b>${v}</b>${sub ? `<small>${sub}</small>` : ''}</div>`;
      return sheetHead('Bilan de la semaine', rangeLabel(from, to)) + `
        <div class="wnav"><button class="btn ghost" data-act="weekNav" data-n="-1">${icon('chevL')}Semaine d'avant</button><button class="btn ghost" data-act="weekNav" data-n="1" ${s.data.off >= 0 ? 'disabled' : ''}>Suivante${icon('chevR')}</button></div>
        <div class="wtiles">
          ${tile('Poids moyen', st.wAvg != null ? fr(Math.round(st.wAvg * 10) / 10) + ' kg' : '–', st.wDiff != null ? sgn(st.wDiff) + ' kg ' + (st.wPrev != null ? 'contre la semaine d\'avant' : 'sur la semaine') : st.weighIns + ' pesée(s)', st.wDiff == null || Math.abs(st.wDiff) < 0.05 ? '' : good(st.wDiff) ? 'good' : 'bad')}
          ${tile('Calories', st.logged ? kcal(st.kcal) : '–', 'objectif ' + kcal(g.kcal) + ' · ' + st.kcalDays + ' j dans la cible')}
          ${tile('Protéines', st.logged ? r0(st.p) + ' g' : '–', st.protDays + ' j sur ' + st.logged + ' atteints', st.logged >= 3 ? (st.protDays >= Math.ceil(st.logged * 0.6) ? 'good' : 'bad') : '')}
          ${tile('Jours notés', st.logged + ' / ' + st.days, st.logged >= 6 ? 'régulier' : 'à compléter', st.logged >= 6 ? 'good' : '')}
          ${st.fat != null ? tile('Masse grasse', fr(st.fat) + ' %', st.fatKgDiff != null ? sgn(st.fatKgDiff) + ' kg de graisse' : '', st.fatKgDiff != null && st.fatKgDiff < -0.05 ? 'good' : '') : ''}
          ${tile('Eau', fr(st.water / 1000, 1) + ' L', 'par jour · objectif ' + fr(g.water / 1000, 1) + ' L')}
          ${tile('Activité', st.sessions + ' séance(s)', (st.actMin ? st.actMin + ' min · ' : '') + Math.round(st.steps).toLocaleString('fr-FR') + ' pas par jour')}
          ${st.fasts ? tile('Jeûnes', st.fastsOk + ' / ' + st.fasts, 'tenus jusqu\'au bout', st.fastsOk === st.fasts ? 'good' : '') : ''}
        </div>
        <h4 class="sec">Ce que ça dit</h4>
        <ul class="advice">${adv.length ? adv.map(([t, x]) => `<li class="${t}"><i></i><span>${esc(x)}</span></li>`).join('') : '<li class="info"><i></i><span>Pas assez de données cette semaine pour un conseil.</span></li>'}</ul>
        <div class="sheet-actions"><button class="btn ghost grow" data-act="coach">${icon('sparkle')}Demander au coach IA</button></div>`;
    }, { data: { off: 0 }, full: true });
  }
  /* Carte du journal : le bilan de la semaine passée attend d'être lu (du dimanche soir au mercredi). */
  function weekBanner() {
    const [from, to] = weekRange(0);
    if (S.settings.weekSeen === to || today() > addDays(to, 3) || ui.date !== today()) return '';
    if (!Object.keys(S.days).some(k => k >= from && k <= to)) return '';
    return `<button class="week-banner" data-act="weekReview">${icon('report')}<span class="grow"><b>Ton bilan de la semaine est prêt</b><span>${rangeLabel(from, to)}</span></span>${icon('chevR')}</button>`;
  }

  /* ---------- Rapport du mois (imprimable / PDF, pour un médecin, un diététicien ou un coach) ---------- */
  function monthReportHtml() {
    const to = today(), from = addDays(to, -29), st = periodStats(from, to), g = st.goal, p = S.profile;
    const row = (l, v) => `<div><span>${l}</span><b>${v}</b></div>`;
    const weeks = [];
    for (let i = 3; i >= 0; i--) { const b = addDays(to, -i * 7), a = addDays(b, -6); weeks.push(periodStats(a, b)); }
    const comp = S.weights.filter(w => w.fat != null && w.date >= from);
    const ws = S.weights.filter(w => w.date >= from);
    const meas = measRows().filter(m => m.date >= from);
    const lifts = liftStats().filter(s => s.last.date >= from).slice(0, 6);
    let h = `<div class="report"><header><div><b>CALORYS</b><span>Rapport sur 30 jours</span></div><div class="r-date">${rangeLabel(from, to)}<br>${pkey(to).getFullYear()}</div></header>
      <div class="r-grid">${row('Profil', (p.sex === 'f' ? 'Femme' : 'Homme') + ', ' + p.age + ' ans, ' + p.height + ' cm')}${row('Objectif', { lose: 'Perte de poids', maintain: 'Maintien', gain: 'Prise de poids', cut: 'Sèche' }[p.goal] + (p.targetWeight ? ' (' + fr(p.targetWeight) + ' kg)' : ''))}
        ${row('Poids', ws.length ? fr(ws[0].kg) + ' → ' + fr(ws[ws.length - 1].kg) + ' kg (' + sgn(ws[ws.length - 1].kg - ws[0].kg) + ')' : 'aucune pesée')}${row('IMC', fr(N.bmi(currentWeight(), p.height)))}</div>
      <div class="r-grid">${row('Calories / jour', kcal(st.kcal) + ' (objectif ' + kcal(g.kcal) + ')')}${row('Protéines', r0(st.p) + ' g (objectif ' + g.p + ' g)')}${row('Glucides', r0(st.c) + ' g')}${row('Lipides', r0(st.f) + ' g')}</div>
      <div class="r-grid">${row('Fibres', fr(st.fi, 0) + ' g')}${row('Eau', fr(st.water / 1000, 1) + ' L / jour')}${row('Jours notés', st.logged + ' / 30')}${row('Métabolisme estimé', kcal(g.bmr) + ' kcal')}</div>
      <h3>Semaine par semaine</h3><table><tr><td><b>Semaine</b></td><td><b>Poids moyen</b></td><td><b>Calories</b></td><td><b>Protéines</b></td><td><b>Jours notés</b></td><td><b>Séances</b></td></tr>
      ${weeks.map(w => `<tr><td>${rangeLabel(w.from, w.to)}</td><td>${w.wAvg != null ? fr(Math.round(w.wAvg * 10) / 10) + ' kg' : '–'}</td><td>${w.logged ? kcal(w.kcal) : '–'}</td><td>${w.logged ? r0(w.p) + ' g' : '–'}</td><td>${w.logged} / 7</td><td>${w.sessions}</td></tr>`).join('')}</table>`;
    if (comp.length) {
      const a = comp[0], b = comp[comp.length - 1], fk = w => w.kg * w.fat / 100;
      h += `<h3>Composition corporelle (balance impédancemètre)</h3><table><tr><td><b>Date</b></td><td><b>Poids</b></td><td><b>Masse grasse</b></td><td><b>Graisse</b></td><td><b>Masse maigre</b></td><td><b>Muscle</b></td></tr>
        ${(comp.length > 1 ? [a, b] : [b]).map(w => `<tr><td>${pkey(w.date).toLocaleDateString('fr-FR')}</td><td>${fr(w.kg)} kg</td><td>${fr(w.fat)} %</td><td>${fr(Math.round(fk(w) * 10) / 10)} kg</td><td>${fr(Math.round((w.kg - fk(w)) * 10) / 10)} kg</td><td>${w.muscle ? fr(w.muscle) + ' kg' : '–'}</td></tr>`).join('')}</table>`;
    }
    if (meas.length) h += `<h3>Mensurations (cm)</h3><table>${[meas[0]].concat(meas.length > 1 ? [meas[meas.length - 1]] : []).map(m => `<tr><td>${pkey(m.date).toLocaleDateString('fr-FR')}</td><td>${MEAS.filter(([k]) => m[k]).map(([k, l]) => l + ' ' + fr(m[k])).join(' · ')}</td></tr>`).join('')}</table>`;
    h += `<h3>Activité</h3><p>${st.sessions} séance(s), ${st.actMin} minutes, ${kcal(st.actKcal)} kcal · ${Math.round(st.steps).toLocaleString('fr-FR')} pas par jour en moyenne${st.fasts ? ' · ' + st.fastsOk + ' jeûne(s) tenu(s) sur ' + st.fasts : ''}</p>`;
    if (lifts.length) h += `<h3>Force (charge maximale estimée)</h3><table>${lifts.map(s => `<tr><td>${esc(s.name)}</td><td>${fr(Math.round(s.last.v))} kg le ${pkey(s.last.date).toLocaleDateString('fr-FR')}</td><td>record ${fr(Math.round(s.best))} kg</td></tr>`).join('')}</table>`;
    h += `<footer>${esc(p.name || 'Calorys')} · généré le ${new Date().toLocaleString('fr-FR')} · données saisies par l'utilisateur, ce rapport n'est pas un document médical</footer></div>`;
    return h;
  }
  function openMonthReport() {
    openSheet(() => sheetHead('Rapport du mois', 'Les 30 derniers jours') + monthReportHtml() + `
      <div class="sheet-actions"><button class="btn grow" data-act="printReport">${icon('download')}Imprimer / enregistrer en PDF</button></div>`, { full: true });
  }

  /* ---------- « Que manger avec ce qu'il me reste ? » ---------- */
  function suggestions() {
    const g = goals(), t = dayTotals(ui.date);
    const leftK = g.kcal - t.eaten + credited(t), leftP = Math.max(0, g.p - t.n.p);
    if (leftK < 80) return { leftK, leftP, list: [] };
    const budget = Math.min(leftK, 750), need = Math.min(0.6, leftP * 4 / Math.max(leftK, 1));
    const seen = new Set(), cands = [];
    const add = (f, w) => { if (f && f.per100 && f.per100.e > 0 && !seen.has(f.key)) { seen.add(f.key); cands.push([f, w]); } };
    S.favs.forEach(k => add(foodByKey(k), 3));
    S.recents.slice(0, 40).forEach((r, i) => add(foodByKey(r.key), 2 - i / 40));
    S.recipes.forEach(r => add(recipeFood(r), 1.5));
    NV_RECIPE_FOODS.forEach(f => add(f, 0.6));
    BASE_LIST.forEach(f => add(f, 0.3));
    const out = [];
    for (const [f, w] of cands) {
      const e = f.per100.e, pr = f.per100.p || 0;
      const typ = lastGrams(f.key);
      const own = f.src === 'recipe' || f.src === 'nvrecipe', fatShare = (f.per100.f || 0) * 9 / e;
      let gms = Math.min(own ? typ : typ * 1.5, budget / e * 100);
      // Aliments très denses (fromages, charcuteries, huiles, confiseries) : petite portion seulement.
      if (!own && e > 450) gms = Math.min(gms, 30);
      else if (!own && e > 280) gms = Math.min(gms, 60);
      gms = gms >= 100 ? Math.round(gms / 10) * 10 : Math.round(gms / 5) * 5;
      if (gms < 20 || gms < typ * 0.4) continue;
      const n = N.forGrams(f.per100, gms), share = pr * 4 / e;
      // Assez de protéines pour le besoin restant (en apporter plus n'est jamais pénalisé), aliments connus d'abord,
      // et les aliments gras ou très denses passent après.
      const score = w + 2.5 * Math.min(1, share / Math.max(need, 0.15)) + Math.min(1, n.p / 30) + 0.5 * Math.min(1, n.e / budget)
        - (fatShare > 0.6 ? 1.5 : 0) - (!own && e > 280 ? 1 : 0);
      out.push({ f, g: gms, n, score });
    }
    out.sort((a, b) => b.score - a.score);
    // Variété : pas plus de deux propositions du même groupe.
    const groups = new Map(), list = [];
    for (const x of out) { const k = x.f.src + '|' + (x.f.group || x.f.brand || ''); const c = groups.get(k) || 0; if (c >= 2) continue; groups.set(k, c + 1); list.push(x); if (list.length >= 8) break; }
    return { leftK, leftP, list };
  }
  function openSuggest() {
    openSheet(() => {
      const r = suggestions(), meal = defaultMeal();
      return sheetHead('Que manger avec ce qu\'il me reste ?', kcal(Math.max(0, r.leftK)) + ' kcal et ' + r0(r.leftP) + ' g de protéines à trouver') + (r.list.length ? `
        <p class="muted small">Choisi parmi tes favoris, tes aliments récents et tes recettes, pour tomber au plus près de tes protéines. Ajouté dans : ${mealLabel(meal)}.</p>
        <ul class="entries sugg">${r.list.map((x, i) => `<li>${x.f.key.startsWith('o:') ? pimg(x.f, 100) : ''}<div class="grow"><b>${esc(x.f.name)}</b><span class="muted">${fr(x.g)} g · ${kcal(x.n.e)} kcal · <b class="pr">${r0(x.n.p)} g de protéines</b></span></div>
          <button class="add-btn" data-act="suggAdd" data-i="${i}" aria-label="Ajouter">${icon('plus')}</button></li>`).join('')}</ul>` : `<p class="empty">${r.leftK < 80 ? 'Tu es au bout de ton objectif pour aujourd\'hui.' : 'Note quelques aliments pour avoir des propositions.'}</p>`);
    }, { data: {} });
  }

  /* ---------- Étiquette nutritionnelle lue par Gemini ---------- */
  const LABEL_SCHEMA = { type: 'OBJECT', properties: { name: { type: 'STRING' }, brand: { type: 'STRING' }, kcal_100: { type: 'NUMBER' }, protein_100: { type: 'NUMBER' }, carbs_100: { type: 'NUMBER' },
    sugars_100: { type: 'NUMBER' }, fat_100: { type: 'NUMBER' }, saturated_100: { type: 'NUMBER' }, fiber_100: { type: 'NUMBER' }, salt_100: { type: 'NUMBER' }, serving_g: { type: 'NUMBER' }, serving_name: { type: 'STRING' } }, required: ['kcal_100'] };
  async function geminiLabel(b64) {
    let r;
    try {
      r = await geminiPost({ contents: [{ role: 'user', parts: [{ text: 'Photo d\'un tableau de valeurs nutritionnelles. Recopie les valeurs POUR 100 g (ou 100 ml), pas celles par portion. ' +
        'kcal_100 en kilocalories (pas en kJ). Sel en grammes. name et brand seulement s\'ils sont lisibles sur la photo. serving_g = poids d\'une portion si indiqué. Omet une valeur absente.' }, { inline_data: { mime_type: 'image/jpeg', data: b64 } }] }],
        generationConfig: { temperature: 0, responseMimeType: 'application/json', responseSchema: LABEL_SCHEMA } });
    } catch (e) { throw new Error(e && /Gemini/.test(e.message) ? e.message : 'Pas de connexion Internet.'); }
    if (!r) throw new Error('Aucun modèle Gemini disponible actuellement.');
    if (!r.ok) throw await geminiError(r, 'Lecture de l\'étiquette échouée');
    let o;
    try { const gt = geminiText(await r.json()); if (gt.block) throw new Error('x'); o = JSON.parse(gt.text); } catch (e) { throw new Error('Étiquette illisible. Reprends la photo bien à plat, sans reflet.'); }
    if (!(o.kcal_100 >= 0 && o.kcal_100 <= 950)) throw new Error('Aucune valeur nutritionnelle trouvée sur cette photo.');
    const v = (x, max) => (typeof x === 'number' && x >= 0 && x <= max ? Math.round(x * 100) / 100 : null);
    return { name: String(o.name || '').slice(0, 80), brand: String(o.brand || '').slice(0, 60),
      per100: { e: v(o.kcal_100, 950), p: v(o.protein_100, 100), c: v(o.carbs_100, 100), su: v(o.sugars_100, 100), f: v(o.fat_100, 100), sa: v(o.saturated_100, 100), fi: v(o.fiber_100, 100), sl: v(o.salt_100, 100) },
      portions: o.serving_g > 0 && o.serving_g < 2000 ? [{ l: String(o.serving_name || 'portion').slice(0, 30), g: Math.round(o.serving_g) }] : [] };
  }
  function pickLabelPhoto(after) {
    const inp = document.createElement('input');
    inp.type = 'file'; inp.accept = 'image/*'; inp.setAttribute('capture', 'environment'); inp.hidden = true;
    document.body.appendChild(inp);
    inp.addEventListener('change', async () => {
      const f = inp.files[0]; inp.remove();
      if (!f) return;
      const wait = openSheet(() => sheetHead('Lecture de l\'étiquette…', 'Gemini recopie le tableau nutritionnel') + '<div class="dl busy"><i></i></div>');
      try {
        const pre = await geminiLabel((await shrinkImage(f, 1800)).split(',')[1]);
        closeSheet(wait);
        openCustomFood(null, pre, after);
        toast('Vérifie les valeurs avec l\'étiquette avant d\'enregistrer.');
      } catch (e) { closeSheet(wait); toast(e.message); }
    });
    inp.click();
  }

  /* ---------- Coach IA (Gemini, avec la clé de l'utilisateur) ---------- */
  const COACH_SYSTEM = `Tu es un coach en nutrition sportive prudent, qui répond en français, en tutoyant, de façon courte et concrète (150 mots maximum, phrases simples, pas de tableau).
Tu t'appuies uniquement sur les données JSON fournies (moyennes du journal, pesées, composition corporelle) : cite les chiffres utiles, et dis-le quand les données manquent pour conclure.
Règles : pas de diagnostic médical ni de médicament ; jamais d'apport sous le métabolisme de base ni de perte de plus de 1 % du poids par semaine ; en cas de symptôme, de maladie, de grossesse ou de trouble alimentaire, renvoie vers un médecin.
Les balances impédancemètres sont imprécises : parle de tendance. Termine par une seule action à faire cette semaine.`;
  function coachContext() {
    const p = S.profile, g = goals(), t = today(), r1 = v => (v == null ? null : Math.round(v * 10) / 10);
    const weeks = [];
    for (let i = 3; i >= 0; i--) { const b = addDays(t, -i * 7), a = addDays(b, -6), s = periodStats(a, b);
      weeks.push({ du: a, au: b, jours_notes: s.logged, kcal: Math.round(s.kcal), proteines_g: Math.round(s.p), glucides_g: Math.round(s.c), lipides_g: Math.round(s.f), eau_l: r1(s.water / 1000), pas: Math.round(s.steps),
        poids_moyen: r1(s.wAvg), pesees: s.weighIns, seances: s.sessions, minutes_sport: s.actMin, jeunes_tenus: s.fastsOk + '/' + s.fasts }); }
    return { date: t, regime: S.settings.glutenFree ? 'sans gluten (intolérance)' : null, profil: { sexe: p.sex === 'f' ? 'femme' : 'homme', age: p.age, taille_cm: p.height, poids_kg: r1(currentWeight()), objectif: p.goal, rythme_kg_semaine: p.pace, poids_vise: p.targetWeight, coefficient_activite: p.activity },
      objectifs: { kcal: g.kcal, proteines_g: g.p, glucides_g: g.c, lipides_g: g.f, metabolisme_base: g.bmr, depense_estimee: g.expenditure, depense_mesuree: g.adaptive && g.adaptive.reliable ? Math.round(g.adaptive.measured) : null },
      programme: S.program ? S.program.p.name : null, jeune: S.fasting.plan,
      quatre_dernieres_semaines: weeks,
      pesees_recentes: S.weights.slice(-12).map(w => ({ date: w.date, kg: w.kg, masse_grasse_pct: w.fat, muscle_kg: w.muscle })),
      mensurations: measRows().slice(-3), force: liftStats().slice(0, 5).map(s => ({ exercice: s.name, max_estime_kg: Math.round(s.last.v), record_kg: Math.round(s.best), date: s.last.date })) };
  }
  async function askCoach(q) {
    let r;
    try {
      r = await geminiPost({ system_instruction: { parts: [{ text: COACH_SYSTEM }] },
        contents: [{ role: 'user', parts: [{ text: 'Mes données :\n' + JSON.stringify(coachContext()) + '\n\nMa question : ' + q }] }], generationConfig: { temperature: 0.4 } });
    } catch (e) { throw new Error(e && /Gemini/.test(e.message) ? e.message : 'Pas de connexion Internet : le coach a besoin du réseau.'); }
    if (!r) throw new Error('Aucun modèle Gemini disponible actuellement.');
    if (!r.ok) throw await geminiError(r, 'Le coach n\'a pas pu répondre');
    const gt = geminiText(await r.json());
    if (gt.block || !gt.text) throw new Error('Le coach n\'a pas répondu. Reformule ta question.');
    return gt.text;
  }
  const COACH_QUESTIONS = ['Pourquoi je stagne ?', 'Que changer cette semaine ?', 'Est-ce que je perds du muscle ?', 'Mes protéines suffisent-elles ?', 'Comment mieux tenir mon jeûne ?'];
  function openCoach() {
    if (!S.settings.geminiKey) { openGeminiKey(() => openCoach()); return; }
    openSheet(s => {
      const d = s.data;
      return sheetHead('Coach IA', 'Il lit ton journal et tes pesées') + `<div class="form">
        <div class="mchips coach-q">${COACH_QUESTIONS.map(q => `<button class="mchip" data-act="coachAsk" data-q="${esc(q)}" style="--mc:var(--brand)">${q}</button>`).join('')}</div>
        <label class="field"><span>Ta question</span><textarea id="coachQ" rows="2" placeholder="Ex. Je m'entraîne le soir, comment répartir mes repas ?">${esc(d.q || '')}</textarea></label>
        <button class="btn" data-act="coachAsk" ${d.busy ? 'disabled' : ''}>${icon('sparkle')}${d.busy ? 'Le coach réfléchit…' : 'Demander'}</button>
        ${d.busy ? '<div class="dl busy"><i></i></div>' : ''}
        ${d.error ? `<p class="target-note">${icon('info')}<span>${esc(d.error)}</span></p>` : ''}
        ${d.answer ? `<div class="coach-a"><p class="muted small">${esc(d.asked)}</p>${esc(d.answer).replace(/\*\*(.+?)\*\*/g, '<b>$1</b>').split(/\n{2,}/).map(x => '<p>' + x.replace(/\n/g, '<br>') + '</p>').join('')}</div>` : ''}
        <p class="muted small">Tes moyennes des 4 dernières semaines, tes pesées et ton objectif sont envoyés à Google Gemini avec ta clé (pas ton nom ni le détail de tes repas). Une IA peut se tromper : ce n'est pas un avis médical.</p>
      </div>`;
    }, { data: {}, full: true });
  }

  /* ---------- Semaine type petit budget (journées toutes prêtes et liste de courses) ---------- */
  const PLAN = window.CALORYS_PLAN || { foods: {}, weeks: [{ name: '', days: {}, week: [] }], tips: [] };
  /* Semaine choisie (1, 2 ou 3), mémorisée dans les réglages. */
  function planW() {
    const all = allWeeks();
    return all.find(w => w.id === S.settings.planWeekId) || all[Math.min(all.length - 1, Math.max(0, S.settings.planWeek || 0))] || all[0];
  }
  /* Ingrédient du plan : ceux de Calorys, ou ceux apportés par un fichier de semaine importé. */
  function planFood(k, W) {
    W = W || planW();
    if (W && W.foods && W.foods[k]) return W.foods[k];
    if (PLAN.foods[k]) return PLAN.foods[k];
    for (const w of S.planWeeks || []) if (w.foods && w.foods[k]) return w.foods[k];
    return null;
  }
  const planFoodMemo = new Map();
  function planFoodObj(k, W) {
    const x = planFood(k, W);
    if (!x) return null;
    const memo = planFoodMemo.get(x);
    if (memo) return memo;
    const per100 = {}; for (const n of N.NKEYS) per100[n] = null;
    Object.assign(per100, { e: x.k, p: x.p, c: x.c, f: x.f, fi: x.fi == null ? null : x.fi });
    const o = { key: 'pl:' + k, name: x.n.replace(/ \(.*\)$/, ''), brand: 'Plan petit budget', per100, src: 'plan', portions: x.unit ? [{ l: x.uname, g: x.unit }] : [] };
    planFoodMemo.set(x, o);
    return o;
  }
  /* Semaines : celles de Calorys puis celles importées depuis un fichier. */
  /* Une semaine importée identique à une semaine intégrée (même nom et même sous-titre) n'est pas affichée deux fois. */
  const allWeeks = () => {
    const b = PLAN.weeks.map((w, i) => Object.assign({ id: 'b' + i, builtin: true }, w));
    return b.concat((S.planWeeks || []).filter(w => !b.some(x => x.name === w.name && x.sub === w.sub)));
  };
  /* Fichier de semaine (format « calorys-semaine ») : vérifié et nettoyé avant d'entrer dans l'appli. */
  function validateWeek(o) {
    const errors = [], str = (v, n) => String(v == null ? '' : v).trim().slice(0, n);
    // Les IA écrivent parfois les nombres entre guillemets ou avec une virgule : on les accepte.
    const toNum = v => (typeof v === 'string' && v.trim() !== '' ? Number(v.replace(',', '.').replace(/[^\d.\-]/g, '')) : v);
    const numOk = (v, lo, hi) => { v = toNum(v); return typeof v === 'number' && isFinite(v) && v >= lo && v <= hi; };
    if (typeof o === 'string') { try { o = JSON.parse(o); } catch (e) { return { ok: false, errors: ['Fichier illisible (JSON invalide).'] }; } }
    if (!o || o.format !== 'calorys-semaine') return { ok: false, errors: ['Ce fichier n\'est pas une semaine Calorys.'] };
    const W = { id: 'w' + uid(), name: str(o.name, 40) || 'Ma semaine', sub: str(o.sub, 60), foods: {}, days: {}, week: [], imported: today() };
    const ID = /^[A-Za-z][A-Za-z0-9_]{0,23}$/;
    for (const [id, x] of Object.entries(o.foods || {}).slice(0, 60)) {
      if (!ID.test(id) || !x || typeof x !== 'object') { errors.push('Ingrédient « ' + str(id, 20) + ' » ignoré (identifiant invalide).'); continue; }
      if (!str(x.n, 80) || !numOk(x.k, 0, 950) || !numOk(x.p, 0, 100) || !numOk(x.c, 0, 100) || !numOk(x.f, 0, 100) || !numOk(x.eur, 0, 200) || !numOk(x.pack, 1, 20000)) { errors.push('Ingrédient « ' + str(id, 20) + ' » incomplet (n, k, p, c, f, eur, pack).'); continue; }
      const c = { n: str(x.n, 80), k: toNum(x.k), p: toNum(x.p), c: toNum(x.c), f: toNum(x.f), eur: toNum(x.eur), pack: toNum(x.pack), aisle: ['Fruits et légumes', 'Frais', 'Surgelés', 'Épicerie'].includes(x.aisle) ? x.aisle : 'Épicerie' };
      if (numOk(x.fi, 0, 100)) c.fi = toNum(x.fi);
      if (numOk(x.unit, 1, 5000) && str(x.uname, 20)) { c.unit = toNum(x.unit); c.uname = str(x.uname, 20); }
      if (x.scale === true || x.scale === 'true') c.scale = true;
      W.foods[id] = c;
    }
    const known = k => W.foods[k] || PLAN.foods[k];
    const MEAL_IDS = MEALS.map(m => m.id);
    for (const [id, d] of Object.entries(o.days || {}).slice(0, 7)) {
      if (!ID.test(id) || !d || !Array.isArray(d.meals)) { errors.push('Journée « ' + str(id, 12) + ' » ignorée.'); continue; }
      const meals = [];
      for (const m of d.meals.slice(0, 6)) {
        if (!m || !MEAL_IDS.includes(m.meal)) { errors.push('Repas sans « meal » valide (breakfast, lunch, dinner ou snack) dans « ' + id + ' ».'); continue; }
        // Ingrédient sous forme [id, grammes] ou { food, g } selon l'IA.
        const items = (Array.isArray(m.items) ? m.items : []).slice(0, 20)
          .map(it => (Array.isArray(it) ? it : it && typeof it === 'object' ? [it.food || it.id || it.ingredient || it.k, it.g != null ? it.g : it.grams != null ? it.grams : it.qty] : it))
          .map(it => (Array.isArray(it) ? [String(it[0] || '').trim(), toNum(it[1])] : it)).filter(it => {
          const ok = Array.isArray(it) && known(it[0]) && numOk(it[1], 1, 3000);
          if (!ok) errors.push('Ingrédient inconnu ou quantité invalide dans « ' + str(m.name, 40) + ' » : ' + str(JSON.stringify(it), 40));
          return ok;
        }).map(it => [it[0], Math.round(it[1])]);
        if (items.length) meals.push({ meal: m.meal, name: str(m.name, 80) || mealLabel(m.meal), how: str(m.how, 500), items });
      }
      if (meals.length) W.days[id] = { short: str(d.short, 14) || id, name: str(d.name, 80) || id, meals };
    }
    const ids = Object.keys(W.days);
    if (!ids.length) return { ok: false, errors: errors.concat(['Aucune journée valide dans le fichier.']) };
    const wk = Array.isArray(o.week) ? o.week : [];
    for (let i = 0; i < 7; i++) W.week.push(W.days[wk[i]] ? wk[i] : ids[i % ids.length]);
    return { ok: true, week: W, errors };
  }
  async function importWeek(data, sheet) {
    const r = validateWeek(data);
    if (!r.ok) {
      if (sheet) { sheet.data.errors = r.errors; sheet.refresh(); } else toast('Semaine refusée : ' + r.errors.slice(0, 2).join(' '));
      return false;
    }
    const W = r.week, same = (S.planWeeks || []).find(w => w.name === W.name);
    if (same && !(await confirmBox('Tu as déjà une semaine « ' + W.name + ' ». La remplacer ?', 'Remplacer'))) return;
    S.planWeeks = (S.planWeeks || []).filter(w => w !== same).concat([W]);
    S.settings.planWeekId = W.id; save(); render();
    for (const sh of sheets.slice()) if (sh.opts.plan) closeSheet(sh);
    openPlan();
    toast('« ' + W.name + ' » ajoutée' + (r.errors.length ? ' (' + r.errors.length + ' élément(s) ignoré(s))' : ''));
    return true;
  }
  /* Ajouter une semaine : coller la réponse de l'IA (le plus simple sur téléphone) ou choisir un fichier. */
  function openAddWeek() {
    openSheet(s => sheetHead('Ajouter une semaine', 'Colle la réponse de ton IA, ou choisis un fichier') + `<div class="form">
        <ol class="small muted add-steps"><li>Colle un prompt de semaine dans ton IA (ChatGPT, Gemini, Claude).</li><li>Appuie longuement sur sa réponse (le texte qui commence par « { »), puis <b>Copier</b>.</li><li>Appuie longuement dans la case ci-dessous, puis <b>Coller</b>.</li></ol>
        <textarea id="wkPaste" rows="7" placeholder='{ "format": "calorys-semaine", … }' spellcheck="false" autocapitalize="off" autocorrect="off">${esc(s.data.text || '')}</textarea>
        ${s.data.errors ? `<div class="target-note">${icon('info')}<span><b>La semaine n'a pas pu être ajoutée :</b><br>${s.data.errors.slice(0, 6).map(esc).join('<br>')}${s.data.errors.length > 6 ? '<br>…' : ''}<br><br>Recopie ces lignes à ton IA en lui demandant de corriger le JSON, puis colle sa nouvelle réponse.</span></div>` : ''}
        <button class="btn" data-act="weekPaste">${icon('check')}Ajouter cette semaine</button>
        <button class="btn ghost" data-act="planImportFile">${icon('download')}Choisir un fichier .json</button>
      </div>`, { data: {}, full: true, plan: true });
  }
  /* Isole le JSON dans un texte copié (balises de code, phrases autour, guillemets typographiques). */
  function weekFromText(t) {
    t = String(t || '').replace(/^\uFEFF/, '').replace(/```[a-zA-Z]*\n?/g, '').replace(/[\u201C\u201D]/g, '"').replace(/\u00A0/g, ' ');
    const a = t.indexOf('{'), b = t.lastIndexOf('}');
    if (a < 0 || b <= a) return null;
    try { return JSON.parse(t.slice(a, b + 1)); } catch (e) { return null; }
  }
  /* Journée du plan ajustée à l'objectif : seules les portions de féculents et d'huile bougent, les protéines restent fixes. */
  function planDay(id) {
    const d0 = planW().days[id], target = goals().kcal;
    // Sans gluten : ingrédients remplacés (à calories égales) et recettes réécrites.
    const d = S.settings.glutenFree ? Object.assign({}, d0, { name: gfText(d0.name), meals: d0.meals.map(m => Object.assign({}, m, { name: gfText(m.name), how: gfText(m.how), items: m.items.map(([k, g]) => gfSwap(k, g)) })) }) : d0;
    const kc = ([k, g]) => planFood(k).k * g / 100;
    const all = d.meals.flatMap(m => m.items), k0 = all.reduce((a, x) => a + kc(x), 0);
    const ks = all.filter(([k]) => planFood(k).scale).reduce((a, x) => a + kc(x), 0);
    const f = ks ? Math.max(0.5, Math.min(1.8, (target - (k0 - ks)) / ks)) : 1;
    const round = (k, g) => (k === 'huile' ? Math.max(3, Math.round(g)) : Math.max(5, Math.round(g / 5) * 5));
    const meals = d.meals.map(m => {
      const items = m.items.map(([k, g]) => [k, planFood(k).scale ? round(k, g * f) : g]);
      const n = N.sumNutrients(items.map(([k, g]) => N.forGrams(planFoodObj(k).per100, g)));
      return Object.assign({}, m, { items, n, eur: items.reduce((a, [k, g]) => a + planFood(k).eur * g / 1000, 0) });
    });
    const n = N.sumNutrients(meals.map(m => m.n));
    return { id, name: d.name, meals, n, eur: meals.reduce((a, m) => a + m.eur, 0) };
  }
  function gfSwap(k, g) {
    const x = (PLAN.gf || {})[k];
    return x && planFood(x.to) ? [x.to, Math.max(5, Math.round(g * x.r / 5) * 5)] : [k, g];
  }
  function gfText(t) {
    return String(t || '')
      .replace(/Semoule : autant d'eau bouillante que de semoule, 5 min( couvert)?/g, 'Polenta : 4 fois son volume d\'eau bouillante salée, 5 min en remuant')
      .replace(/semoule/g, 'polenta').replace(/Semoule/g, 'Polenta')
      .replace(/2 tranches de pain/g, '3 ou 4 galettes de riz').replace(/\bpain\b/g, 'galettes de riz')
      .replace(/[Ss]auce soja( si tu en as)?/g, m => (m[0] === 'S' ? 'S' : 's') + 'auce soja sans gluten (tamari)' + (m.includes('si') ? ' si tu en as' : ''))
      .replace(/\b([Pp])âtes\b(?! sans gluten)/g, '$1âtes sans gluten');
  }
  function planQty(k, g) {
    const x = planFood(k);
    if (x.unit) {
      const u = Math.round(g / x.unit * 2) / 2;
      if (u === Math.round(u) && Math.abs(u * x.unit - g) <= x.unit * 0.15) return u + ' ' + x.uname + (u >= 2 ? 's' : '');
      return fr(g) + ' g (' + fr(u) + ' ' + x.uname + (u >= 2 ? 's' : '') + ')';
    }
    return fr(g) + (k === 'lait' ? ' ml' : ' g');
  }
  /* Courses de la semaine : quantités, paquets à acheter, prix (consommé et à la caisse). */
  function planShopping() {
    const need = new Map();
    for (const id of planW().week) for (const m of planDay(id).meals) for (const [k, g] of m.items) need.set(k, (need.get(k) || 0) + g);
    const rows = [...need.entries()].map(([k, g]) => {
      const x = planFood(k), packs = Math.ceil(g / x.pack - 1e-9);
      return { k, x, g, packs, used: x.eur * g / 1000, pay: packs * x.eur * x.pack / 1000 };
    });
    const order = ['Fruits et légumes', 'Frais', 'Surgelés', 'Épicerie'];
    rows.sort((a, b) => order.indexOf(a.x.aisle) - order.indexOf(b.x.aisle) || a.x.n.localeCompare(b.x.n));
    return { rows, used: rows.reduce((a, r) => a + r.used, 0), pay: rows.reduce((a, r) => a + r.pay, 0) };
  }
  const eur = v => v.toLocaleString('fr-FR', { minimumFractionDigits: 2, maximumFractionDigits: 2 }) + ' €';
  const WEEKDAYS = ['Lun', 'Mar', 'Mer', 'Jeu', 'Ven', 'Sam', 'Dim'];
  function openPlan() {
    const todayIdx = (pkey(today()).getDay() + 6) % 7;
    openSheet(s => {
      const i = s.data.day, id = planW().week[i], d = planDay(id), sh = planShopping(), g = goals();
      const avgK = planW().week.reduce((a, x) => a + planDay(x).n.e, 0) / 7, avgP = planW().week.reduce((a, x) => a + planDay(x).n.p, 0) / 7;
      return sheetHead('Ma semaine petit budget', 'Tout est calculé pour ton objectif de ' + kcal(g.kcal) + ' kcal') + `
        <button class="chip gf-chip ${S.settings.glutenFree ? 'on' : ''}" data-act="planGf">${S.settings.glutenFree ? icon('check') : ''}Sans gluten${S.settings.glutenFree ? ' : activé' : ' : désactivé'}</button>
        <div class="plan-hero"><div><b>${kcal(avgK)}</b><span>kcal par jour</span></div><div><b>${r0(avgP)} g</b><span>protéines par jour</span></div><div><b>${eur(sh.used)}</b><span>par semaine</span></div></div>
        <div class="plan-weeks">${allWeeks().map(w => `<button class="${w.id === planW().id ? 'on' : ''}" data-act="planWeek" data-w="${esc(w.id)}"><b>${esc(w.name)}</b><small>${esc(w.sub || '')}</small></button>`).join('')}
          <button class="add" data-act="planImport"><b>+ Ajouter</b><small>un fichier de semaine</small></button></div>
        ${planW().builtin ? '' : `<p class="plan-imp muted small">Semaine ajoutée depuis un fichier${planW().imported ? ' le ' + pkey(planW().imported).toLocaleDateString('fr-FR') : ''} · <button class="linkish" data-act="planDelWeek">Retirer cette semaine</button></p>`}
        <div class="plan-days">${planW().week.map((x, j) => `<button class="${j === i ? 'on' : ''} ${j === todayIdx ? 'today' : ''}" data-act="planDay" data-i="${j}"><b>${WEEKDAYS[j]}</b><span>${esc(planW().days[x].short || x)}</span></button>`).join('')}</div>
        <div class="plan-day"><div class="plan-dh"><div><h3>${WEEKDAYS[i]}${i === todayIdx ? ' (aujourd\'hui)' : ''} · ${esc(d.name)}</h3><p class="muted small">${kcal(d.n.e)} kcal · ${r0(d.n.p)} g de protéines · G ${r0(d.n.c)} g · L ${r0(d.n.f)} g · ${eur(d.eur)}</p></div></div>
          ${d.meals.map((m, j) => `<div class="plan-meal"><div class="plan-mh"><span class="meal-ic ${m.meal}">${icon(m.meal)}</span><div class="grow"><b>${esc(m.name)}</b><span class="muted small">${mealLabel(m.meal)} · ${kcal(m.n.e)} kcal · ${r0(m.n.p)} g de protéines</span></div>
            <button class="add-btn" data-act="planAddMeal" data-j="${j}" aria-label="Ajouter ce repas à mon journal">${icon('plus')}</button></div>
            <ul class="plan-items">${m.items.map(([k, gr]) => `<li><span>${esc(planFoodObj(k).name)}</span><b>${planQty(k, gr)}</b></li>`).join('')}</ul>
            <p class="plan-how">${esc(m.how)}</p></div>`).join('')}
          <button class="btn wide" data-act="planAddDay">${icon('check')}Ajouter toute la journée à mon journal (${dayLabel(ui.date).toLowerCase()})</button>
        </div>
        <button class="btn ghost wide" data-act="planShop">${icon('cart')}Liste de courses de la semaine · ${eur(sh.used)}</button>
        <ul class="advice">${PLAN.tips.map(t => `<li class="info"><i></i><span>${esc(t)}</span></li>`).join('')}</ul>
        <p class="muted small">Prix estimés (hard discount, fin 2026) : vérifie en magasin. Les portions de féculents et d'huile s'ajustent toutes seules à ton objectif ; les protéines restent fixes pour garder ton muscle.</p>`;
    }, { data: { day: todayIdx }, full: true, plan: true });
  }
  /* ---------- Éditeur de la liste de courses d'une semaine (gardée par semaine, export PDF) ---------- */
  /* Produits qui durent plusieurs semaines : rangés à part, « coche ce que tu as déjà ». */
  const STAPLES = new Set(['huile', 'riz', 'pates', 'semoule', 'avoine', 'lentilles', 'pates_sg', 'polenta', 'avoine_sg', 'galettes_riz', 'poiscasses']);
  const AISLES = ['Fruits et légumes', 'Frais', 'Surgelés', 'Épicerie'];
  const shopKey = () => planW().id + (S.settings.glutenFree ? ':sg' : '');
  function shopState() {
    const all = S.planShop || (S.planShop = {});
    return all[shopKey()] || (all[shopKey()] = { o: {}, x: [] });
  }
  /* Liste calculée par le plan + modifications de l'utilisateur. */
  function shopList() {
    const sh = planShopping(), st = shopState();
    const rows = sh.rows.map(r => {
      const o = st.o[r.k] || {}, packPrice = o.price != null ? o.price : r.x.eur * r.x.pack / 1000, packs = o.packs != null ? o.packs : r.packs;
      const need = r.x.unit ? planQty(r.k, r.g) : r.k === 'lait' ? fr(Math.round(r.g / 100) / 10) + ' L' : r.g >= 1000 ? fr(Math.round(r.g / 100) / 10) + ' kg' : fr(r.g) + ' g';
      return { k: r.k, name: r.x.n, aisle: r.x.aisle, need, packs, packPrice, total: packs * packPrice, have: !!o.have, staple: STAPLES.has(r.k), edited: o.packs != null || o.price != null };
    });
    const extras = st.x.map(e => ({ id: e.id, name: e.name, qty: e.qty, aisle: e.aisle, total: e.price || 0, have: !!e.have, extra: true }));
    const buy = rows.filter(r => !r.have && r.packs > 0).reduce((a, r) => a + r.total, 0) + extras.filter(e => !e.have).reduce((a, e) => a + e.total, 0);
    return { rows, extras, buy, used: sh.used };
  }
  const priceIn = v => (v == null ? '' : (Math.round(v * 100) / 100).toLocaleString('fr-FR', { minimumFractionDigits: 2, maximumFractionDigits: 2 }));
  function openPlanShopping() {
    openSheet(s => {
      const L = shopList(), budget = 40, over = L.buy > budget;
      const line = r => `<li class="ps-row ${r.have ? 'have' : ''}">
          <button class="ps-check" data-act="psHave" data-k="${esc(r.k)}" aria-label="${r.have ? 'À acheter' : 'Je l\'ai déjà'}">${r.have ? icon('check') : ''}</button>
          <div class="grow"><b>${esc(r.name)}</b><span class="muted small">il en faut ${r.need}${r.have ? ' · déjà à la maison' : ''}</span></div>
          <div class="ps-step"><button data-act="psPack" data-k="${esc(r.k)}" data-n="-1" aria-label="Un paquet de moins">−</button><b>${r.packs}</b><button data-act="psPack" data-k="${esc(r.k)}" data-n="1" aria-label="Un paquet de plus">+</button></div>
          <label class="ps-price"><input inputmode="decimal" data-k="${esc(r.k)}" value="${priceIn(r.packPrice)}" aria-label="Prix d'un paquet"><span>€/u</span></label></li>`;
      const xline = e => `<li class="ps-row ${e.have ? 'have' : ''}">
          <button class="ps-check" data-act="psxHave" data-id="${esc(e.id)}">${e.have ? icon('check') : ''}</button>
          <div class="grow"><b>${esc(e.name)}</b><span class="muted small">${esc(e.qty || '')}${e.qty ? ' · ' : ''}ajouté par toi</span></div>
          <label class="ps-price"><input inputmode="decimal" data-x="${esc(e.id)}" value="${priceIn(e.total)}" aria-label="Prix"><span>€</span></label>
          <button class="icon-btn" data-act="psxDel" data-id="${esc(e.id)}" aria-label="Supprimer">${icon('trash')}</button></li>`;
      let h = '';
      for (const a of AISLES) {
        const rs = L.rows.filter(r => r.aisle === a && !r.staple), xs = L.extras.filter(e => e.aisle === a);
        if (rs.length || xs.length) h += `<li class="plan-aisle">${a}</li>` + rs.map(line).join('') + xs.map(xline).join('');
      }
      const st = L.rows.filter(r => r.staple);
      if (st.length) h += `<li class="plan-aisle">Placard (dure plusieurs semaines) : coche ce que tu as déjà</li>` + st.map(line).join('');
      return sheetHead('Liste de courses · ' + esc(planW().name), esc(planW().sub || '') + (S.settings.glutenFree ? ' · sans gluten' : '')) + `
        <div class="plan-hero"><div class="${over ? 'over' : ''}"><b>${eur(L.buy)}</b><span>à payer (sans ce que tu as déjà)</span></div><div><b>${eur(L.used)}</b><span>mangé dans la semaine</span></div></div>
        <div class="ps-budget"><i style="width:${Math.min(100, L.buy / budget * 100).toFixed(0)}%" class="${over ? 'over' : ''}"></i></div>
        <p class="muted small">${over ? 'Au-dessus de 40 € : coche ce qui est déjà dans tes placards (huile, riz, épices…) ou réduis un paquet.' : 'Sous les 40 € de budget.'} Touche le carré quand tu as déjà un produit, − et + pour le nombre de paquets, et corrige le prix si ton magasin est différent.</p>
        <ul class="entries plan-shop ps">${h}</ul>
        <div class="ps-add">
          <input id="psName" placeholder="Ajouter un article (épices, sel, éponge…)" autocomplete="off">
          <div class="grid3"><input id="psQty" placeholder="Quantité"><input id="psPrice" inputmode="decimal" placeholder="Prix €"><select id="psAisle">${AISLES.map(a => `<option ${a === 'Épicerie' ? 'selected' : ''}>${a}</option>`).join('')}</select></div>
          <button class="btn ghost" data-act="psxAdd">${icon('plus')}Ajouter à la liste</button>
        </div>
        <div class="sheet-actions"><button class="btn ghost" data-act="psReset">Réinitialiser</button><button class="btn ghost" data-act="planToShopping">${icon('cart')}Dans l'appli</button><button class="btn grow" data-act="psPdf">${icon('download')}PDF</button></div>`;
    }, { full: true, plan: true, mount: sh => {
      sh.el.addEventListener('change', e => {
        const t = e.target, st = shopState(), v = num(t.value);
        if (t.dataset.k) { const o = st.o[t.dataset.k] || (st.o[t.dataset.k] = {}); if (v >= 0 && v < 500) o.price = Math.round(v * 100) / 100; else delete o.price; save(); sh.refresh(); }
        else if (t.dataset.x) { const x = st.x.find(e2 => e2.id === t.dataset.x); if (x) { x.price = v >= 0 && v < 500 ? Math.round(v * 100) / 100 : 0; save(); sh.refresh(); } }
      });
    } });
  }
  /* Version imprimable : cases à cocher, rayons, prix, totaux. Android l'enregistre en PDF. */
  function shopPrintHtml() {
    const L = shopList(), W = planW();
    const item = (name, sub, price, have) => `<tr class="${have ? 'have' : ''}"><td class="box">${have ? '✓' : '☐'}</td><td><b>${esc(name)}</b>${sub ? `<br><small>${sub}</small>` : ''}</td><td class="num">${price}</td></tr>`;
    let h = `<div class="report shop-print"><header><div><b>CALORYS</b><span>Liste de courses</span></div><div class="r-date">${esc(W.name)}<br><small>${esc(W.sub || '')}${S.settings.glutenFree ? ' · sans gluten' : ''}</small></div></header>
      <div class="r-grid"><div><span>À payer</span><b>${eur(L.buy)}</b></div><div><span>Mangé dans la semaine</span><b>${eur(L.used)}</b></div><div><span>Articles</span><b>${L.rows.filter(r => !r.have && r.packs > 0).length + L.extras.filter(e => !e.have).length}</b></div><div><span>Imprimée le</span><b>${new Date().toLocaleDateString('fr-FR')}</b></div></div>`;
    for (const a of AISLES) {
      const rs = L.rows.filter(r => r.aisle === a && !r.staple && r.packs > 0), xs = L.extras.filter(e => e.aisle === a);
      if (!rs.length && !xs.length) continue;
      h += `<h3>${a}</h3><table>${rs.map(r => item((r.packs > 1 ? r.packs + ' × ' : '') + r.name, 'il en faut ' + r.need, eur(r.total), r.have)).join('')}${xs.map(e => item(e.name, e.qty ? esc(e.qty) : '', e.total ? eur(e.total) : '', e.have)).join('')}</table>`;
    }
    const st = L.rows.filter(r => r.staple && r.packs > 0);
    if (st.length) h += `<h3>Placard (seulement s'il en manque)</h3><table>${st.map(r => item((r.packs > 1 ? r.packs + ' × ' : '') + r.name, 'il en faut ' + r.need + (r.have ? ' · déjà à la maison' : ''), eur(r.total), r.have)).join('')}</table>`;
    h += `<footer>Prix estimés (hard discount), corrigés par toi dans Calorys · ✓ = déjà à la maison, non compté dans le total</footer></div>`;
    return h;
  }
  function openShopPrint() {
    openSheet(() => sheetHead('Liste de courses (PDF)', esc(planW().name)) + shopPrintHtml() + `
      <div class="sheet-actions"><button class="btn grow" data-act="printReport" data-name="Calorys-courses-${esc(planW().name.replace(/[^\w-]+/g, '-'))}">${icon('download')}Enregistrer en PDF / imprimer</button></div>`, { full: true });
  }

  /* ---------- Rappels ---------- */
  const tmin = t => { const [h, m] = t.split(':').map(Number); return h * 60 + m; };
  const tfmt = m => pad2(Math.floor(m / 60) % 24) + ':' + pad2(m % 60);
  /* Heures des rappels d'eau choisies par l'utilisateur : intervalle régulier ou liste libre. */
  function userWaterTimes(r) {
    r = r || S.settings.reminders;
    let list = [];
    if (r.waterMode === 'custom') {
      list = String(r.waterTimes || '').split(/[,;\s]+/).map(x => x.replace('h', ':').replace(/^(\d):/, '0$1:')).filter(x => /^([01]\d|2[0-3]):[0-5]\d$/.test(x));
    } else {
      const a = tmin(r.waterFrom || '08:00'), b = tmin(r.waterTo || '20:00'), step = Math.round((Number(r.waterEvery) || 2) * 60);
      for (let m = a; m <= b && list.length < 20; m += step) list.push(tfmt(m));
    }
    return Array.from(new Set(list)).sort().slice(0, 20);
  }
  /* Créneaux d'eau du jour : planning du programme, ou horaires de l'utilisateur (quantité = objectif / nombre). */
  function waterSlots() {
    const p = prog(), r = S.settings.reminders;
    if (p && p.water && p.water.schedule.length && !r.waterOverProgram) return p.water.schedule;
    if (!r.water) return [];
    const times = userWaterTimes(r);
    if (!times.length) return [];
    const ml = Math.max(100, Math.round(goals().water / times.length / 50) * 50);
    return times.map(at => ({ at, ml, text: 'Environ ' + ml + ' ml pour suivre ton objectif d\'eau.' }));
  }
  /* Repas encore prévus (un programme peut en supprimer), avec leur heure. */
  function mealTimes() {
    const r = S.settings.reminders;
    const f = prog() && prog().fasting;
    // Avec un jeûne, les repas restent dans la fenêtre (au plus tard 1 h avant sa fermeture).
    const fit = at => (f ? tfmt(Math.min(Math.max(tmin(at), tmin(f.eatStart)), tmin(f.eatEnd) - 60)) : at);
    return [['breakfast', r.breakfast, 'petit-déjeuner'], ['lunch', r.lunch, 'déjeuner'], ['dinner', r.dinner, 'dîner']]
      .filter(([id]) => mealShare(MEALS.find(m => m.id === id)) > 0).map(([id, at, l]) => [id, fit(at), l]);
  }
  function remindersPlan() {
    const r = S.settings.reminders;
    let out = [];
    if (!r.on) return out;
    if (S.program) {
      out = window.Program.notifications(S.program.p);
      if (r.waterOverProgram || !r.water) out = out.filter(x => !/^Hydratation/.test(x.title));
    } else {
      if (r.meals) {
        out.push({ id: 1, at: r.breakfast, title: 'Petit-déjeuner', text: 'Pense à noter ton petit-déjeuner dans Calorys.' });
        out.push({ id: 2, at: r.lunch, title: 'Déjeuner', text: 'Un déjeuner à noter ?' });
        out.push({ id: 3, at: r.dinner, title: 'Dîner', text: 'Note ton dîner pour boucler la journée.' });
      }
      if (r.weigh) out.push({ id: 20, at: r.weighAt, title: 'Pesée du matin', text: 'À jeun, après les toilettes : seule la courbe lissée compte.' });
    }
    if (r.weekly !== false) out.push({ id: 60, at: '18:00', days: [7], title: 'Ton bilan de la semaine est prêt', text: 'Poids, calories, protéines : regarde ce que ta semaine dit (Analyse > Bilan de la semaine).' });
    // Horaires d'eau de l'utilisateur (hors programme, ou s'il remplace le planning du programme).
    if (r.water && (!S.program || r.waterOverProgram || !(prog().water && prog().water.schedule.length))) {
      waterSlots().forEach((w, i) => out.push({ id: 40 + i, at: w.at, title: 'Hydratation : ' + w.ml + ' ml', text: w.text }));
    }
    // Grand verre d'eau 30 minutes avant chaque repas prévu.
    if (r.preMeal) {
      mealTimes().forEach(([id, at, label], i) => out.push({ id: 30 + i, at: tfmt((tmin(at) + 1410) % 1440), title: 'Un grand verre d\'eau avant le ' + label,
        text: '500 ml maintenant : boire avant de manger aide à manger un peu moins (repas prévu à ' + at.replace(':', ' h ') + ').' }));
    }
    out = mergeSameTime(out);
    if (r.voice) out = out.map(x => Object.assign({}, x, { say: sayText(x.title, x.text, r.voiceMode) }));
    return out;
  }
  /* Texte lu à voix haute : unités et heures écrites en toutes lettres pour la synthèse vocale. */
  function sayText(title, text, mode) {
    const t = mode === 'full' && text ? title + '. ' + text : title;
    return t.replace(/ · /g, '. ').replace(/\n/g, ' ')
      .replace(/[\u{1F300}-\u{1FAFF}\u{2600}-\u{27BF}]/gu, '')
      .replace(/\b(\d{1,2})(?::| h )(\d{2})\b/g, (m, h, mm) => Number(h) + ' heures' + (mm === '00' ? '' : ' ' + Number(mm)))
      .replace(/\b(\d{1,2}):(\d)\b/g, '$1 $2').replace(/(\d) ?ml\b/g, '$1 millilitres').replace(/(\d) ?kcal\b/g, '$1 kilocalories').replace(/(\d) ?min\b/g, '$1 minutes')
      .replace(/\s+/g, ' ').trim();
  }
  function speakNow(text) {
    if (window.CalorysNative && window.CalorysNative.speak) { try { return window.CalorysNative.speak(text); } catch (e) { return false; } }
    if (!('speechSynthesis' in window)) return false;
    const u = new SpeechSynthesisUtterance(text), v = speechSynthesis.getVoices().find(x => /^fr/i.test(x.lang));
    u.lang = 'fr-FR'; if (v) u.voice = v;
    speechSynthesis.cancel(); speechSynthesis.speak(u);
    return true;
  }
  /* Plusieurs rappels à la même minute deviennent une seule notification (en veille, Android n'en laisse passer qu'une). */
  function mergeSameTime(list) {
    const by = new Map();
    for (const x of list) {
      const k = x.at + '|' + (x.days ? x.days.join(',') : '');
      if (by.has(k)) by.get(k).push(x); else by.set(k, [x]);
    }
    return [...by.values()].map(ps => ps.length === 1 ? ps[0] : Object.assign({}, ps[0],
      { title: ps.map(x => x.title).join(' · '), text: ps.map(x => x.text).filter(Boolean).join('\n') }));
  }
  /* Prochains rappels enregistrés (aujourd'hui puis demain). */
  function nextReminders(n) {
    const now = new Date(), cur = now.getHours() * 60 + now.getMinutes(), iso = ((now.getDay() + 6) % 7) + 1, plan = remindersPlan(), res = [];
    for (let d = 0; d < 2; d++) {
      const di = ((iso - 1 + d) % 7) + 1;
      plan.filter(x => (!x.days || x.days.includes(di)) && (d || tmin(x.at) > cur)).sort((a, b) => tmin(a.at) - tmin(b.at))
        .forEach(x => res.push({ when: (d ? 'demain ' : '') + x.at, title: x.title }));
    }
    return res.slice(0, n);
  }
  /* Android : ce qui peut empêcher les rappels d'arriver. */
  function notifIssues() {
    if (!(window.CalorysNative && window.CalorysNative.notifStatus)) return [];
    let st = {};
    try { st = JSON.parse(window.CalorysNative.notifStatus()); } catch (e) { /* ignore */ }
    const out = [];
    if (st.allowed === false) out.push(['notif', 'Les notifications de Calorys sont bloquées sur ce téléphone.', 'Autoriser']);
    if (st.exact === false) out.push(['exact', 'Les alarmes à l\'heure exacte sont désactivées : les rappels peuvent arriver en retard.', 'Activer']);
    if (st.battery === false) out.push(['battery', 'L\'économie de batterie peut retarder ou bloquer les rappels quand Calorys est fermé.' + (st.batteryDirect === false ? ' Dans la liste, choisis « Toutes les applis », puis Calorys et « Ne pas optimiser ».' : ''), st.batteryDirect === false ? 'Ouvrir les réglages batterie' : 'Ne pas restreindre']);
    return out;
  }
  function syncReminders() {
    const r = S.settings.reminders, F = S.fasting;
    const fastEnd = r.on && r.fastEnd && F.active && !(F.active.auto && S.program) ? F.active.start + parseInt(F.active.plan, 10) * 3600000 : 0;
    const fastSay = r.voice ? 'Jeûne terminé. Tu peux rompre le jeûne, bravo !' : '';
    if (window.CalorysNative && window.CalorysNative.setReminders) {
      try { window.CalorysNative.setReminders(JSON.stringify(Object.assign({ daily: remindersPlan(), fastEnd }, fastSay ? { fastSay } : {}))); } catch (e) { /* ignore */ }
    }
    // Windows : tâches planifiées, les rappels arrivent même appli fermée.
    if (window.WinReminders && WinReminders.available) {
      WinReminders.apply(remindersPlan(), fastEnd, fastSay).then(ok => { ui.winTasks = ok; }).catch(() => { ui.winTasks = false; });
    }
  }
  /* Windows et navigateur : rappels envoyés tant que l'appli est ouverte. */
  let lastTick = '';
  setInterval(() => {
    if (window.CalorysNative || ui.winTasks || !S.settings.reminders.on) return;
    const now = new Date(), hm = pad2(now.getHours()) + ':' + pad2(now.getMinutes()), stamp = today() + ' ' + hm;
    if (stamp === lastTick) return;
    lastTick = stamp;
    const iso = ((now.getDay() + 6) % 7) + 1;
    const due = remindersPlan().filter(x => x.at === hm && (!x.days || x.days.includes(iso)));
    const F = S.fasting;
    if (S.settings.reminders.fastEnd && F.active) {
      const end = F.active.start + parseInt(F.active.plan, 10) * 3600000;
      if (Math.abs(Date.now() - end) < 30000) due.push({ title: 'Jeûne terminé', text: 'Objectif de ' + F.active.plan + ' atteint, bravo !', say: S.settings.reminders.voice ? 'Jeûne terminé. Tu peux rompre le jeûne, bravo !' : '' });
    }
    for (const x of due) { notify(x.title, x.text); if (x.say) speakNow(x.say); }
  }, 20000);
  function notify(title, text) {
    if (P.kind === 'windows') { try { Neutralino.os.showNotification(title, text); } catch (e) { /* ignore */ } return; }
    if ('Notification' in window && Notification.permission === 'granted') { try { new Notification(title, { body: text, icon: 'img/icon-192.png' }); } catch (e) { /* ignore */ } }
  }
  function openReminders() {
    openSheet(s => {
      const r = s.data.r;
      const t = (id, v) => `<input type="time" id="${id}" value="${v}">`;
      const issues = S.settings.reminders.on ? notifIssues() : [], next = nextReminders(4);
      return sheetHead('Rappels', P.kind === 'android' ? 'Notifications du téléphone' : P.kind === 'windows' ? 'Notifications Windows, même appli fermée' : 'Notifications tant que Calorys est ouvert') + `<div class="form">
        ${issues.map(([k, msg, btn]) => `<div class="wset"><p class="warn-text small">${msg}</p><button class="btn ghost" data-act="notifFix" data-v="${k}">${btn}</button></div>`).join('')}
        ${S.settings.reminders.on && next.length ? `<div class="wset"><p class="small"><b>Prochains rappels</b>${prog() ? ' (avec ton programme)' : ''}</p><div class="nxt">${next.map(x => `<p class="muted small">${x.when} · ${esc(x.title)}</p>`).join('')}</div>
          <button class="btn ghost" data-act="notifTest">Envoyer une notification de test</button></div>` : ''}
        <label class="switch"><input type="checkbox" id="rOn" ${r.on ? 'checked' : ''}><span>Activer les rappels</span></label>
        <label class="switch"><input type="checkbox" id="rMeals" ${r.meals ? 'checked' : ''}><span>Repas</span></label>
        <div class="grid3"><label class="field"><span>Petit-déj</span>${t('rB', r.breakfast)}</label><label class="field"><span>Déjeuner</span>${t('rL', r.lunch)}</label><label class="field"><span>Dîner</span>${t('rD', r.dinner)}</label></div>
        <label class="switch"><input type="checkbox" id="rWater" ${r.water ? 'checked' : ''}><span>Eau</span></label>
        ${r.water ? `<div class="wset">
          <div class="seg wide"><button class="${r.waterMode !== 'custom' ? 'on' : ''}" data-act="wMode" data-v="interval">Régulièrement</button><button class="${r.waterMode === 'custom' ? 'on' : ''}" data-act="wMode" data-v="custom">Mes heures</button></div>
          ${r.waterMode === 'custom'
            ? `<label class="field"><span>Heures (séparées par des virgules)</span><input id="rWT" value="${esc(r.waterTimes)}" placeholder="09:00, 11:00, 15:00, 18:00"></label>`
            : `<div class="grid3"><label class="field"><span>Toutes les</span><select id="rWE">${[[1, '1 h'], [1.5, '1 h 30'], [2, '2 h'], [2.5, '2 h 30'], [3, '3 h'], [4, '4 h']].map(([v, l]) => `<option value="${v}" ${Number(r.waterEvery) === v ? 'selected' : ''}>${l}</option>`).join('')}</select></label>
              <label class="field"><span>De</span>${t('rWF', r.waterFrom)}</label><label class="field"><span>À</span>${t('rWTo', r.waterTo)}</label></div>`}
          <p class="muted small">${(() => { const ts = userWaterTimes(r); const ml = ts.length ? Math.max(100, Math.round(goals().water / ts.length / 50) * 50) : 0; return ts.length ? ts.length + ' rappel(s) : ' + ts.join(', ') + ' · environ ' + ml + ' ml chacun (objectif ' + fr(goals().water / 1000, 2) + ' L)' : 'Aucune heure valide.'; })()}</p>
          ${prog() && prog().water && prog().water.schedule.length ? `<label class="switch"><input type="checkbox" id="rWOP" ${r.waterOverProgram ? 'checked' : ''}><span>Utiliser ces horaires à la place du planning d'eau du programme</span></label>` : ''}
        </div>` : ''}
        <label class="switch"><input type="checkbox" id="rPre" ${r.preMeal ? 'checked' : ''}><span>Un grand verre d'eau 30 min avant chaque repas${prog() && mealTimes().length < 3 ? ' (repas prévus par ton programme)' : ''} : ${mealTimes().map(([, at]) => tfmt((tmin(at) + 1410) % 1440)).join(', ')}</span></label>
        <label class="switch"><input type="checkbox" id="rVoice" ${r.voice ? 'checked' : ''}><span>Lire les rappels à voix haute${P.kind === 'android' ? ' (pas en silencieux ni en vibreur)' : ''}</span></label>
        ${r.voice ? `<div class="wset">
          <div class="seg wide"><button class="${r.voiceMode !== 'full' ? 'on' : ''}" data-act="vMode" data-v="title">Titre seulement</button><button class="${r.voiceMode === 'full' ? 'on' : ''}" data-act="vMode" data-v="full">Titre et détails</button></div>
          <button class="btn ghost" data-act="voiceTest">Écouter un exemple</button>
        </div>` : ''}
        <label class="switch"><input type="checkbox" id="rWeekly" ${r.weekly !== false ? 'checked' : ''}><span>Bilan de la semaine (dimanche à 18 h)</span></label>
        <label class="switch"><input type="checkbox" id="rWeigh" ${r.weigh ? 'checked' : ''}><span>Pesée du matin</span></label>
        <label class="field"><span>Heure de la pesée</span>${t('rW', r.weighAt)}</label>
        <label class="switch"><input type="checkbox" id="rFast" ${r.fastEnd ? 'checked' : ''}><span>Fin du jeûne en cours</span></label>
      </div><div class="sheet-actions"><button class="btn grow" data-act="saveReminders">${icon('check')}Enregistrer</button></div>`;
    }, { data: { r: Object.assign({}, S.settings.reminders) }, reminders: true,
      mount: sh => {
        const keep = () => readReminders(sh);
        ['rOn', 'rMeals', 'rWater', 'rWE', 'rWF', 'rWTo', 'rWT', 'rWOP', 'rPre', 'rVoice', 'rB', 'rL', 'rD'].forEach(id => { const el = $('#' + id, sh.el); if (el) el.addEventListener('change', () => { keep(); sh.refresh(); }); });
      } });
  }
  /* Lit le formulaire Rappels dans sh.data.r (sans enregistrer). */
  function readReminders(sh) {
    const r = sh.data.r, g = id => $('#' + id, sh.el);
    const v = (id, d) => (g(id) ? g(id).value || d : undefined);
    const c = id => (g(id) ? g(id).checked : undefined);
    const set = (k, val) => { if (val !== undefined) r[k] = val; };
    set('on', c('rOn')); set('meals', c('rMeals')); set('water', c('rWater')); set('preMeal', c('rPre')); set('voice', c('rVoice')); set('weekly', c('rWeekly'));
    set('breakfast', v('rB', '08:00')); set('lunch', v('rL', '12:30')); set('dinner', v('rD', '19:30'));
    set('weigh', c('rWeigh')); set('weighAt', v('rW', '07:30')); set('fastEnd', c('rFast'));
    set('waterEvery', g('rWE') ? Number(g('rWE').value) : undefined); set('waterFrom', v('rWF', '08:00')); set('waterTo', v('rWTo', '20:00'));
    set('waterTimes', g('rWT') ? g('rWT').value : undefined); set('waterOverProgram', c('rWOP'));
    return r;
  }

  /* ---------- Programmes (fichiers importables) ---------- */
  const PG = window.Program;
  const BUILTIN_PROGRAMS = (window.CALORYS_PROGRAMMES || []).map(x => PG.validate(x).prog);
  const prog = () => (S.program ? S.program.p : null);
  /* Part d'un repas dans l'objectif du jour (le programme peut supprimer un repas). */
  const mealShare = m => (prog() && prog().meals ? prog().meals[m.id] : m.share);
  const hhmm = d => pad2(d.getHours()) + ':' + pad2(d.getMinutes());
  function startProgram(p) {
    stopProgram(true);
    const pr = S.profile, F = S.fasting;
    const prev = { goal: pr.goal, pace: pr.pace, preset: pr.preset, split: Object.assign({}, pr.split), plan: F.plan,
      waterAuto: pr.waterAuto, waterGoal: pr.waterGoal, reminders: Object.assign({}, S.settings.reminders) };
    if (p.goal) { pr.goal = p.goal.type; if (p.goal.type !== 'maintain') pr.pace = p.goal.pace; }
    if (p.macros) { if (p.macros.preset) pr.preset = p.macros.preset; else { pr.preset = 'custom'; pr.split = Object.assign({}, p.macros.custom); } }
    if (p.fasting) F.plan = p.fasting.plan;
    if (p.water) { if (p.water.goal === 'auto') pr.waterAuto = true; else { pr.waterAuto = false; pr.waterGoal = p.water.goal; } }
    S.settings.reminders.on = true;
    S.program = { p, start: today(), prev };
    programTick(true);
    save(); syncReminders();
  }
  function stopProgram(silent) {
    if (!S.program) return;
    const v = S.program.prev, pr = S.profile;
    if (v) {
      pr.goal = v.goal; pr.pace = v.pace; pr.preset = v.preset; pr.split = v.split; S.fasting.plan = v.plan;
      pr.waterAuto = v.waterAuto; pr.waterGoal = v.waterGoal; S.settings.reminders = Object.assign(S.settings.reminders, v.reminders);
    }
    if (S.fasting.active && S.fasting.active.auto) S.fasting.active = null;
    S.program = null;
    if (!silent) { save(); syncReminders(); }
  }
  /* Jeûne automatique : démarre à la fermeture de la fenêtre de repas, se termine à son ouverture. */
  function programTick(quiet) {
    const p = prog();
    if (!p || !p.fasting || !p.fasting.autoStart) return false;
    const w = PG.eatWindow(p), F = S.fasting, goalH = parseInt(p.fasting.plan, 10);
    let changed = false;
    if (!w.open && !F.active) {
      const lastHist = F.history.length ? F.history[F.history.length - 1].end : 0;
      const start = Math.max(w.lastEnd.getTime(), lastHist);
      if (Date.now() - start < 26 * 3600000) { F.active = { start, plan: p.fasting.plan, auto: true }; changed = true; }
    } else if (w.open && F.active && F.active.auto) {
      const end = Math.min(Date.now(), w.start.getTime());
      if (end - F.active.start > 10 * 60000) F.history.push({ start: F.active.start, end, plan: F.active.plan, goalH });
      F.active = null; changed = true;
    }
    if (changed && !quiet) { save(); syncReminders(); render(); }
    return changed;
  }
  setInterval(() => { if (S.profile.onboarded && !document.hidden) programTick(); }, 30000);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden || !S.profile.onboarded) return;
    programTick();
    // Retour des réglages Android : met à jour l'état des notifications.
    for (const sh of sheets) if (sh.opts.reminders) { readReminders(sh); sh.refresh(); }
    healthAuto();
    takeWidgetWater(); pushWidget();
    // Les alarmes exactes ont pu être autorisées entre-temps : reprogramme.
    if (window.CalorysNative && S.settings.reminders.on) syncReminders();
  });
  /* Avertit quand on note un aliment pendant la période de jeûne du programme. */
  function fastingWarning() {
    const p = prog();
    if (!p || !p.fasting || ui.date !== today()) return '';
    const w = PG.eatWindow(p);
    return w.open ? '' : ' · période de jeûne (repas dès ' + hhmm(w.next) + ')';
  }
  function programCard() {
    const p = prog();
    if (!p) return '';
    const n = PG.dayIndex(S.program), dur = p.durationDays, done = dur && n > dur;
    const ov = PG.override(p, pkey(ui.date));
    let status = '';
    if (p.fasting && ui.date === today()) {
      const w = PG.eatWindow(p), left = dur2(w.next.getTime() - Date.now());
      status = w.open ? `<span class="pg-state open">${icon('food')}Fenêtre de repas ouverte jusqu'à ${hhmm(w.next)} (${left})</span>`
        : `<span class="pg-state closed">${icon('clock')}Jeûne : repas à ${hhmm(w.next)} (dans ${left})</span>`;
    }
    const tip = PG.tipOf(p, n);
    return `<button class="card pg-card" data-act="programInfo">
      <span class="pg-top"><b>${esc(p.name)}</b><span class="muted">${done ? 'Programme terminé' : 'Jour ' + Math.max(1, n) + (dur ? ' / ' + dur : '')}</span></span>
      ${dur ? `<i class="belt-prog q"><i style="width:${Math.min(100, Math.round(n / dur * 100))}%"></i></i>` : ''}
      ${status}
      ${ov ? `<span class="pg-ov">${icon('target')}Aujourd'hui : ${ov.kcal ? ov.kcal + ' kcal' : ''}${ov.note ? ' (' + esc(ov.note) + ')' : ''}</span>` : ''}
      ${tip ? `<span class="pg-tip">${icon('info')}${esc(tip)}</span>` : ''}</button>`;
  }
  const dur2 = ms => { const m = Math.max(0, Math.round(ms / 60000)); return m >= 60 ? Math.floor(m / 60) + ' h ' + pad2(m % 60) : m + ' min'; };
  function waterPlanHtml(d) {
    const slots = S.settings.reminders.on || prog() ? waterSlots() : [];
    if (!slots.length) return '';
    const doneSet = new Set(d.wdone || []), now = hhmm(new Date());
    return `<div class="wplan">${slots.map(s => {
      const ok = doneSet.has(s.at), late = !ok && ui.date === today() && s.at < now;
      return `<button class="chip ${ok ? 'ok' : late ? 'late' : ''}" data-act="wslot" data-at="${s.at}" data-ml="${s.ml}" title="${esc(s.text)}">${ok ? icon('check') : icon('drop')}${s.at} · ${s.ml} ml</button>`;
    }).join('')}</div>`;
  }
  function programListItem(p, current) {
    const tags = [];
    if (p.fasting) tags.push(p.fasting.plan);
    if (p.dayOverrides.length) tags.push('5:2');
    if (p.goal) tags.push(p.goal.type === 'lose' ? '-' + String(p.goal.pace).replace('.', ',') + ' kg/sem' : p.goal.type === 'gain' ? 'prise' : 'maintien');
    if (p.macros && p.macros.preset === 'cut') tags.push('protéines hautes');
    if (p.durationDays) tags.push(Math.round(p.durationDays / 7) + ' semaines');
    return `<button class="card pg-item ${current ? 'on' : ''}" data-act="programPreview" data-id="${esc(p.id)}">
      <b>${esc(p.name)}</b><span class="muted">${esc(p.description.slice(0, 130))}${p.description.length > 130 ? '…' : ''}</span>
      <span class="rc-tags">${current ? '<i>en cours</i>' : ''}${tags.map(t => `<i>${esc(t)}</i>`).join('')}</span></button>`;
  }
  function openPrograms() {
    openSheet(() => {
      const cur = prog();
      return sheetHead('Programmes', 'Ton appli se règle sur le programme choisi : jeûne, repas, eau, notifications') +
        (cur ? `<h4 class="sec">En cours</h4>${programListItem(cur, true)}<div class="row gap"><button class="btn ghost grow" data-act="programExport">${icon('share')}Partager</button><button class="btn ghost danger-text grow" data-act="programStop">${icon('close')}Arrêter</button></div>` : '') +
        `<h4 class="sec">Programmes fournis</h4>${BUILTIN_PROGRAMS.filter(p => !cur || p.id !== cur.id).map(p => programListItem(p)).join('')}
        <h4 class="sec">Mes programmes</h4>
        <div class="row gap"><button class="btn ghost grow" data-act="programImport">${icon('download')}Importer un fichier</button>
        <button class="btn ghost grow" data-act="programTemplate">${icon('edit')}Modèle à remplir</button></div>
        <p class="muted small">Un programme est un fichier .json : tu peux en créer avec le modèle, en recevoir de ton coach ou de ton club, et les partager.</p>`;
    }, { live: true });
  }
  function openProgramPreview(p, imported) {
    openSheet(() => {
      const cur = prog(), same = cur && cur.id === p.id;
      const warn = p.fasting && p.dayOverrides.length ? '' : '';
      return sheetHead(esc(p.name), (p.author ? 'par ' + esc(p.author) + ' · ' : '') + (imported ? 'fichier importé' : 'programme fourni')) + `<div class="prose">
        <p>${esc(p.description)}</p>
        <h4>Ce que l'appli va régler</h4><ul>${PG.summary(p).map(x => `<li>${esc(x)}</li>`).join('')}</ul>
        ${p.rules.length ? `<h4>Règles</h4><ul>${p.rules.map(x => `<li>${esc(x)}</li>`).join('')}</ul>` : ''}
        ${p.fasting || p.dayOverrides.length ? '<p class="target-note">' + icon('info') + '<span>Le jeûne ne convient pas à tout le monde (grossesse, diabète, troubles alimentaires…). En cas de doute, demande l\'avis d\'un médecin.</span></p>' : ''}
        <p class="muted small">Tes réglages actuels sont mémorisés : ils reviennent quand tu arrêtes le programme.${warn}</p></div>
        <div class="sheet-actions">${same ? `<button class="btn ghost danger-text grow" data-act="programStop">${icon('close')}Arrêter ce programme</button>` : `<button class="btn grow" data-act="programStart">${icon('check')}${cur ? 'Remplacer le programme en cours' : 'Démarrer ce programme'}</button>`}</div>`;
    }, { data: { p } });
  }
  function importProgram(text) {
    const r = PG.validate(text);
    if (!r.ok) { toast('Programme refusé : ' + r.errors.slice(0, 2).join(' ')); return false; }
    openProgramPreview(r.prog, true);
    return true;
  }

  /* ---------- Synchronisation entre appareils ---------- */
  const MEAL_IDS = MEALS.map(m => m.id);
  function deviceName() {
    if (window.CalorysNative && window.CalorysNative.deviceName) { try { return window.CalorysNative.deviceName(); } catch (e) { /* ignore */ } }
    return P.kind === 'windows' ? 'PC ' + (window.NL_OS || 'Windows') : 'Navigateur';
  }
  function lastSyncText() {
    const peers = Object.values((S.sync || {}).peers || {});
    if (!peers.length) return 'jamais';
    const last = peers.sort((a, b) => b.at - a.at)[0];
    return last.name + ', ' + new Date(last.at).toLocaleString('fr-FR', { day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' });
  }
  function openSync(opts) {
    opts = opts || {};
    const canHost = !!(window.CalorysNative && window.CalorysNative.syncStart);
    const canClient = P.kind !== 'web' || location.protocol === 'http:';
    let last = {};
    try { last = JSON.parse(localStorage.getItem('calorys.syncLast') || '{}'); } catch (e) { /* ignore */ }
    openSheet(s => {
      const d = s.data;
      if (d.host) {
        return sheetHead('Synchronisation ouverte', 'Laisse cet écran affiché pendant la synchronisation') + `<div class="sync-host">
          <p class="muted">Sur l'autre appareil : Profil > Synchroniser mes appareils > Se connecter, puis saisis :</p>
          <div class="sync-big"><span>Adresse</span><b>${d.host.ips.length ? d.host.ips.map(ip => esc(ip + ':' + d.host.port)).join('<br>') : 'Pas de Wi-Fi détecté'}</b></div>
          <div class="sync-big"><span>Code</span><b class="code">${esc(d.host.code)}</b></div>
          <p class="sync-status ${d.status ? d.status.cls : ''}">${d.status ? esc(d.status.text) : 'En attente de l\'autre appareil…'}</p>
          <p class="muted small">Les deux appareils doivent être sur le même Wi-Fi. Les données sont chiffrées avec ce code. L'accès se ferme tout seul après 10 minutes.</p></div>
          <div class="sheet-actions"><button class="btn grow" data-act="syncStop">${icon('check')}Terminer</button></div>`;
      }
      return sheetHead('Synchroniser mes appareils', 'Dernière synchronisation : ' + lastSyncText()) + `<div class="prose">
        <p>Retrouve ton journal, tes pesées, tes recettes et ton profil sur ton téléphone et ton PC. Sans compte ni serveur : les appareils se parlent directement sur ton Wi-Fi, en chiffré.</p></div>
        ${canHost ? `<button class="card sync-choice" data-act="syncHost">${icon('share')}<span><b>Ce téléphone sert d'hôte</b><br><span class="muted">Affiche une adresse et un code à saisir sur l'autre appareil</span></span>${icon('chevR', 'chev')}</button>` : ''}
        ${canClient ? `<h4 class="sec">Se connecter à un téléphone</h4><div class="form">
          <label class="field"><span>Adresse affichée sur le téléphone</span><input id="syAddr" inputmode="url" placeholder="192.168.1.20:8787" value="${esc(last.addr || '')}"></label>
          <label class="field"><span>Code</span><input id="syCode" autocapitalize="characters" autocomplete="off" spellcheck="false" placeholder="ABCD-1234"></label>
          <label class="field"><span>Mode</span><select id="syMode"><option value="merge" ${opts.replace ? '' : 'selected'}>Fusionner les deux appareils (conseillé)</option>
            <option value="replace" ${opts.replace ? 'selected' : ''}>Remplacer les données de cet appareil par celles du téléphone</option></select></label></div>
          ${d.error ? `<p class="warn-text">${esc(d.error)}</p>` : ''}
          <div class="sheet-actions"><button class="btn grow" data-act="syncGo" ${d.busy ? 'disabled' : ''}>${icon('share')}${d.busy ? 'Synchronisation…' : 'Synchroniser'}</button></div>`
        : '<p class="muted">Dans le navigateur, la synchronisation n\'est pas possible : utilise l\'appli Android ou Windows.</p>'}`;
    }, { data: {}, onClose: () => { if (Sync.hosting) Sync.hostStop(); } });
  }
  function hostEvent(kind, data) {
    const s = sheets.find(x => x.data.host);
    if (kind === 'apply') {
      // Fusion avec l'état actuel du téléphone (il a pu changer depuis l'envoi).
      Sync.implode(S, Sync.merge(Sync.payload(S), data), MEAL_IDS);
      P.save(S); render();
      return;
    }
    if (!s) return;
    if (kind === 'done') { s.data.status = { cls: 'ok-text', text: 'Synchronisé avec ' + data.peer + ' (' + data.changed + ' élément(s) mis à jour). Tu peux fermer.' }; P.vibrate(30); }
    if (kind === 'error') s.data.status = { cls: 'warn-text', text: 'Échec : ' + data.message };
    s.refresh();
  }
  /* ---------- Export / sauvegarde ---------- */
  const csvNum = v => (v == null ? '' : String(Math.round(v * 100) / 100).replace('.', ','));
  const csvTxt = v => '"' + String(v == null ? '' : v).replace(/"/g, '""') + '"';
  function journalCsv() {
    const lines = ['Date;Repas;Aliment;Marque;Quantité (g);Énergie (kcal);Protéines (g);Glucides (g);dont sucres (g);Lipides (g);dont AG saturés (g);Fibres (g);Sel (g)'];
    for (const k of Object.keys(S.days).sort()) {
      const d = S.days[k];
      for (const m of MEALS) for (const e of d.meals[m.id] || []) {
        const n = e.n;
        lines.push([k, csvTxt(m.label), csvTxt(e.name), csvTxt(e.brand), csvNum(e.key === 'q' ? null : e.g), csvNum(n.e), csvNum(n.p), csvNum(n.c), csvNum(n.su), csvNum(n.f), csvNum(n.sa), csvNum(n.fi), csvNum(n.sl)].join(';'));
      }
      for (const a of d.acts || []) lines.push([k, csvTxt('Activité'), csvTxt(a.name), '', '', csvNum(-a.kcal), '', '', '', '', '', '', ''].join(';'));
    }
    return lines.join('\r\n');
  }
  function weightsCsv() {
    return ['Date;Poids (kg);IMC'].concat(S.weights.map(w => [w.date, csvNum(w.kg), csvNum(N.bmi(w.kg, S.profile.height))].join(';'))).join('\r\n');
  }
  /* La clé Gemini ne part jamais dans un fichier de sauvegarde (il peut être partagé ou envoyé par e-mail). */
  const backupJson = () => JSON.stringify(Object.assign({ app: 'Calorys', appVersion: APP_VERSION, exportedAt: new Date().toISOString() }, S,
    { settings: Object.assign({}, S.settings, { geminiKey: '' }) }), null, 1);
  const stamp = () => today();
  async function doExport(name, mime, text) {
    try {
      const where = await P.exportFile(name, mime, text);
      if (where) {
        if (P.kind === 'android') toast('Enregistré dans ' + where, { label: 'Partager', fn: () => P.shareFile(name, mime, text) });
        else toast('Enregistré : ' + where);
      }
    } catch (e) { toast('Échec de l\'enregistrement : ' + e.message); }
  }
  async function restoreFrom(text) {
    let data;
    try { data = JSON.parse(text); } catch (e) { data = weekFromText(text); if (!data) { toast('Fichier invalide (JSON illisible).'); return; } }
    if (data && data.format === 'calorys-programme') { importProgram(data); return; }
    if (data && data.format === 'calorys-semaine') { importWeek(data); return; }
    if (!data || typeof data !== 'object' || !data.profile || !data.days) { toast('Ce fichier n\'est pas une sauvegarde Calorys.'); return; }
    const n = Object.keys(data.days).length;
    if (!(await confirmBox(`Restaurer cette sauvegarde (${n} jour(s) de journal${data.exportedAt ? ', du ' + new Date(data.exportedAt).toLocaleDateString('fr-FR') : ''}) ? Les données actuelles seront remplacées.`, 'Restaurer', true))) return;
    delete data.app; delete data.appVersion; delete data.exportedAt;
    const key = S.settings.geminiKey;
    S = migrate(data);
    if (!S.settings.geminiKey) S.settings.geminiKey = key;
    Sync.init(S); Sync.stamp(S);
    P.save(S); await P.flush();
    applyTheme(); render(); toast('Sauvegarde restaurée.');
  }

  /* ---------- Thème ---------- */
  /* ---------- Couleurs : thèmes d'accent (teinte) + mode « couleurs vives » ---------- */
  const ACCENTS = [
    { id: 'emerald', label: 'Émeraude', h: 158, s: 82 },
    { id: 'ocean', label: 'Océan', h: 216, s: 78 },
    { id: 'lagoon', label: 'Lagon', h: 188, s: 85 },
    { id: 'lavender', label: 'Lavande', h: 262, s: 66 },
    { id: 'rose', label: 'Framboise', h: 332, s: 72 },
    { id: 'coral', label: 'Corail', h: 10, s: 78 },
    { id: 'amber', label: 'Ambre', h: 32, s: 92 },
    { id: 'combat', label: 'Combat', h: 355, s: 76 },
    { id: 'graphite', label: 'Graphite', h: 222, s: 14 },
    { id: 'belt', label: 'Ma ceinture', belt: true }
  ];
  const BELT_HUES = { white: [228, 14], yellow: [44, 92], orange: [24, 90], green: [142, 70], blue: [199, 85], brown: [24, 48], black: [230, 10], dan2: [348, 80] };
  function accentHS(a) {
    if (!a.belt) return [a.h, a.s];
    const id = S.profile.onboarded && S.settings.game !== false ? game().belt.id : 'white';
    return BELT_HUES[id] || BELT_HUES.white;
  }
  /* Palette dérivée d'une teinte : contrastes réglés pour le clair et le sombre. */
  function palette(h, sat, dark) {
    const c = (s2, l) => `hsl(${h} ${Math.round(Math.min(100, sat * s2))}% ${l}%)`;
    return dark
      ? { brand: c(.8, 58), brand2: c(.8, 68), 'brand-soft': c(.55, 17), 'on-brand': c(.7, 6), bg: c(.3, 6), card: c(.25, 10), card2: c(.22, 14), line: c(.2, 19), hero1: c(.7, 30), hero2: c(.7, 19) }
      : { brand: c(1, 37), brand2: c(1, 29), 'brand-soft': c(.75, 92), 'on-brand': '#fff', bg: c(.28, 96.5), card2: c(.25, 93.5), line: c(.2, 89), hero1: c(1, 40), hero2: c(1, 28) };
  }
  function applyTheme() {
    const t = S.settings.theme;
    const dark = t === 'dark' || (t === 'auto' && matchMedia('(prefers-color-scheme: dark)').matches);
    const root = document.documentElement;
    root.dataset.theme = t === 'auto' ? '' : t;
    if (t === 'auto') delete root.dataset.theme;
    const a = ACCENTS.find(x => x.id === S.settings.accent) || ACCENTS[0];
    const keys = ['brand', 'brand2', 'brand-soft', 'on-brand', 'bg', 'card', 'card2', 'line', 'hero1', 'hero2'];
    keys.forEach(k => root.style.removeProperty('--' + k));
    if (a.id !== 'emerald') {
      const [h, sat] = accentHS(a);
      const pal = palette(h, sat, dark);
      for (const [k, v] of Object.entries(pal)) root.style.setProperty('--' + k, v);
    }
    root.dataset.vivid = S.settings.vivid === false ? '' : '1';
    const cs = getComputedStyle(root);
    const top = (root.dataset.vivid ? cs.getPropertyValue('--brand-soft') : cs.getPropertyValue('--bg')).trim();
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute('content', cs.getPropertyValue('--brand').trim());
    P.setBars(dark, toHex(top) || (dark ? '#111814' : '#f4f7f5'));
  }
  /* Couleur CSS calculée -> #rrggbb (pour la barre d'état Android). */
  function toHex(css) {
    const cv = document.createElement('canvas').getContext('2d');
    if (!cv || !css) return '';
    cv.fillStyle = '#000'; cv.fillStyle = css;
    const v = cv.fillStyle;
    return /^#[0-9a-f]{6}$/i.test(v) ? v : '';
  }
  function openAppearance() {
    openSheet(() => {
      const cur = S.settings.accent || 'emerald', dark = document.documentElement.dataset.theme === 'dark' || (S.settings.theme === 'auto' && matchMedia('(prefers-color-scheme: dark)').matches);
      return sheetHead('Apparence', 'Les changements s\'appliquent tout de suite') + `
        <h4 class="sec">Thème</h4>
        <div class="seg wide">${[['auto', 'Automatique'], ['light', 'Clair'], ['dark', 'Sombre']].map(([v, l]) => `<button class="${S.settings.theme === v ? 'on' : ''}" data-act="setTheme" data-v="${v}">${l}</button>`).join('')}</div>
        <h4 class="sec">Couleur</h4>
        <div class="swatches">${ACCENTS.map(a => {
          const [h, sat] = a.id === 'emerald' ? [158, 82] : accentHS(a);
          const pal = palette(h, sat, dark);
          const bg = a.id === 'emerald' ? (dark ? 'linear-gradient(135deg,#22c58b,#146b4c)' : 'linear-gradient(135deg,#0f9f6e,#0b7d57)') : `linear-gradient(135deg, ${pal.brand}, ${pal.hero2})`;
          return `<button class="swatch ${cur === a.id ? 'on' : ''}" data-act="setAccent" data-v="${a.id}"><i style="background:${bg}">${cur === a.id ? icon('check') : a.belt ? icon('belt') : ''}</i><span>${a.label}</span></button>`;
        }).join('')}</div>
        <p class="muted small">« Ma ceinture » prend la couleur de ta ceinture actuelle et change quand tu passes au grade suivant.</p>
        <label class="switch"><input type="checkbox" id="apVivid" ${S.settings.vivid === false ? '' : 'checked'}><span>Couleurs vives (dégradés, fonds teintés)</span></label>`;
    }, { live: true, mount: s => { $('#apVivid', s.el).addEventListener('change', e => { S.settings.vivid = e.target.checked; save(); applyTheme(); render(); }); } });
  }
  matchMedia('(prefers-color-scheme: dark)').addEventListener('change', () => { applyTheme(); render(); });

  /* ---------- Actions ---------- */
  const A = {
    close: () => closeSheet(),
    cfYes: () => topSheet().data.resolve(true),
    cfNo: () => topSheet().data.resolve(false),
    toastAction: () => { const t = $('#toast'); t.classList.remove('show'); if (t._action) t._action(); },
    day: el => { ui.date = addDays(ui.date, +el.dataset.n); render(); },
    addFood: el => openAddFood(el.dataset.meal),
    copyMeal: el => {
      const m = el.dataset.meal, src = dayGet(addDays(ui.date, -1)).meals[m] || [];
      const d = dayMut(ui.date);
      d.meals[m] = d.meals[m].concat(src.map(e => Object.assign({}, e, { id: uid() })));
      save(); render(); toast(src.length + ' aliment(s) repris d\'hier.');
    },
    setMeal: () => {},
    resTab: el => { const s = topSheet(); s.data.tab = el.dataset.tab; renderResults(s); },
    openFood: el => {
      const s = topSheet(), f = foodByKey(el.dataset.key) || (s.data.offRes || []).find(x => x.key === el.dataset.key);
      if (!f) return;
      openFood(f, { meal: s.data.meal, mode: s.data.mode, pick: s.data.pick });
    },
    quickLog: el => {
      const s = topSheet();
      let f = foodByKey(el.dataset.key);
      if (!f) { f = (s.data.offRes || []).find(x => x.key === el.dataset.key); if (f) { S.off[f.barcode] = f; } }
      if (!f) return;
      if (f.src === 'off') S.off[f.barcode] = f;
      const g = lastGrams(f.key);
      logFood(f, g, s.data.meal);
      render(); renderResults(s);
      toast(f.name.split(',')[0] + ' ajouté (' + fr(g, 0) + ' g)' + fastingWarning(), { label: 'Annuler', fn: () => undoLast(s.data.meal) });
    },
    offSearch: async () => {
      const s = topSheet();
      s.data.offLoading = true; renderResults(s);
      try { s.data.offRes = await N.offSearch(s.data.q); s.data.offRes.forEach(f => tempFoods.set(f.key, f)); }
      catch (e) { toast('Recherche en ligne impossible (pas de connexion ?).'); s.data.offRes = null; }
      s.data.offLoading = false; renderResults(s);
    },
    fav: () => {
      const s = topSheet(), k = s.data.food.key;
      if (S.favs.includes(k)) S.favs = S.favs.filter(x => x !== k);
      else { S.favs.unshift(k); if (k.startsWith('o:')) S.off[s.data.food.barcode] = s.data.food; }
      save(); s.refresh();
    },
    preset: el => { const s = topSheet(); s.data.unit = 'g'; s.data.count = +el.dataset.g; s.refresh(); },
    confirmFood: () => {
      const s = topSheet(), { food, opts } = s.data;
      const q = sheetFoodGrams(s);
      if (!(q.g > 0)) { toast('Indique une quantité.'); return; }
      if (food.src === 'off') S.off[food.barcode] = food;
      if (opts.mode === 'pick' || opts.pick) {
        closeSheet(s);
        const add = sheets.find(x => x.data.pick);
        if (add) closeSheet(add);
        opts.pick(food, q.g);
        return;
      }
      if (opts.entry) {
        const d = dayMut(opts.day || ui.date);
        const fromMeal = opts.meal, toMeal = s.data.meal;
        const list = d.meals[fromMeal], i = list.findIndex(e => e.id === opts.entry.id);
        const ne = makeEntry(food, q.g, { id: opts.entry.id, pl: q.pl, pc: q.pc });
        if (fromMeal === toMeal) list[i] = ne; else { list.splice(i, 1); d.meals[toMeal].push(ne); }
        pushRecent(food.key, q.g);
        save(); closeSheet(s); render();
        return;
      }
      const d = dayMut(ui.date);
      d.meals[s.data.meal].push(makeEntry(food, q.g, { pl: q.pl, pc: q.pc }));
      pushRecent(food.key, q.g);
      save(); P.vibrate(12);
      closeSheet(s); render();
      toast(food.name.split(',')[0] + ' ajouté au ' + mealLabel(s.data.meal).toLowerCase() + fastingWarning(), { label: 'Annuler', fn: () => undoLast(s.data.meal) });
    },
    editEntry: el => {
      const d = dayGet(ui.date), e = (d.meals[el.dataset.meal] || []).find(x => x.id === el.dataset.id);
      if (!e) return;
      if (e.key === 'q') return openEditQuick(el.dataset.meal, e);
      const f = foodByKey(e.key) || { key: e.key, name: e.name, brand: e.brand, src: 'snapshot', per100: Object.fromEntries(N.NKEYS.map(k => [k, e.n[k] == null ? null : e.n[k] * 100 / e.g])) };
      openFood(f, { meal: el.dataset.meal, entry: e, day: ui.date });
    },
    delEntry: () => {
      const s = topSheet(), { opts } = s.data;
      const d = dayMut(opts.day || ui.date), list = d.meals[opts.meal], i = list.findIndex(e => e.id === opts.entry.id);
      const removed = list.splice(i, 1)[0];
      save(); closeSheet(s); render();
      toast('Aliment supprimé', { label: 'Annuler', fn: () => { list.splice(i, 0, removed); save(); render(); } });
    },
    quickAdd: () => openQuickAdd(topSheet().data.meal),
    saveQuick: () => {
      const s = topSheet(), g = id => num($('#' + id, s.el).value);
      const e = g('qaK');
      if (!(e > 0)) { toast('Indique les calories.'); return; }
      const n = {}; for (const k of N.NKEYS) n[k] = null;
      Object.assign(n, { e, c: g('qaC'), p: g('qaP'), f: g('qaF') });
      const entry = { id: s.data.entry ? s.data.entry.id : uid(), key: 'q', name: $('#qaName', s.el).value.trim() || 'Ajout rapide', brand: '', g: 0, n };
      const d = dayMut(ui.date), list = d.meals[s.data.meal];
      if (s.data.entry) list[list.findIndex(x => x.id === entry.id)] = entry; else list.push(entry);
      save();
      sheets.slice().forEach(x => closeSheet(x));
      render(); toast('Ajouté : ' + kcal(e) + ' kcal');
    },
    delQuick: () => {
      const s = topSheet(), list = dayMut(ui.date).meals[s.data.meal];
      list.splice(list.findIndex(x => x.id === s.data.entry.id), 1);
      save(); closeSheet(s); render();
    },
    newFood: () => {
      const s = topSheet();
      openCustomFood(null, null, s && s.data.mode ? f => openFood(f, { meal: s.data.meal, mode: s.data.mode, pick: s.data.pick }) : null);
    },
    editCustom: () => { const s = topSheet(); const f = S.foods.find(x => 'u:' + x.id === s.data.food.key); closeSheet(s); openCustomFood(f); },
    editCustomId: el => openCustomFood(S.foods.find(x => x.id === el.dataset.id)),
    saveCustom: () => {
      const s = topSheet(), v = readCustom(s);
      if (!v) return;
      let f = s.data.existing;
      if (f) Object.assign(f, v); else { f = Object.assign({ id: uid() }, v); S.foods.push(f); }
      if (v.barcode && S.off[v.barcode]) delete S.off[v.barcode];
      save(); closeSheet(s); render();
      toast('Aliment enregistré');
      if (s.data.after) s.data.after(foodByKey('u:' + f.id));
      else { const add = sheets.find(x => x.data.mode); if (add) renderResults(add); }
    },
    delCustom: async () => {
      const s = topSheet();
      if (!(await confirmBox('Supprimer cet aliment ? Les entrées déjà enregistrées dans le journal sont conservées.', 'Supprimer', true))) return;
      S.foods = S.foods.filter(x => x !== s.data.existing);
      S.favs = S.favs.filter(k => k !== 'u:' + s.data.existing.id);
      S.recents = S.recents.filter(r => r.key !== 'u:' + s.data.existing.id);
      save(); closeSheet(s); render();
    },
    delOff: el => { delete S.off[el.dataset.code]; S.favs = S.favs.filter(k => k !== 'o:' + el.dataset.code); save(); render(); },
    newRecipe: () => openRecipe(null),
    editRecipe: el => openRecipe(S.recipes.find(r => r.id === el.dataset.id)),
    ingAdd: () => {
      const rs = topSheet();
      openAddFood(null, { pick: (food, g) => { rs.data.r.items.push({ key: food.key, name: food.name, g, per100: food.per100 }); rs.refresh(); } });
    },
    ingDel: el => { const s = topSheet(); s.data.r.items.splice(+el.dataset.i, 1); s.refresh(); },
    saveRecipe: () => {
      const s = topSheet(), r = s.data.r;
      r.name = $('#rcName', s.el).value.trim();
      r.servings = Math.max(1, Math.round(num($('#rcServ', s.el).value) || 1));
      if (!r.name) { toast('Donne un nom à la recette.'); return; }
      if (!r.items.length) { toast('Ajoute au moins un ingrédient.'); return; }
      const i = S.recipes.findIndex(x => x.id === r.id);
      if (i >= 0) S.recipes[i] = r; else S.recipes.push(r);
      save(); closeSheet(s); render(); toast('Recette enregistrée');
      const add = sheets.find(x => x.data.mode === 'log');
      if (add) { add.data.tab = 'recipes'; add.data.q = ''; add.refresh(); }
    },
    delRecipe: async () => {
      const s = topSheet();
      if (!(await confirmBox('Supprimer cette recette ?', 'Supprimer', true))) return;
      S.recipes = S.recipes.filter(r => r.id !== s.data.r.id);
      save(); closeSheet(s); render();
    },
    scan: () => { const s = topSheet(); openScanner(s.data.meal, { pick: s.data.pick }); },
    scanManual: () => { const s = topSheet(); const v = $('#scanCode', s.el).value; if (v.replace(/\D/g, '').length >= 6) onCode(s, v); else toast('Code-barres trop court.'); },
    scanPhoto: () => { const inp = $('#photoInput'); inp.value = ''; inp.click(); },
    cup: el => {
      const i = +el.dataset.i, glass = S.profile.glass, d = dayMut(ui.date);
      const filled = Math.floor(d.water / glass);
      d.water = (i + 1 === filled ? i : i + 1) * glass;
      save(); render(); P.vibrate(8);
    },
    water: el => { const d = dayMut(ui.date); d.water = Math.max(0, d.water + (+el.dataset.n) * S.profile.glass); save(); render(); P.vibrate(8); },
    addActivity: () => openActivity(null),
    editActivity: el => openActivity((dayGet(ui.date).acts || []).find(a => a.id === el.dataset.id)),
    pickAct: el => { const s = topSheet(); s.data.sel = el.dataset.name; s.data.k = null; s.refresh(); },
    actMode: el => { const s = topSheet(); s.data.mode = el.dataset.m; s.data.sel = null; s.data.k = null; s.refresh(); },
    saveAct: () => {
      const s = topSheet(), d = dayMut(ui.date), w = currentWeight();
      let rec;
      if (s.data.mode === 'session') {
        const x = E.SESSIONS.find(y => y.name === s.data.sel);
        if (!x || !(s.data.min > 0)) { toast('Indique la durée de la séance.'); return; }
        rec = { id: s.data.existing ? s.data.existing.id : uid(), name: x.name, session: true, min: s.data.min, rpe: s.data.rpe,
          kcal: E.sessionKcal(x.met, s.data.min, w, s.data.rpe), sweat: E.sweatMl(x.sweat, s.data.min, s.data.rpe) };
      } else {
        const a = N.ACTIVITIES.find(x => x.name === s.data.sel);
        const k = s.data.k || (a ? N.activityKcal(a.met, s.data.min, w) : 0);
        if (!k) { toast('Indique une durée ou des calories.'); return; }
        rec = { id: s.data.existing ? s.data.existing.id : uid(), name: s.data.sel || 'Activité', min: s.data.k ? 0 : s.data.min, kcal: k };
      }
      const i = d.acts.findIndex(x => x.id === rec.id);
      if (i >= 0) d.acts[i] = rec; else d.acts.push(rec);
      save(); closeSheet(s); render();
    },
    delAct: () => { const s = topSheet(), d = dayMut(ui.date); d.acts = d.acts.filter(a => a.id !== s.data.existing.id); save(); closeSheet(s); render(); },
    addWeight: () => openWeight(),
    saveWeight: () => {
      const s = topSheet(), kg = num($('#wKg', s.el).value), date = $('#wDate', s.el).value || today();
      if (!(kg > 20 && kg < 400)) { toast('Poids invalide.'); return; }
      const waist = num($('#wWaist', s.el).value);
      const rec = { date, kg };
      if (waist > 30 && waist < 250) rec.waist = waist;
      const body = {};
      for (const k of BODY_KEYS) { const el = $('#wc_' + k, s.el); if (el) body[k] = el.value; }
      Object.assign(rec, cleanBody(body));
      S.weights = S.weights.filter(w => w.date !== date).concat([rec]).sort((a, b) => a.date < b.date ? -1 : 1);
      save(); closeSheet(s); render();
      const c = weightChange();
      toast('Pesée enregistrée' + (c && c.last.date === date ? ' : ' + sgn(c.diff) + ' kg depuis la précédente' : ''));
    },
    delWeight: el => {
      const w = S.weights.find(x => x.date === el.dataset.date);
      S.weights = S.weights.filter(x => x !== w); save(); render();
      toast('Pesée supprimée', { label: 'Annuler', fn: () => { S.weights.push(w); S.weights.sort((a, b) => a.date < b.date ? -1 : 1); save(); render(); } });
    },
    fastPlan: el => { S.fasting.plan = el.dataset.plan; save(); render(); },
    fastStart: () => { S.fasting.active = { start: Date.now(), plan: S.fasting.plan }; save(); render(); syncReminders(); P.vibrate(20); },
    fastStop: async () => {
      const F = S.fasting, a = F.active, el = Date.now() - a.start, goalH = parseInt(a.plan, 10);
      if (el < goalH * 3600000 && !(await confirmBox('Arrêter le jeûne avant l\'objectif de ' + goalH + ' h ?', 'Arrêter'))) return;
      if (el > 10 * 60000) F.history.push({ start: a.start, end: Date.now(), plan: a.plan, goalH });
      F.active = null; save(); render(); syncReminders();
      toast(el >= goalH * 3600000 ? 'Bravo, objectif de jeûne atteint !' : 'Jeûne arrêté après ' + dur(el));
    },
    fastEdit: () => {
      const st = new Date(S.fasting.active.start);
      const v = st.getFullYear() + '-' + pad2(st.getMonth() + 1) + '-' + pad2(st.getDate()) + 'T' + pad2(st.getHours()) + ':' + pad2(st.getMinutes());
      openSheet(() => sheetHead('Début du jeûne') + `<label class="field"><span>Date et heure</span><input id="fsT" type="datetime-local" value="${v}"></label>
        <div class="sheet-actions"><button class="btn grow" data-act="fastEditSave">${icon('check')}Enregistrer</button></div>`);
    },
    fastEditSave: () => {
      const s = topSheet(), t = new Date($('#fsT', s.el).value).getTime();
      if (!t || t > Date.now()) { toast('Date invalide.'); return; }
      S.fasting.active.start = t; save(); closeSheet(s); render(); syncReminders();
    },
    fastDel: el => { S.fasting.history.splice(+el.dataset.i, 1); save(); render(); },
    range: el => { ui.statsRange = +el.dataset.r; render(); },
    editProfile: () => openProfile(),
    pfSet: el => { const s = topSheet(); readProfileForm(s); s.data.p[el.dataset.k] = el.dataset.v; s.refresh(); },
    saveProfile: () => {
      const s = topSheet(); readProfileForm(s);
      const oldGoal = S.profile.goal, np = s.data.p;
      if (np.goal !== oldGoal && S.profile.preset === presetFor(oldGoal)) np.preset = presetFor(np.goal);
      if (np.goal === 'cut' && !np.weighIn) np.weighIn = addDays(today(), 42);
      S.profile = Object.assign(S.profile, np);
      save(); closeSheet(s); render(); toast('Profil mis à jour');
    },
    editGoals: () => openGoals(),
    saveGoals: () => {
      const s = topSheet(); s.data.keep();
      const d = s.data, p = S.profile;
      p.kcalOverride = d.override ? Math.round(d.kcal) : null;
      p.adaptive = d.adaptive; p.useComp = d.useComp; p.preset = d.preset; p.split = d.split; p.exercisePct = d.exPct; p.waterAuto = d.waterAuto;
      p.waterGoal = Math.round(d.water); p.glass = Math.round(d.glass); p.stepsGoal = Math.round(d.steps);
      save(); closeSheet(s); render(); toast('Objectifs enregistrés');
    },
    manageFoods: () => openManageFoods(),
    about: () => openAbout(),
    exportCsv: () => doExport('calorys-journal-' + stamp() + '.csv', 'text/csv', journalCsv()),
    exportWeights: () => doExport('calorys-poids-' + stamp() + '.csv', 'text/csv', weightsCsv()),
    backup: () => doExport('calorys-sauvegarde-' + stamp() + '.json', 'application/json', backupJson()),
    shareBackup: () => P.shareFile('calorys-sauvegarde-' + stamp() + '.json', 'application/json', backupJson()).catch(() => {}),
    restore: () => { const i = $('#fileInput'); i.value = ''; i.click(); },
    openFolder: () => P.openFolder(),
    reset: async () => {
      if (!(await confirmBox('Effacer définitivement toutes tes données (journal, poids, aliments, recettes) ? Pense à faire une sauvegarde avant.', 'Tout effacer', true))) return;
      S = defaults(); ui.ob = null; ui.obStep = 0; ui.tab = 'journal'; Sync.init(S);
      P.save(S); await P.flush(); render();
    },
    obNext: () => { readOb(); ui.obStep++; render(); window.scrollTo(0, 0); },
    obBack: () => { readOb(); ui.obStep--; render(); },
    obSet: el => { readOb(); const v = el.dataset.v; ui.ob[el.dataset.k] = isNaN(+v) ? v : +v; render(); },
    obDone: () => {
      readOb();
      S.profile = Object.assign(S.profile, ui.ob, { onboarded: true, preset: presetFor(ui.ob.goal) });
      if (!S.weights.length) S.weights.push({ date: today(), kg: ui.ob.weight });
      ui.ob = null; save(); render();
    }
  };
  Object.assign(A, {
    progress: () => openProgress(),
    programs: () => openPrograms(),
    programInfo: () => openProgramPreview(prog(), false),
    programPreview: el => { const p = (prog() && prog().id === el.dataset.id) ? prog() : BUILTIN_PROGRAMS.find(x => x.id === el.dataset.id); if (p) openProgramPreview(p, false); },
    programStart: () => {
      const s = topSheet(), p = s.data.p;
      startProgram(p);
      sheets.slice().forEach(x => closeSheet(x));
      applyTheme(); render();
      toast('Programme démarré : ' + p.name + '. Notifications programmées.');
    },
    programStop: async () => {
      if (!(await confirmBox('Arrêter le programme ? Tes réglages d\'avant (objectif, jeûne, eau, rappels) seront rétablis.', 'Arrêter', true))) return;
      stopProgram(); sheets.slice().forEach(x => closeSheet(x)); render(); toast('Programme arrêté, réglages rétablis.');
    },
    programImport: () => { const i = $('#fileInput'); i.value = ''; i.click(); },
    programTemplate: () => doExport('modele-programme-calorys.json', 'application/json', JSON.stringify(window.Program.template(), null, 2)),
    programExport: () => { const p = prog(); if (p) doExport('programme-' + p.id + '.json', 'application/json', JSON.stringify(p, null, 2)); },
    wslot: el => {
      const d = dayMut(ui.date), at = el.dataset.at, ml = +el.dataset.ml;
      d.wdone = d.wdone || [];
      if (d.wdone.includes(at)) { d.wdone = d.wdone.filter(x => x !== at); d.water = Math.max(0, d.water - ml); }
      else { d.wdone.push(at); d.water += ml; }
      save(); render(); P.vibrate(8);
    },
    appearance: () => openAppearance(),
    setTheme: el => { S.settings.theme = el.dataset.v; save(); applyTheme(); render(); },
    setAccent: el => { S.settings.accent = el.dataset.v; save(); applyTheme(); render(); },
    cutInfo: () => {
      const g = goals(), c = g.cut;
      openSheet(() => sheetHead('Pesée officielle', 'J-' + c.days + ' · le ' + pkey(S.profile.weighIn).toLocaleDateString('fr-FR', { weekday: 'long', day: 'numeric', month: 'long' })) + `
        <div class="stats-grid"><div><span class="muted">À perdre</span><b>${fr(Math.max(0, c.toLose))} kg</b></div><div><span class="muted">Rythme nécessaire</span><b>${fr(c.required, 2)} kg/sem</b></div>
        <div><span class="muted">Rythme sain max</span><b>${fr(c.safe, 2)} kg/sem</b></div><div><span class="muted">Cible du jour</span><b>${kcal(g.kcal)} kcal</b></div></div>
        <p class="verdict">${esc(c.message)}</p><ul class="notes">${c.notes.map(n => `<li>${esc(n)}</li>`).join('')}</ul>
        <div class="sheet-actions"><button class="btn ghost grow" data-act="editProfile">${icon('edit')}Modifier la date ou la catégorie</button></div>`);
    },
    report: () => openReport(),
    printReport: el => {
      document.body.classList.add('printing');
      const done = () => setTimeout(() => document.body.classList.remove('printing'), 500);
      if (window.CalorysNative && window.CalorysNative.printPage) { window.CalorysNative.printPage((el && el.dataset.name) || 'Calorys-rapport-' + ui.date); setTimeout(() => document.body.classList.remove('printing'), 4000); }
      else { window.print(); done(); }
    },
    rtag: el => { ui.rtag = el.dataset.tag; render(); },
    nvRecipe: el => openNvRecipe(el.dataset.id),
    nvServ: el => { const s = topSheet(); s.data.servings = Math.max(1, s.data.servings + (+el.dataset.n)); s.refresh(); },
    nvFav: () => {
      const s = topSheet(), id = s.data.r.id;
      S.favRecipes = S.favRecipes.includes(id) ? S.favRecipes.filter(x => x !== id) : [id].concat(S.favRecipes);
      save(); s.refresh(); render();
    },
    nvLog: () => {
      const s = topSheet(), f = foodByKey('nr:' + s.data.r.id), p = f.portions[0];
      const d = dayMut(ui.date);
      d.meals[s.data.meal].push(makeEntry(f, p.g, { pl: p.l, pc: 1 }));
      pushRecent(f.key, p.g); save(); P.vibrate(12);
      closeSheet(s); render();
      toast(s.data.r.name + ' ajouté au ' + mealLabel(s.data.meal).toLowerCase(), { label: 'Annuler', fn: () => undoLast(s.data.meal) });
    },
    nvShop: () => {
      const s = topSheet(), r = s.data.r, k = s.data.servings / r.servings;
      addToShopping(r.items.map(([fid, g]) => [(BASE.get('n:' + fid) || { name: 'Ingrédient' }).name, Math.round(g * k)]), r.name);
      toast(r.items.length + ' ingrédient(s) ajouté(s) à la liste de courses', { label: 'Voir', fn: openShopping });
    },
    nvCopy: () => {
      const s = topSheet(), r = s.data.r;
      const copy = { id: uid(), name: r.name, servings: r.servings, items: r.items.map(([fid, g]) => { const bf = BASE.get('n:' + fid); return bf ? { key: bf.key, name: bf.name, g, per100: bf.per100 } : null; }).filter(Boolean) };
      closeSheet(s); openRecipe(null); const rs = topSheet(); rs.data.r = copy; rs.data.existing = null; rs.refresh();
    },
    shopping: () => openShopping(),
    shopToggle: el => { const i = S.shopping.find(x => x.id === el.dataset.id); if (i) { i.done = !i.done; save(); topSheet().refresh(); render(); } },
    shopAdd: () => {
      const s = topSheet(), inp = $('#shopNew', s.el), v = inp.value.trim();
      if (!v) return;
      S.shopping.push({ id: uid(), name: v, g: 0, done: false, from: ['ajout manuel'] }); save(); s.refresh(); render();
      const n = $('#shopNew', topSheet().el); if (n) n.focus();
    },
    shopClear: () => { S.shopping = S.shopping.filter(i => !i.done); save(); topSheet().refresh(); render(); },
    shopShare: async () => {
      const txt = 'Liste de courses Calorys\n' + S.shopping.filter(i => !i.done).map(i => '- ' + i.name + (i.g ? ' (' + fr(i.g, 0) + ' g)' : '')).join('\n');
      if (P.canShare()) { try { await P.shareFile('liste-de-courses.txt', 'text/plain', txt); } catch (e) { /* annulé */ } }
      else { try { await navigator.clipboard.writeText(txt); toast('Liste copiée'); } catch (e) { toast('Copie impossible'); } }
    },
    catalog: () => openCatalog(),
    catInstall: () => { CAT.install().then(() => toast('Catalogue installé : ' + CAT.status().count.toLocaleString('fr-FR') + ' produits hors ligne')).catch(e => toast('Échec de l\'installation : ' + e.message)); },
    catRemove: async () => {
      if (!(await confirmBox('Supprimer le catalogue hors ligne ? Tu pourras le réinstaller plus tard.', 'Supprimer', true))) return;
      await CAT.remove(); toast('Catalogue supprimé');
    },
    photoAi: () => {
      const s = topSheet(), meal = s && s.data.meal ? s.data.meal : defaultMeal();
      if (!S.settings.geminiKey) { openGeminiKey(() => A.photoAi()); return; }
      ui.photoMeal = meal;
      const inp = $('#aiPhotoInput'); inp.value = ''; inp.click();
    },
    gemini: () => openGeminiKey(),
    gemSave: () => {
      const s = topSheet(); S.settings.geminiKey = $('#gemKey', s.el).value.trim(); save(); closeSheet(s); render();
      toast(S.settings.geminiKey ? 'Clé enregistrée' : 'Clé effacée');
      if (S.settings.geminiKey && s.data.after) s.data.after();
    },
    gemDel: () => { const s = topSheet(); S.settings.geminiKey = ''; save(); closeSheet(s); render(); toast('Clé effacée'); },
    gemTest: async () => {
      const s = topSheet(), key = $('#gemKey', s.el).value.trim();
      if (!key) { toast('Colle d\'abord ta clé.'); return; }
      const old = S.settings.geminiKey; S.settings.geminiKey = key;
      try {
        const r = await geminiPost({ contents: [{ role: 'user', parts: [{ text: 'Réponds uniquement le mot OK.' }] }] });
        if (!r) toast('Aucun modèle Gemini disponible actuellement.');
        else if (r.ok) toast('Clé valide : l\'analyse photo est prête.');
        else toast((await geminiError(r, 'Test échoué')).message);
      } catch (e) { toast(e && /Gemini/.test(e.message) ? e.message : 'Pas de réseau.'); }
      S.settings.geminiKey = old;
    },
    aiDel: el => { const s = topSheet(); s.data.items.splice(+el.dataset.i, 1); s.refresh(); },
    aiRetry: () => {
      const s = topSheet(); const hint = $('#aiHint', s.el).value.trim();
      if (!ui.lastPhoto) return;
      closeSheet(s); runPhoto(ui.lastPhoto.file, s.data.meal, hint);
    },
    aiAdd: () => {
      const s = topSheet(), d = dayMut(ui.date);
      for (const x of s.data.items) {
        const n = {}; for (const k of N.NKEYS) n[k] = null;
        Object.assign(n, { e: Math.round(x.kcal * x.k), p: Math.round(x.p * x.k * 10) / 10, c: Math.round(x.c * x.k * 10) / 10, f: Math.round(x.f * x.k * 10) / 10 });
        d.meals[s.data.meal].push({ id: uid(), key: 'ai', name: x.name, brand: 'Photo IA', g: Math.round(x.grams * x.k), n, ai: true });
      }
      save(); P.vibrate(15);
      sheets.slice().forEach(x => closeSheet(x)); render();
      toast(s.data.items.length + ' aliment(s) ajouté(s) au ' + mealLabel(s.data.meal).toLowerCase());
    },
    reminders: () => openReminders(),
    scale: () => openScale(),
    plan: () => openPlan(),
    planDay: el => { const s = topSheet(); s.data.day = +el.dataset.i; s.refresh(); const b = $('.plan-days .on', s.el); if (b) b.scrollIntoView({ inline: 'center', block: 'nearest' }); },
    planAddMeal: el => {
      const s = topSheet(), m = planDay(planW().week[s.data.day]).meals[+el.dataset.j];
      for (const [k, g] of m.items) logFood(planFoodObj(k), g, m.meal);
      render(); toast(m.name + ' ajouté au ' + mealLabel(m.meal).toLowerCase());
    },
    planAddDay: async () => {
      const s = topSheet(), d = planDay(planW().week[s.data.day]), cur = dayGet(ui.date);
      const has = MEALS.some(m => (cur.meals[m.id] || []).length);
      if (has && !(await confirmBox('Ton journal de ' + dayLabel(ui.date).toLowerCase() + ' contient déjà des aliments. Ajouter quand même toute la journée type ?', 'Ajouter'))) return;
      for (const m of d.meals) for (const [k, g] of m.items) logFood(planFoodObj(k), g, m.meal);
      closeSheet(s); render(); toast('Journée « ' + d.name + ' » ajoutée. Tu peux ajuster chaque aliment.');
    },
    planWeek: el => { S.settings.planWeekId = el.dataset.w; save(); const s = topSheet(); s.data.day = (pkey(today()).getDay() + 6) % 7; s.refresh(); },
    planImport: () => openAddWeek(),
    planImportFile: () => { ui.fileMode = 'week'; const i = $('#fileInput'); i.value = ''; i.accept = '.json,application/json,text/plain,*/*'; i.click(); },
    weekPaste: async () => {
      const s = topSheet(), text = $('#wkPaste', s.el).value;
      s.data.text = text;
      if (!text.trim()) { toast('Colle d\'abord la réponse de ton IA.'); return; }
      const data = weekFromText(text);
      if (!data) { s.data.errors = ['Texte incomplet ou abîmé : copie toute la réponse de l\'IA, de la première accolade { à la dernière }. Si la réponse est coupée, demande-lui « continue » ou « redonne tout le JSON en une fois ».']; s.refresh(); return; }
      await importWeek(data, s);
    },
    planDelWeek: async () => {
      const W = planW();
      if (W.builtin || !(await confirmBox('Retirer « ' + W.name + ' » de tes semaines ? Ce qui est déjà noté dans ton journal reste.', 'Retirer', true))) return;
      S.planWeeks = S.planWeeks.filter(w => w.id !== W.id); S.settings.planWeekId = 'b0'; save(); render(); topSheet().refresh();
    },
    planGf: () => { S.settings.glutenFree = !S.settings.glutenFree; save(); topSheet().refresh(); toast(S.settings.glutenFree ? 'Sans gluten : pâtes, polenta, galettes de riz et avoine certifiée remplacent le blé.' : 'Mode sans gluten désactivé.'); },
    planShop: () => openPlanShopping(),
    planToShopping: () => {
      const L = shopList(), items = L.rows.filter(r => !r.have && r.packs > 0).map(r => [(r.packs > 1 ? r.packs + ' × ' : '') + r.name, 0]).concat(L.extras.filter(e => !e.have).map(e => [e.name + (e.qty ? ' (' + e.qty + ')' : ''), 0]));
      addToShopping(items, 'Plan petit budget, ' + planW().name.toLowerCase());
      render(); toast(items.length + ' articles ajoutés à la liste de courses de l\'appli');
    },
    psHave: el => { const st = shopState(), o = st.o[el.dataset.k] || (st.o[el.dataset.k] = {}); o.have = !o.have; save(); topSheet().refresh(); },
    psPack: el => {
      const st = shopState(), k = el.dataset.k, o = st.o[k] || (st.o[k] = {}), r = shopList().rows.find(x => x.k === k);
      o.packs = Math.max(0, Math.min(50, (r ? r.packs : 0) + Number(el.dataset.n))); save(); topSheet().refresh();
    },
    psxAdd: () => {
      const s = topSheet(), name = $('#psName', s.el).value.trim().slice(0, 60);
      if (!name) { toast('Écris le nom de l\'article.'); return; }
      const v = num($('#psPrice', s.el).value);
      shopState().x.push({ id: uid(), name, qty: $('#psQty', s.el).value.trim().slice(0, 30), price: v >= 0 && v < 500 ? Math.round(v * 100) / 100 : 0, aisle: AISLES.includes($('#psAisle', s.el).value) ? $('#psAisle', s.el).value : 'Épicerie' });
      save(); s.refresh();
    },
    psxHave: el => { const x = shopState().x.find(e => e.id === el.dataset.id); if (x) { x.have = !x.have; save(); topSheet().refresh(); } },
    psxDel: el => { const st = shopState(); st.x = st.x.filter(e => e.id !== el.dataset.id); save(); topSheet().refresh(); },
    psReset: async () => { if (!(await confirmBox('Remettre la liste de « ' + planW().name + ' » comme calculée par Calorys ? Tes articles ajoutés et tes prix seront effacés.', 'Réinitialiser', true))) return; S.planShop[shopKey()] = { o: {}, x: [] }; save(); topSheet().refresh(); },
    psPdf: () => openShopPrint(),
    serMetric: el => { (ui.ser || (ui.ser = {}))[el.dataset.s] = el.dataset.m; const y = window.scrollY, v = $('#view').scrollTop; render(); window.scrollTo(0, y); $('#view').scrollTop = v; showChips(); },
    compGo: el => { (ui.ser || (ui.ser = {})).comp = el.dataset.m; ui.tab = 'stats'; render(); setTimeout(() => { const c = $('.mexp'); if (c) c.scrollIntoView({ block: 'center' }); showChips(); }, 30); },
    measures: () => openMeasures(),
    saveMeasures: () => {
      const s = topSheet(), date = $('#ms_date', s.el).value || today(), rec = { date };
      for (const [k] of MEAS) { const v = num($('#ms_' + k, s.el).value); if (v >= 10 && v <= 250) rec[k] = Math.round(v * 10) / 10; }
      if (Object.keys(rec).length < 2) { toast('Indique au moins une mesure.'); return; }
      const ex = (S.measures || []).find(m => m.date === date);
      S.measures = (S.measures || []).filter(m => m.date !== date).concat([Object.assign({}, ex, rec)]).sort((a, b) => (a.date < b.date ? -1 : 1));
      save(); closeSheet(s); render(); toast('Mensurations enregistrées');
    },
    delMeasure: el => { S.measures = S.measures.filter(m => m.date !== el.dataset.date); save(); topSheet().refresh(); render(); },
    lifts: () => openLifts(),
    saveLift: () => {
      const s = topSheet(), g = id => $('#lf_' + id, s.el), name = g('name').value.trim().slice(0, 60);
      const prev = (S.lifts || []).filter(l => l.name === name).pop() || {};
      const kg = num(g('kg').value), reps = Math.round(num(g('reps').value) || prev.reps || 8), sets = Math.round(num(g('sets').value) || prev.sets || 3);
      if (!name) { toast('Indique l\'exercice.'); return; }
      if (!(kg > 0 && kg < 600) || !(reps >= 1 && reps <= 100)) { toast('Indique la charge et les répétitions.'); return; }
      (S.lifts || (S.lifts = [])).push({ id: uid(), date: g('date').value || today(), name, kg: Math.round(kg * 100) / 100, reps, sets: Math.max(1, Math.min(20, sets)) });
      S.lifts.sort((a, b) => (a.date < b.date ? -1 : a.date > b.date ? 1 : a.id < b.id ? -1 : 1));
      save(); s.data.name = name; s.refresh(); render(); toast('Série ajoutée');
    },
    delLift: el => { S.lifts = S.lifts.filter(l => l.id !== el.dataset.id); save(); topSheet().refresh(); render(); },
    weekReview: () => openWeekReview(),
    weekNav: el => { const s = topSheet(); s.data.off = Math.min(0, s.data.off + Number(el.dataset.n)); s.refresh(); },
    monthReport: () => openMonthReport(),
    suggest: () => openSuggest(),
    suggAdd: el => {
      const s = topSheet(), x = suggestions().list[+el.dataset.i];
      if (!x) return;
      logFood(x.f, x.g, defaultMeal()); render(); s.refresh(); toast(x.f.name + ' ajouté (' + fr(x.g) + ' g)');
    },
    labelAi: () => {
      const s = topSheet(), after = s && s.data.mode ? f => openFood(f, { meal: s.data.meal, mode: s.data.mode, pick: s.data.pick }) : null;
      if (!S.settings.geminiKey) { openGeminiKey(() => pickLabelPhoto(after)); return; }
      pickLabelPhoto(after);
    },
    coach: () => openCoach(),
    coachAsk: async el => {
      const s = topSheet(), q = (el.dataset.q || $('#coachQ', s.el).value).trim().slice(0, 500);
      if (!q) { toast('Écris ta question.'); return; }
      if (s.data.busy) return;
      // Accord explicite, une fois : des données de santé (poids, composition, pas) partent chez Google.
      if (!S.settings.coachOk) {
        if (!(await confirmBox('Pour répondre, le coach envoie à Google Gemini tes moyennes des 4 dernières semaines, tes pesées, ta composition corporelle (y compris celles venues de ta balance ou de Health Connect), tes pas et ton objectif. Ton nom et le détail de tes repas ne sont pas envoyés. D\'accord ?', 'Oui, envoyer'))) return;
        S.settings.coachOk = true; save();
      }
      Object.assign(s.data, { q: el.dataset.q ? '' : q, busy: true, error: '', asked: q }); s.refresh();
      try { s.data.answer = await askCoach(q); } catch (e) { s.data.error = e.message; }
      s.data.busy = false;
      if (sheets.includes(s)) s.refresh();
    },
    reportRetry: () => { const s = topSheet(), f = s.data.f; closeSheet(s); if (f) readReportFile(f); },
    reportManual: () => { closeSheet(topSheet()); openWeight(); setTimeout(() => { const d = $('#sheets .sheet-wrap.open:last-of-type details'); if (d) d.open = true; }, 50); },
    scaleReport: () => { if (!S.settings.geminiKey) { openGeminiKey(() => pickReportFile()); return; } pickReportFile(); },
    saveReport: () => {
      const s = topSheet(), g = id => $('#' + id, s.el).value, kg = num(g('rr_kg')), date = g('rr_date') || today();
      if (!(kg > 20 && kg < 400)) { toast('Poids invalide.'); return; }
      const body = {}; for (const k of BODY_KEYS) body[k] = g('rr_' + k);
      const ex = S.weights.find(w => w.date === date);
      const rec = Object.assign({ date, kg: Math.round(kg * 10) / 10 }, ex && ex.waist ? { waist: ex.waist } : {}, cleanBody(body), s.data.m.app ? { src: s.data.m.app } : {});
      S.weights = S.weights.filter(w => w.date !== date).concat([rec]).sort((a, b) => a.date < b.date ? -1 : 1);
      save(); closeSheet(s);
      for (const sh of sheets.slice()) if ($('#wKg', sh.el)) closeSheet(sh);
      render();
      const c = weightChange();
      toast('Pesée enregistrée' + (c && c.last.date === date ? ' : ' + sgn(c.diff) + ' kg depuis la précédente' : '') + (rec.fat ? ', ' + fr(rec.fat) + ' % de masse grasse' : ''));
    },
    healthConnect: () => window.CalorysNative.healthRequest(),
    healthSync: () => { healthSync(false); toast('Synchronisation…'); },
    healthPerms: () => window.CalorysNative.healthSettings(),
    healthOff: () => { S.settings.scale.hc = false; save(); topSheet().refresh(); toast('Health Connect déconnecté (les pesées déjà importées restent).'); },
    scaleCsv: () => { ui.fileMode = 'scale'; const i = $('#fileInput'); i.value = ''; i.accept = '.csv,.txt,text/csv,text/plain'; i.click(); },
    openLink: el => {
      const u = el.dataset.url;
      if (P.kind === 'windows') { try { Neutralino.os.open(u); } catch (e) { /* ignore */ } } else if (P.kind === 'android') location.href = u; else window.open(u, '_blank', 'noopener');
    },
    notifFix: el => { try { window.CalorysNative.openSettings(el.dataset.v); } catch (e) { /* ignore */ } },
    notifTest: () => {
      if (window.CalorysNative && window.CalorysNative.testNotif) { window.CalorysNative.testNotif(); return; }
      if (window.WinReminders && WinReminders.available && ui.winTasks) { const x = remindersPlan()[0]; if (x) { WinReminders.test(x.id); toast('Notification de test : « ' + x.title + ' »'); return; } }
      notify('Test Calorys', 'Les notifications arrivent bien.');
      if (P.kind === 'web' && 'Notification' in window && Notification.permission !== 'granted') toast('Autorise les notifications dans le navigateur.');
    },
    vMode: el => { const s = topSheet(); readReminders(s); s.data.r.voiceMode = el.dataset.v; s.refresh(); },
    voiceTest: () => {
      const r = readReminders(topSheet()), x = remindersPlan()[0] || { title: 'Hydratation : 300 ml', text: 'Environ 300 ml pour suivre ton objectif d\'eau.' };
      if (!speakNow(sayText(x.title, x.text, r.voiceMode))) toast(P.kind === 'android' ? 'Téléphone en silencieux ou vibreur : pas de voix.' : 'Synthèse vocale indisponible ici.');
    },
    wMode: el => { const s = topSheet(); readReminders(s); s.data.r.waterMode = el.dataset.v; s.refresh(); },
    saveReminders: async () => {
      const s = topSheet();
      const r = readReminders(s);
      S.settings.reminders = Object.assign(S.settings.reminders, r); save(); closeSheet(s);
      if (r.on && P.kind === 'web' && 'Notification' in window && Notification.permission === 'default') { try { await Notification.requestPermission(); } catch (e) { /* ignore */ } }
      syncReminders(); render(); toast(r.on ? 'Rappels activés' : 'Rappels désactivés');
    },
    gameToggle: () => { S.settings.game = !S.settings.game; save(); render(); },
    sync: () => openSync(),
    syncFirst: () => openSync({ replace: true }),
    syncHost: async () => {
      const s = topSheet();
      try { s.data.host = await Sync.hostStart(S, deviceName(), hostEvent); s.data.status = null; }
      catch (e) { s.data.error = e.message; }
      s.refresh();
    },
    syncStop: () => { Sync.hostStop(); closeSheet(); render(); },
    syncGo: async () => {
      const s = topSheet(), addr = $('#syAddr', s.el).value, code = $('#syCode', s.el).value, mode = $('#syMode', s.el).value;
      if (code.replace(/[^A-Za-z0-9]/g, '').length !== 8) { s.data.error = 'Le code fait 8 caractères (ex. K7P2-9QXM).'; s.refresh(); return; }
      if (mode === 'replace' && Object.keys(S.days).length && !(await confirmBox('Remplacer toutes les données de cet appareil par celles du téléphone ?', 'Remplacer', true))) return;
      s.data.busy = true; s.data.error = null; s.refresh();
      try {
        const r = await Sync.connect(S, addr, code, mode, MEAL_IDS, deviceName());
        try { localStorage.setItem('calorys.syncLast', JSON.stringify({ addr })); } catch (e) { /* ignore */ }
        P.save(S); await P.flush();
        closeSheet(s); applyTheme(); render(); syncReminders();
        toast('Synchronisé avec ' + r.peer + ' : ' + r.received + ' reçu(s), ' + r.sent + ' envoyé(s)');
      } catch (e) { s.data.busy = false; s.data.error = e.message; s.refresh(); }
    }
  });
  function undoLast(meal) {
    const d = dayMut(ui.date);
    d.meals[meal].pop(); save(); render();
  }
  function openEditQuick(meal, e) {
    openSheet(() => sheetHead('Ajout rapide', mealLabel(meal)) + `<div class="form">
      <label class="field"><span>Nom</span><input id="qaName" value="${esc(e.name)}"></label>
      <label class="field"><span>Calories (kcal)</span><input id="qaK" inputmode="decimal" value="${r0(e.n.e)}"></label>
      <div class="grid3"><label class="field"><span>Glucides (g)</span><input id="qaC" inputmode="decimal" value="${e.n.c == null ? '' : fr(e.n.c)}"></label>
      <label class="field"><span>Protéines (g)</span><input id="qaP" inputmode="decimal" value="${e.n.p == null ? '' : fr(e.n.p)}"></label>
      <label class="field"><span>Lipides (g)</span><input id="qaF" inputmode="decimal" value="${e.n.f == null ? '' : fr(e.n.f)}"></label></div></div>
      <div class="sheet-actions"><button class="btn ghost danger-text" data-act="delQuick">${icon('trash')}Supprimer</button><button class="btn grow" data-act="saveQuick">${icon('check')}Enregistrer</button></div>`,
    { data: { meal, entry: e } });
  }

  /* ---------- Événements ---------- */
  document.addEventListener('click', e => {
    const tab = e.target.closest('#tabbar [data-tab]');
    if (tab) { ui.tab = tab.dataset.tab; render(); $('#view').scrollTop = 0; window.scrollTo(0, 0); return; }
    const el = e.target.closest('[data-act]');
    if (!el || el.tagName === 'SELECT' || (el.tagName === 'INPUT' && el.type !== 'button')) return;
    const fn = A[el.dataset.act];
    if (fn) { e.preventDefault(); fn(el, e); }
  });
  document.addEventListener('change', e => {
    const el = e.target;
    const act = el.dataset && el.dataset.act;
    if (act === 'pickDay' && el.value) { ui.date = el.value; render(); }
    if (act === 'setMeal') topSheet().data.meal = el.value;
    if (act === 'theme') { S.settings.theme = el.value; save(); applyTheme(); }
    if (act === 'steps') { const d = dayMut(ui.date); d.steps = Math.max(0, Math.round(num(el.value) || 0)); if (d.steps) d.stepsSrc = 'manual'; else delete d.stepsSrc; save(); render(); }
    if (act === 'gameToggleIn') { S.settings.game = el.checked; save(); render(); }
    if (act === 'aiG') { const s = topSheet(), x = s.data.items[+el.dataset.i]; const g = num(el.value); if (g > 0) { x.k = g / x.grams; s.refresh(); } }
    if (act === 'ingG') { const s = topSheet(); s.data.r.items[+el.dataset.i].g = num(el.value) || 0; s.refresh(); }
  });
  $('#fileInput').addEventListener('change', async e => {
    const f = e.target.files[0], mode = ui.fileMode;
    ui.fileMode = null; e.target.accept = '.json,application/json';
    if (!f) return;
    if (mode === 'scale' || (mode !== 'week' && /\.(csv|txt)$/i.test(f.name))) importScaleCsv(await f.text(), f.name); else restoreFrom(await f.text());
  });
  // Image de produit introuvable (hors ligne) : on la retire, sans gestionnaire en ligne (interdit par la CSP).
  document.addEventListener('error', e => { const t = e.target; if (t && t.tagName === 'IMG' && t.hasAttribute('data-rm')) t.remove(); }, true);
  $('#aiPhotoInput').addEventListener('change', e => { const f = e.target.files[0]; if (f) runPhoto(f, ui.photoMeal || defaultMeal()); });
  document.addEventListener('input', e => {
    if (e.target.id !== 'rcQ') return;
    ui.rq = e.target.value; const pos = e.target.selectionStart; render();
    const q = $('#rcQ'); if (q) { q.focus(); try { q.setSelectionRange(pos, pos); } catch (er) { /* ignore */ } }
  });
  $('#photoInput').addEventListener('change', e => { const f = e.target.files[0]; const s = sheets.find(x => x.el.querySelector('#scanVideo')); if (f && s) decodePhoto(f, s); });

  document.addEventListener('keydown', e => {
    const typing = /INPUT|SELECT|TEXTAREA/.test((document.activeElement || {}).tagName || '');
    if (e.key === 'Escape') { if (sheets.length) { closeSheet(); e.preventDefault(); } return; }
    if (!S.profile.onboarded) return;
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 's') { e.preventDefault(); A.backup(); return; }
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'f') { e.preventDefault(); if (!sheets.length) openAddFood(defaultMeal()); else { const q = $('#foodQ'); if (q) q.focus(); } return; }
    if (typing || sheets.length || e.ctrlKey || e.metaKey || e.altKey) return;
    if (ui.tab === 'journal' && e.key === 'ArrowLeft') { ui.date = addDays(ui.date, -1); render(); }
    else if (ui.tab === 'journal' && e.key === 'ArrowRight') { ui.date = addDays(ui.date, 1); render(); }
    else if (e.key === 'n' || e.key === '+') { e.preventDefault(); ui.tab = 'journal'; render(); openAddFood(defaultMeal()); }
    else if (e.key === 't') { ui.date = today(); ui.tab = 'journal'; render(); }
  });
  document.addEventListener('dragover', e => { e.preventDefault(); });
  document.addEventListener('drop', async e => {
    e.preventDefault();
    const f = e.dataTransfer && e.dataTransfer.files[0];
    if (f && /\.json$/i.test(f.name)) restoreFrom(await f.text());
  });
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) P.flush();
    else if (ui.date !== today() && S.profile.onboarded && !sheets.length && ui._lastToday && ui._lastToday !== today()) { ui.date = today(); render(); }
    ui._lastToday = today();
  });
  window.addEventListener('pagehide', () => P.flush());

  /* Bouton retour Android : renvoie true si l'appli a géré l'action. */
  window.calorysBack = function () {
    if (sheets.length) { closeSheet(); return true; }
    if (S.profile.onboarded && ui.tab !== 'journal') { ui.tab = 'journal'; render(); return true; }
    if (!S.profile.onboarded && ui.obStep > 0) { A.obBack(); return true; }
    return false;
  };

  /* ---------- Démarrage ---------- */
  async function boot() {
    try { await P.init(); } catch (e) { console.error(e); }
    try { S = migrate(await P.load()); } catch (e) { console.error(e); S = defaults(); }
    Sync.init(S);
    ui._lastToday = today();
    applyTheme();
    CAT.onChange(() => {
      for (const sh of sheets) { if (sh.opts.live) sh.refresh(); else if ($('#results', sh.el)) { sh.data.catQ = null; renderResults(sh); } }
      if (ui.tab === 'profile' && !sheets.length) render();
    });
    try { await CAT.init(); } catch (e) { console.error(e); }
    if (S.profile.onboarded && programTick(true)) save();
    render();
    syncReminders();
    if (S.profile.onboarded) healthAuto();
    if (window.CalorysNative && window.CalorysNative.takeShared) window.__calorysShared();
    takeWidgetWater(); pushWidget();
    const sp = $('#splash');
    sp.classList.add('hide'); setTimeout(() => sp.remove(), 400);
    if ('serviceWorker' in navigator && P.kind === 'web' && location.protocol === 'https:') navigator.serviceWorker.register('sw.js').catch(() => {});
  }
  window.CalorysDebug = { get state() { return S; }, ui, render, remindersPlan, waterSlots, sayText, parseScaleCsv, mergeScale };
  boot();
})();
