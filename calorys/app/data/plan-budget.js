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
    oignon: { n: 'Oignons (1 kg)', k: 40, p: 1.2, c: 8, f: 0.1, fi: 1.5, eur: 1.5, pack: 1000, aisle: 'Fruits et légumes' },
    clem: { n: 'Clémentines', k: 47, p: 0.9, c: 10, f: 0.2, fi: 1.7, eur: 2.5, pack: 1000, unit: 70, uname: 'clémentine', aisle: 'Fruits et légumes' },
    cuisse: { n: 'Hauts de cuisse de poulet (poids avec os)', k: 142, p: 12.8, c: 0, f: 10, eur: 4.5, pack: 1000, aisle: 'Frais' },
    colin: { n: "Filets de colin d'Alaska surgelés (400 g)", k: 75, p: 17, c: 0, f: 0.8, eur: 8, pack: 400, aisle: 'Surgelés' },
    ppois: { n: 'Petits pois surgelés', k: 80, p: 5.5, c: 11, f: 0.5, fi: 5, eur: 2, pack: 1000, aisle: 'Surgelés' },
    poelee: { n: 'Poêlée de légumes surgelés', k: 35, p: 1.5, c: 5, f: 0.8, fi: 2.5, eur: 1.6, pack: 1000, aisle: 'Surgelés' },
    epinards: { n: 'Épinards hachés surgelés', k: 25, p: 3, c: 1.5, f: 0.5, fi: 2.5, eur: 1.8, pack: 1000, aisle: 'Surgelés' },
    semoule: { n: 'Semoule (couscous)', k: 360, p: 12, c: 72, f: 1.5, fi: 3, eur: 1.4, pack: 1000, scale: true, aisle: 'Épicerie' },
    poischiches: { n: 'Pois chiches (boîte, 265 g égouttés)', k: 120, p: 7, c: 15, f: 2.5, fi: 5, eur: 3.2, pack: 265, unit: 265, uname: 'boîte', aisle: 'Épicerie' },
    hrouges: { n: 'Haricots rouges (boîte, 250 g égouttés)', k: 115, p: 8, c: 15, f: 0.5, fi: 6, eur: 3, pack: 250, unit: 250, uname: 'boîte', aisle: 'Épicerie' },
    sardines: { n: "Sardines à l'huile (boîte, 95 g égouttées)", k: 210, p: 24, c: 0, f: 12, eur: 12.1, pack: 95, unit: 95, uname: 'boîte', aisle: 'Épicerie' },
    pain: { n: 'Pain de mie complet (500 g)', k: 250, p: 9, c: 42, f: 4, fi: 6, eur: 2.8, pack: 500, scale: true, aisle: 'Épicerie' },
    pates_sg: { n: 'Pâtes sans gluten, riz et maïs (500 g)', k: 355, p: 7, c: 78, f: 1.5, fi: 2, eur: 3, pack: 500, scale: true, aisle: 'Épicerie' },
    polenta: { n: 'Polenta, semoule de maïs (500 g)', k: 360, p: 8, c: 77, f: 1.5, fi: 2, eur: 2.6, pack: 500, scale: true, aisle: 'Épicerie' },
    galettes_riz: { n: 'Galettes de riz soufflé (130 g)', k: 385, p: 8, c: 81, f: 3, fi: 3, eur: 9.2, pack: 130, unit: 8, uname: 'galette', scale: true, aisle: 'Épicerie' },
    avoine_sg: { n: "Flocons d'avoine certifiés sans gluten (500 g)", k: 370, p: 13, c: 59, f: 7, fi: 10, eur: 5, pack: 500, scale: true, aisle: 'Épicerie' }
  },
  /* Mode sans gluten : chaque ingrédient à gluten est remplacé (r = coefficient de poids, à calories égales). */
  gf: { pates: { to: 'pates_sg', r: 1 }, semoule: { to: 'polenta', r: 1 }, pain: { to: 'galettes_riz', r: 0.65 }, avoine: { to: 'avoine_sg', r: 1 } },
  weeks: [
    { name: 'Semaine 1', sub: 'Lentilles, bœuf, thon', week: ['A', 'B', 'C', 'A', 'B', 'C', 'A'],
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
      } },
    { name: 'Semaine 2', sub: 'Poulet, pois chiches, poisson', week: ['D', 'E', 'F', 'D', 'E', 'F', 'D'],
      days: {
        D: { short: 'Couscous', name: 'Poulet-semoule · omelette aux épinards', meals: [
          { meal: 'lunch', name: 'Poulet rôti, semoule et légumes', items: [['cuisse', 300], ['semoule', 80], ['poelee', 300], ['huile', 5]],
            how: 'Hauts de cuisse au four 40 min à 200 °C (cuis-en pour 2 jours). Semoule : autant d\'eau bouillante que de semoule, 5 min couvert. Légumes à la poêle.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, clémentines, lait', items: [['fblanc', 400], ['avoine', 40], ['clem', 140], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et 2 clémentines, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Omelette aux épinards, pommes de terre', items: [['oeuf', 220], ['epinards', 200], ['pdt', 300], ['huile', 5]],
            how: 'Épinards 5 min à la poêle, verse 4 œufs battus par-dessus. Pommes de terre à l\'eau 20 min.' }] },
        E: { short: 'Curry', name: 'Curry de pois chiches · sardines-patates', meals: [
          { meal: 'lunch', name: 'Curry de pois chiches et œufs durs, riz', items: [['poischiches', 265], ['oeuf', 110], ['tomate', 200], ['oignon', 50], ['riz', 60], ['huile', 5]],
            how: 'Oignon revenu, tomates, pois chiches égouttés et une cuillère de curry, 10 min. 2 œufs durs (10 min) coupés dessus. Riz à côté.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Sardines, pommes de terre, haricots verts', items: [['sardines', 95], ['pdt', 300], ['hv', 300]],
            how: 'Pommes de terre à l\'eau 20 min, haricots verts 10 min, sardines égouttées écrasées dessus avec un filet de citron si tu en as.' }] },
        F: { short: 'Bolo', name: 'Pâtes bolognaise · colin-riz', meals: [
          { meal: 'lunch', name: 'Pâtes bolognaise', items: [['pates', 100], ['steak', 150], ['tomate', 200], ['oignon', 50]],
            how: 'Oignon et steak émietté à la poêle, tomates, herbes, 10 min. Mélange avec les pâtes.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, clémentines, lait', items: [['fblanc', 400], ['avoine', 40], ['clem', 140], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et 2 clémentines, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Colin, riz et petits pois', items: [['colin', 200], ['riz', 70], ['ppois', 200], ['huile', 10]],
            how: 'Colin encore surgelé à la poêle couverte 12 min avec un peu d\'huile, sel, poivre. Riz et petits pois à l\'eau.' }] }
      } },
    { name: 'Semaine 3', sub: 'Haricots rouges, œufs, poulet', week: ['G', 'H', 'I', 'G', 'H', 'I', 'G'],
      days: {
        G: { short: 'Chili', name: 'Chili haricots rouges · chakchouka', meals: [
          { meal: 'lunch', name: 'Chili haricots rouges et bœuf, riz', items: [['hrouges', 250], ['steak', 100], ['tomate', 200], ['oignon', 50], ['riz', 60]],
            how: 'Oignon et steak émietté, tomates, haricots rouges égouttés, cumin et paprika, 10 min. Riz à côté.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Chakchouka (œufs dans la sauce tomate), pain', items: [['oeuf', 220], ['tomate', 200], ['poelee', 200], ['pain', 60], ['huile', 5]],
            how: 'Légumes à la poêle, tomates, 5 min. Creuse 4 trous, casse un œuf dans chaque, couvre 6 min. Avec 2 tranches de pain.' }] },
        H: { short: 'Salade', name: 'Salade lentilles-thon · poulet-patates', meals: [
          { meal: 'lunch', name: 'Salade de lentilles, thon et œuf', items: [['lentilles', 80], ['thon', 104], ['oeuf', 55], ['carotte', 150], ['huile', 10]],
            how: 'Lentilles cuites froides, carottes râpées, thon, un œuf dur, vinaigrette (huile, vinaigre, moutarde). Se prépare la veille.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, clémentines, lait', items: [['fblanc', 400], ['avoine', 40], ['clem', 140], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et 2 clémentines, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Poulet au four, pommes de terre, haricots verts', items: [['cuisse', 300], ['pdt', 350], ['hv', 200]],
            how: 'Hauts de cuisse et pommes de terre en quartiers sur la même plaque, 40 min à 200 °C. Haricots verts 10 min.' }] },
        I: { short: 'Pâtes', name: 'Pâtes thon-petits pois · soupe lentilles-œufs', meals: [
          { meal: 'lunch', name: 'Pâtes au thon et petits pois, sauce fromage blanc', items: [['pates', 100], ['thon', 104], ['ppois', 150], ['fblanc', 100], ['huile', 5]],
            how: 'Petits pois dans l\'eau des pâtes les 5 dernières minutes. Égoutte, ajoute le thon et le fromage blanc, poivre.' },
          { meal: 'snack', name: 'Fromage blanc, avoine, banane, lait', items: [['fblanc', 400], ['avoine', 40], ['banane', 120], ['lait', 300]],
          how: 'Fromage blanc avec les flocons et la banane en rondelles, un grand verre de lait à côté.' },
          { meal: 'dinner', name: 'Soupe de lentilles et carottes, œufs, pain', items: [['lentilles', 80], ['carotte', 200], ['oignon', 50], ['oeuf', 110], ['pain', 60]],
            how: 'Oignon, carottes, lentilles et 1 litre d\'eau, 25 min, mixe ou pas. 2 œufs durs et 2 tranches de pain à côté.' }] }
      } }
  ],
  tips: [
    'Le dimanche, cuis d\'avance le riz, les lentilles et les pommes de terre pour 2 ou 3 jours : la semaine devient facile.',
    'Faim ? Ajoute des haricots verts ou des carottes à volonté, ou 200 g de fromage blanc 0 % en plus.',
    'Tu jeûnes en 16:8 ? Ces journées tiennent entre 12 h et 20 h. Faim le matin : prends la collation au petit-déjeuner.',
    'Épices, sel, poivre, ail, sauce soja : quasiment pas de calories, et ça change tout.',
    'Sans gluten : vérifie la mention « sans gluten » ou l\'épi barré sur les sauces, bouillons, épices en mélange et charcuteries. La sauce soja classique contient du blé : prends du tamari sans gluten.'
  ]
};
