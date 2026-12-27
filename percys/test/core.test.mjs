import test from 'node:test'; import assert from 'node:assert/strict';
import * as C from '../src/core.js'; import * as I from '../src/idees.js';
const eq = assert.deepEqual, proche = (a, b, e = 0.03) => assert.ok(Math.abs(a - b) < e, `${a} ~ ${b}`);
test('dates et semaines', () => { eq(C.lundi('2026-12-27'), '2026-12-21'); eq(C.plusJours('2026-12-31', 1), '2027-01-01'); eq(C.plusJours('2027-03-28', 1), '2027-03-29'); });
test('série de semaines', () => {
  const v = (d) => C.nouvelleVideo({ statut: 'publie', date: d });
  eq(C.serieSemaines([v('2026-12-21'), v('2026-12-15'), v('2026-12-08')], { short: 1, long: 0 }, '2026-12-26'), 3);
  eq(C.serieSemaines([v('2026-12-15')], { short: 1, long: 0 }, '2026-12-26'), 1);
  eq(C.serieSemaines([], { short: 1, long: 0 }, '2026-12-26'), 0); eq(C.serieSemaines([], { short: 0, long: 0 }, '2026-12-26'), 0);
});
test('paliers de monétisation', () => { eq(C.paliers('2027-01-31')[1].heures, 4000); eq(C.paliers('2027-02-01')[1].heures, 8000); eq(C.paliers('2027-02-01')[0].abos, 500); });
test('temps source et sortie', () => {
  const s = [[1, 2], [5, 7]]; eq(C.dureeSegments(s), 3); eq(C.versSource(s, 0.5), 1.5); eq(C.versSource(s, 1), 5); eq(C.versSortie(s, 5.5), 1.5); eq(C.versSortie(s, 3), 1); eq(C.versSortie(s, 9), 3);
});
test('détection des silences', () => {
  const sr = 8000, p = new Float32Array(sr * 6);
  for (let i = 0; i < p.length; i++) { const t = i / sr; p[i] = ((t > 1 && t < 2) || (t > 4 && t < 5) ? Math.sin(t * 1500) * 0.5 : Math.sin(i * 12.9) * 0.003); }
  const s = C.parties(C.enveloppe(p, sr), 10); eq(s.length, 2); proche(s[0][0], 10.9); proche(s[0][1], 12.1); proche(s[1][0], 13.9);
  eq(C.parties(C.enveloppe(new Float32Array(8000), 8000), 3), [[3, 4]]);
});
test('sous-titres', () => {
  const m = C.repartir('Bonjour à tous. On y va maintenant'.split(' '), [[0, 2], [4, 6]]);
  eq(m[0].s, 0); assert.ok(m.every((x, i) => !i || x.s >= m[i - 1].s)); assert.ok(m.at(-1).e <= 6);
  const g = C.grouper(m); eq(g[0].t, 'Bonjour à tous.'); assert.ok(g.every((l) => l.mots.length <= 3));
  eq(C.reecrire(g[0], 'Salut à tous.').mots[0].s, g[0].mots[0].s); eq(C.reecrire(g[0], 'Salut').mots.length, 1);
  const srt = C.versSrt([{ s: 5, e: 6, t: 'ok' }], [[4, 7]]); assert.match(srt, /00:00:01,000 --> 00:00:02,000\nok/);
  const l = C.lireSrt(srt); eq(l[0].t, 'ok'); proche(l[0].s, 1, 0.002); eq(C.lireSrt('WEBVTT\n\n00:01.500 --> 00:02.000\nsalut\n')[0].s, 1.5);
});
test('titres et tags', () => {
  assert.ok(C.analyseTitre('J’ai testé 3 routines').every((r) => r.ok)); assert.ok(C.analyseTitre('MA VIDEO TROP COOL!!').some((r) => !r.ok));
  eq(C.nettoieTags('#a, b c,A,'), ['a', 'b c']); eq(C.longueurTags(['a', 'b c']), 7); eq(I.remplir('{S} et {s}', 'la boxe'), 'La boxe et la boxe');
});
test('export YouTube Studio', () => {
  const fr = 'Contenu,Titre de la vidéo,Heure de publication de la vidéo,Durée,Vues,Durée de visionnage (heures),Abonnés,Impressions,Taux de clics par impressions (%)\nTotal,,,,100,3,1,900,"4,5"\nabcdefghijk,"Mon ""titre"", oui","12 déc. 2026",45,1234,"3,5",7,900,"4,5"\n';
  const [v] = C.lireExportStudio(fr); eq([v.titre, v.date, v.duree, v.stats.vues, v.stats.ctr, v.stats.heures], ['Mon "titre", oui', '2026-12-12', 45, 1234, 4.5, 3.5]);
  const en = 'Content,Video title,Video publish time,Duration,Views,Impressions click-through rate (%)\nabcdefghijk,Hi,"Jul 3, 2026",600,99,2.1\n'; eq(C.lireExportStudio(en)[0].date, '2026-07-03');
  assert.throws(() => C.lireExportStudio('a,b\n1,2'));
  const vids = [C.nouvelleVideo({ titre: 'hi' })]; eq(C.fusionner(vids, C.lireExportStudio(en)), { nv: 0, maj: 1 }); eq(vids[0].statut, 'publie');
  eq(C.fusionner(vids, C.lireExportStudio(en)), { nv: 0, maj: 1 }); eq(C.dureeIso('PT1H2M3S'), 3723);
});
test('stats et csv', () => {
  const v = [100, 100, 100, 500].map((n, i) => C.nouvelleVideo({ statut: 'publie', titre: 't' + i, stats: { vues: n } }));
  eq(C.ratios(v).de(v[3]), 5); assert.match(C.conseils(v)[0].t, /t3/); assert.match(C.conseils([])[0].t, /recul/);
  assert.match(C.versCsv([C.nouvelleVideo({ titre: '=HYPERLINK(1)' })]), /"'=HYPERLINK/);
});
