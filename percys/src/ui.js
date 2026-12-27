export const $ = (s, e = document) => e.querySelector(s);
export const $$ = (s, e = document) => [...e.querySelectorAll(s)];
export const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
export const nb = (n) => (n == null ? '–' : n >= 1e6 ? (n / 1e6).toFixed(n >= 1e7 ? 0 : 1).replace('.', ',') + ' M' : n >= 1e4 ? Math.round(n / 1e3) + ' k' : Math.round(n).toLocaleString('fr-FR'));
const P = {
  jour: 'M4 12 12 4l8 8M6 10v9h12v-9', videos: 'M4 5h16v14H4zM4 9h16M8 5l2 4M14 5l2 4', shorts: 'M7 3h10v18H7zM10.5 9v6l4-3z', mini: 'M3 5h18v14H3zM3 16l5-5 4 4 3-3 6 5M15 9h.01', stats: 'M4 20V10M10 20V4M16 20v-8M21 20H3',
  autres: 'M5 12h.01M12 12h.01M19 12h.01', veille: 'M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12zM12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6z', reglages: 'M4 7h10M18 7h2M4 17h2M10 17h10M16 5v4M8 15v4', com: 'M4 5h16v11H9l-5 4z', plus: 'M12 5v14M5 12h14', croix: 'M6 6l12 12M18 6 6 18', play: 'M7 4v16l13-8z', pause: 'M7 4v16M17 4v16', suppr: 'M4 7h16M9 7V4h6v3M6 7l1 13h10l1-13', copie: 'M8 8h12v12H8zM4 16V4h12', de: 'M4 4h16v16H4zM8 8h.01M16 16h.01M12 12h.01', prompteur: 'M4 5h16M4 10h10M4 15h16M4 20h8', haut: 'M12 19V5M6 11l6-6 6 6', bas: 'M12 5v14M6 13l6 6 6-6', texte: 'M5 6V4h14v2M12 4v16M9 20h6', sync: 'M20 7v5h-5M4 17v-5h5M6 8a7 7 0 0 1 13 2M18 16A7 7 0 0 1 5 14', lien: 'M14 4h6v6M20 4l-9 9M18 14v6H4V6h6', ciseaux: 'M6 8a2 2 0 1 0 0-4 2 2 0 0 0 0 4zM6 20a2 2 0 1 0 0-4 2 2 0 0 0 0 4zM8 7l12 11M8 17 20 6',
};
export const ico = (n) => `<svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="${P[n]}"/></svg>`;
export function rendre(hote, html, actions = {}) { // remplace la vue et branche les clics [data-a]
  const r = document.createElement('div'); r.className = 'vue'; r.innerHTML = html; hote.replaceChildren(r); brancher(r, actions); return r;
}
export function brancher(r, actions) {
  r.addEventListener('click', async (e) => {
    const b = e.target.closest('[data-a]'); if (!b || !r.contains(b) || b.disabled) return; const f = actions[b.dataset.a]; if (!f) return;
    try { const p = f(b.dataset.v, b, e); if (p?.then) { b.setAttribute('aria-busy', 'true'); await p; } } catch (x) { if (x.name !== 'AbortError') { console.error(x); toast(x.message || String(x), 'erreur'); } } finally { b.removeAttribute('aria-busy'); }
  });
}
let zt;
export function toast(txt, type = '', bouton) {
  zt ??= document.body.appendChild(Object.assign(document.createElement('div'), { className: 'toasts' })); zt.setAttribute('role', 'status');
  $$('.toast').forEach((x) => x.remove()); const t = document.createElement('div'); t.className = 'toast ' + type; t.innerHTML = `<span>${esc(txt)}</span>${bouton ? `<button>${esc(bouton.nom)}</button>` : ''}`;
  if (bouton) t.lastChild.onclick = () => { bouton.f(); t.remove(); }; const d = $('dialog[open]:last-of-type'); (d || zt).append(t); setTimeout(() => t.remove(), bouton || type === 'erreur' ? 8000 : 3500);
}
export function dialogue(html, classe = '', actions = {}, fermeture) {
  const d = document.createElement('dialog'); d.className = classe; d.innerHTML = html; document.body.append(d); d.fermer = () => d.close();
  brancher(d, { fermer: d.fermer, ...actions }); d.addEventListener('close', () => { fermeture?.(); d.remove(); }); d.showModal(); return d;
}
export const confirmer = (titre, detail, oui, danger = true) => new Promise((ok) => {
  let r = false; dialogue(`<h2>${esc(titre)}</h2><p>${esc(detail)}</p><div class="ligne fin"><button class="b" data-a="fermer">Annuler</button><button class="b ${danger ? 'danger' : 'fort'}" data-a="oui">${esc(oui)}</button></div>`, 'petit', { oui: (_, b) => { r = true; b.closest('dialog').close(); } }, () => ok(r));
});
export const choisir = (accept, multiple) => new Promise((ok) => { const i = document.createElement('input'); i.type = 'file'; i.accept = accept; i.multiple = !!multiple; i.hidden = true; document.body.append(i); i.onchange = () => { ok(multiple ? [...i.files] : i.files[0]); i.remove(); }; i.oncancel = () => { ok(multiple ? [] : null); i.remove(); }; i.click(); });
export const vide = (titre, txt, bouton = '') => `<div class="vide"><h3>${titre}</h3><p>${txt}</p>${bouton}</div>`;
