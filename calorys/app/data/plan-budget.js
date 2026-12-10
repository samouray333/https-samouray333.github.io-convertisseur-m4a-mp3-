/* Calorys : semaine type petit budget (moins de 40 € par semaine en moyenne).
   Valeurs nutritionnelles pour 100 g (repères Ciqual arrondis). Prix en € par kg : estimations hard discount
   (fin 2026), à vérifier en magasin. pack = taille du paquet acheté (g), unit = poids d'une pièce (g).
   scale = aliment dont la portion s'ajuste à l'objectif calorique (féculents, huile) ; les protéines restent fixes. */
window.CALORYS_PLAN = {
  foods: {
    riz: { n: 'Riz long', k: 350, p: 7, c: 78, f: 0.6, fi: 1.4, eur: 1.6, pack: 1000, scale: true, aisle: 'Épicerie' },
    pates: { n: 'Pâtes', k: 355, p: 12, c: 71, f: 1.5, fi: 3, eur: 1.1, pack: 1000, scale: true, aisle: 'Épicerie' },
    avoine: { n: "Flocons d'avoine", k: 370, p: 13, c: 59, f: 7, fi: 10, eur: 1.4, pack: 1000, scale: true, aisle: 'Épicerie' },
    lentilles: { n: 'Lentilles vertes sèches', k: 330, p: 24, c: 49, f: 1.5, fi: 11, eur: 2.6, pack: 1000, aisle: 'Épicerie' },
    tomate: { n: 'Tomates concassées (boîte 400 g)', k: 25, p: 1.2, c: 4, f: 0.2, fi: 1, eur: 1.6, pack: 400, aisle: 'Épicerie' },
    thon: { n: 'Thon au naturel (boîte, 104 g égoutté)', k: 115, p: 26, c: 0, f: 1, eur: 11.5, pack: 104, unit: 104, uname: 'boîte', aisle: 'Épicerie' },
    huile: { n: 'Huile de colza', k: 900, p: 0, c: 0, f: 100, eur: 2.3, pack: 920, scale: true, aisle: 'Épicerie' },
    steak: { n: 'Steaks hachés 5 % surgelés (10 × 100 g)', k: 125, p: 21, c: 0, f: 5, eur: 7.9, pack: 1000, unit: 100, uname: 'steak', aisle: 'Surgelés' },
    hv: { n: 'Haricots verts surgelés', k: 30, p: 1.8, c: 4.5, f: 0.2, fi: 3, eur: 1.7, pack: 1000, aisle: 'Surgelés' },
    fblanc: { n: 'Fromage blanc 0 % (1 kg)', k: 46, p: 7.5, c: 4, f: 0.1, eur: 2.1, pack: 1000, aisle: 'Frais' },
    lait: { n: 'Lait demi-écrémé (1 L)', k: 46, p: 3.3, c: 4.8, f: 1.6, eur: 0.95, pack: 1000, aisle: 'Frais' },
    oeuf: { n: 'Œufs (boîte de 18)', k: 140, p: 12.5, c: 0.5, f: 9.5, eur: 4.65, pack: 990, unit: 55, uname: 'œuf', aisle: 'Frais' },
    pdt: { n: 'Pommes de terre (2,5 kg)', k: 80, p: 2, c: 17, f: 0.1, fi: 1.5, eur: 1.1, pack: 2500, scale: true, aisle: 'Fruits et légumes' },
    banane: { n: 'Bananes', k: 90, p: 1.2, c: 20, f: 0.3, fi: 2, eur: 1.9, pack: 1000, unit: 120, uname: 'banane', aisle: 'Fruits et légumes' },
    carotte: { n: 'Carottes (1 kg)', k: 36, p: 0.8, c: 7, f: 0.2, fi: 2.5, eur: 1.2, pack: 1000, aisle: 'Fruits et légumes' },
    oignon: { n: 'Oignons (1 kg)', k: 40, p: 1.2, c: 8, f: 0.1, fi: 1.5, eur: 1.5, pack: 1000, aisle: 'Fruits et légumes' }
  },
  days: {
    A: {
      short: 'Chili',
      name: 'Chili lentilles-bœuf · omelette',
      meals: [
        { meal: 'lunch', name: 'Chili lentilles-bœuf et riz', items: [['lentilles', 80], ['steak', 150], ['tomate', 200], ['oignon', 50], ['riz', 70]],
          how: 'Cuis les lentilles 25 min à l\'eau (ou la veille). Fais revenir l\'oignon, ajoute le steak émietté, les tomates, les lentilles, cumin et paprika, laisse mijoter 10 min. Riz à côté.' },
        { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
        { meal: 'dinner', name: 'Omelette, pommes de terre, haricots verts', items: [['oeuf', 220], ['pdt', 300], ['hv', 300], ['huile', 10]],
          how: 'Pommes de terre à l\'eau 20 min, haricots verts 10 min. Omelette de 4 œufs dans une cuillère d\'huile.' }
      ]
    },
    B: {
      short: 'Pâtes',
      name: 'Pâtes au thon · riz sauté',
      meals: [
        { meal: 'lunch', name: 'Pâtes thon-tomate', items: [['pates', 110], ['thon', 104], ['tomate', 200], ['oignon', 50], ['huile', 5]],
          how: 'Oignon revenu dans un peu d\'huile, tomates 10 min, thon émietté à la fin. Mélange avec les pâtes.' },
        { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
        { meal: 'dinner', name: 'Riz sauté aux œufs, thon et carottes', items: [['riz', 90], ['oeuf', 110], ['thon', 104], ['carotte', 200], ['huile', 10]],
          how: 'Riz cuit (la veille, c\'est encore mieux). Poêle les carottes en dés 5 min, ajoute le riz, puis 2 œufs brouillés et le thon. Sauce soja si tu en as.' }
      ]
    },
    C: {
      short: 'Dhal',
      name: 'Dhal de lentilles · steak-purée',
      meals: [
        { meal: 'lunch', name: 'Dhal de lentilles au curry, riz', items: [['lentilles', 100], ['riz', 60], ['carotte', 150], ['oignon', 50], ['tomate', 200], ['huile', 10]],
          how: 'Oignon et carottes en dés revenus dans l\'huile, ajoute lentilles sèches, tomates, 2 verres d\'eau et une cuillère de curry. 25 min à feu doux. Riz à côté.' },
        { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
        { meal: 'dinner', name: 'Steak haché, purée, haricots verts', items: [['steak', 150], ['pdt', 350], ['hv', 300], ['lait', 50], ['huile', 5]],
          how: 'Pommes de terre à l\'eau 20 min, écrasées avec le lait. Steak à la poêle, haricots verts 10 min.' }
      ]
    }
  },
  week: ['A', 'B', 'C', 'A', 'B', 'C', 'A'],
  tips: [
    'Le dimanche, cuis d\'avance le riz, les lentilles et les pommes de terre pour 2 ou 3 jours : la semaine devient facile.',
    'Faim ? Ajoute des haricots verts ou des carottes à volonté, ou 200 g de fromage blanc 0 % en plus.',
    'Tu jeûnes en 16:8 ? Ces journées tiennent entre 12 h et 20 h. Faim le matin : prends la collation au petit-déjeuner.',
    'Épices, sel, poivre, ail, sauce soja : quasiment pas de calories, et ça change tout.'
  ]
};
