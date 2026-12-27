// Générateur d'accroches et de titres, 100 % local
export const ACCROCHES = [
  'Arrête de {s} comme ça.', 'J’ai testé {s} pendant 7 jours. Voilà ce qui a changé.', 'Personne ne te dit ça sur {s}.',
  'Si tu débutes avec {s}, regarde ça d’abord.', '3 erreurs que tout le monde fait avec {s}.', 'Le vrai problème avec {s}, c’est pas ce que tu crois.',
  'Voilà ce que j’aurais voulu savoir avant {s}.', 'En 30 secondes, je t’explique {s}.', 'J’ai demandé à un pro son avis sur {s}.',
  '{S} avec 10 euros, c’est possible ?', 'Tu fais {s} ? Alors tu connais forcément ça.', 'La plupart des gens abandonnent {s} à cause de ça.',
  'Regarde bien la fin : {s} comme tu ne l’as jamais vu.', 'J’avais tort sur {s}.', 'Avant, après : {s} en un seul essai.',
  'Est-ce que {s} vaut vraiment le coup ?', 'Le détail qui change tout avec {s}.', 'On m’a dit que {s} était impossible. J’ai essayé.',
];
export const TITRES = [
  { f: 'J’ai testé {s} pendant 30 jours', a: 'Défi dans le temps' }, { f: '{S} : les 5 erreurs à éviter', a: 'Liste d’erreurs' },
  { f: 'Pourquoi tout le monde se trompe sur {s}', a: 'Idée reçue' }, { f: '{S} pour débutant, de zéro à autonome', a: 'Guide complet' },
  { f: '{S} à 10 € contre {s} à 1 000 €', a: 'Comparaison de prix' }, { f: 'Je recommence {s} de zéro', a: 'Nouveau départ' },
  { f: 'La vérité sur {s}', a: 'Coulisses' }, { f: 'Comment j’ai progressé en {s} sans y passer mes journées', a: 'Méthode' },
  { f: '{S} : ce que personne ne montre', a: 'Coulisses' }, { f: 'J’ai essayé la pire version de {s}', a: 'Extrême' },
  { f: '{S} en 2027 : ça vaut encore le coup ?', a: 'Actualité' }, { f: 'Un débutant contre un pro : {s}', a: 'Duel' },
  { f: '24 heures avec {s}', a: 'Immersion' }, { f: 'Je réponds à vos questions sur {s}', a: 'Communauté' },
];
export function remplir(modele, sujet) {
  const s = sujet.trim();
  return modele.replaceAll('{S}', s[0].toUpperCase() + s.slice(1)).replaceAll('{s}', s).replaceAll('2027', String(new Date().getFullYear() + (new Date().getMonth() > 9 ? 1 : 0)));
}
export const tirer = (liste, n) => [...liste].map((x) => [Math.random(), x]).sort((a, b) => a[0] - b[0]).slice(0, n).map((x) => x[1]);
export const TRAMES = {
  short: '[0-2 s] Accroche : \n\n[2-10 s] Le problème ou l’enjeu : \n\n[10-35 s] La démonstration, une idée par phrase : \n\n[Fin] La chute, qui donne envie de revoir le début : \n',
  long: '[0-15 s] Promesse : ce que le spectateur va obtenir\n\n[15-45 s] Pourquoi c’est important, et pourquoi toi\n\n[Partie 1] \n\n[Partie 2] \n\n[Partie 3] \n\n[Fin] Le résultat, puis la vidéo à regarder ensuite\n',
};
export const promptIA = (v, niche) => `Tu es scénariste pour YouTube, en français. Ma chaîne parle de : ${niche || '(à préciser)'}.
Écris le script d’${v.format === 'short' ? 'un Short de 30 à 45 secondes (environ 100 mots)' : 'une vidéo longue de 8 minutes environ'} sur : « ${v.titre} ».
${v.accroche ? `Accroche de départ : ${v.accroche}\n` : ''}Règles : phrases courtes, langage parlé, une accroche dans la première phrase, aucune introduction du type « salut à tous », une relance toutes les ${v.format === 'short' ? '8 secondes' : '60 secondes'}, une fin nette.
Donne ensuite 5 titres de moins de ${v.format === 'short' ? 40 : 60} caractères et une description de 3 lignes.`;
