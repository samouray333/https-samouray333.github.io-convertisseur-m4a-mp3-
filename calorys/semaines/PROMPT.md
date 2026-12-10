# Prompt pour créer une semaine Calorys

1. Copie tout le texte entre les deux lignes ci-dessous et colle-le dans ChatGPT, Gemini ou Claude.
2. Remplis les crochets (profil, objectif de Calorys, thème, ce que tu n'aimes pas), ou efface ceux qui ne servent pas.
3. Copie toute la réponse de l'IA (le JSON, qui commence par « { »).
4. Dans Calorys : Ma semaine petit budget > + Ajouter > colle-la dans la case > « Ajouter cette semaine » (ou choisis un fichier .json si tu l'as enregistrée). S'il y a une erreur, Calorys dit laquelle : recopie ce message à l'IA et demande-lui de corriger.

Pour la semaine suivante, ajoute les plats que tu viens de faire à la liste « Pas les mêmes plats que… » et change le numéro.

---

Tu es diététicien et tu cuisines pas cher. Crée une semaine de repas pour mon appli Calorys, sous forme d'un fichier JSON que j'importerai tel quel.

MON PROFIL ET MES RÈGLES
- [Homme ou femme], [âge] ans, [taille], environ [poids] kg, objectif perte de poids, [ton sport et sa fréquence].
- Environ [ton objectif Calorys] kcal et au moins [protéines Calorys] g de protéines par jour (l'appli ajuste ensuite les féculents et l'huile à mon objectif exact).
- Budget : 35 à 38 € de nourriture pour la semaine (supermarché discount en France), donc moins de 5,50 € par jour.
- Jeûne 16:8 : je mange entre 12 h et 20 h. Chaque journée a 3 repas : "lunch" (déjeuner), "snack" (collation vers 16 h) et "dinner" (dîner). Pas de "breakfast".
- Plats simples, 30 minutes maximum, avec peu d'ingrédients différents sur la semaine (10 à 18) pour limiter les achats.
- Thème de la semaine : [ÉCRIS ICI CE QUE TU VEUX, par exemple : plats mexicains, poisson, sans porc, batch cooking, plats d'hiver, ou laisse vide].
- Je n'aime pas : [ÉCRIS ICI, ou laisse vide].
- Régime : [SANS GLUTEN, ou efface cette ligne]. Si c'est sans gluten : jamais de blé, orge, seigle, épeautre, ni des ingrédients marqués « CONTIENT DU GLUTEN » ; utilise pates_sg, polenta, galettes_riz et avoine_sg à la place ; pas de sauce soja classique (tamari sans gluten), pas de chapelure, farine, bouillon cube ou sauce industrielle sans préciser « sans gluten ».

LA SEMAINE
- 3 types de journée (identifiants "A", "B", "C"), qui tournent sur les 7 jours : "week": ["A","B","C","A","B","C","A"].
- La collation est la même tous les jours ou presque : fromage blanc 0 % 400 g, flocons d'avoine 40 g, un fruit, lait 300 ml (c'est elle qui apporte beaucoup de protéines pour pas cher). Tu peux varier le fruit.
- Chaque repas a un nom, ses ingrédients avec leur poids en grammes (le lait en ml), et une recette en une ou deux phrases ("how"), en français, en tutoyant.
- Pas les mêmes plats que mes semaines existantes : chili lentilles-bœuf, pâtes au thon, dhal, poulet-semoule, curry de pois chiches, bolognaise, colin-riz, chakchouka, salade lentilles-thon, soupe de lentilles, riz cantonais, hachis parmentier, poulet basquaise, tortilla, carbonara, tofu sauté, galettes de lentilles, soupe de pois cassés, gratin pâtes-thon, chili con carne.

INGRÉDIENTS QUE L'APPLI CONNAÎT DÉJÀ (utilise exactement ces identifiants, sans les redéfinir)
- riz : Riz long · 350 kcal, 7 g prot. /100 g · 1,6 €/kg · portion ajustée
- pates : Pâtes · 355 kcal, 12 g prot. /100 g · 1,1 €/kg · portion ajustée · CONTIENT DU GLUTEN
- avoine : Flocons d'avoine · 370 kcal, 13 g prot. /100 g · 1,4 €/kg · portion ajustée · CONTIENT DU GLUTEN
- lentilles : Lentilles vertes sèches · 330 kcal, 24 g prot. /100 g · 2,6 €/kg
- tomate : Tomates concassées (boîte 400 g) · 25 kcal, 1.2 g prot. /100 g · 1,6 €/kg
- thon : Thon au naturel (boîte, 104 g égoutté) · 115 kcal, 26 g prot. /100 g · 11,5 €/kg · 1 boîte = 104 g
- huile : Huile de colza · 900 kcal, 0 g prot. /100 g · 2,3 €/kg · portion ajustée
- steak : Steaks hachés 5 % surgelés (10 × 100 g) · 125 kcal, 21 g prot. /100 g · 7,9 €/kg · 1 steak = 100 g
- hv : Haricots verts surgelés · 30 kcal, 1.8 g prot. /100 g · 1,7 €/kg
- fblanc : Fromage blanc 0 % (1 kg) · 46 kcal, 7.5 g prot. /100 g · 2,1 €/kg
- lait : Lait demi-écrémé (1 L) · 46 kcal, 3.3 g prot. /100 g · 0,95 €/kg
- oeuf : Œufs (boîte de 18) · 140 kcal, 12.5 g prot. /100 g · 4,65 €/kg · 1 œuf = 55 g
- pdt : Pommes de terre (2,5 kg) · 80 kcal, 2 g prot. /100 g · 1,1 €/kg · portion ajustée
- banane : Bananes · 90 kcal, 1.2 g prot. /100 g · 1,9 €/kg · 1 banane = 120 g
- carotte : Carottes (1 kg) · 36 kcal, 0.8 g prot. /100 g · 1,2 €/kg
- oignon : Oignons (1 kg) · 40 kcal, 1.2 g prot. /100 g · 1,5 €/kg
- clem : Clémentines · 47 kcal, 0.9 g prot. /100 g · 2,5 €/kg · 1 clémentine = 70 g
- cuisse : Hauts de cuisse de poulet (poids avec os) · 142 kcal, 12.8 g prot. /100 g · 4,5 €/kg
- colin : Filets de colin d'Alaska surgelés (400 g) · 75 kcal, 17 g prot. /100 g · 8 €/kg
- ppois : Petits pois surgelés · 80 kcal, 5.5 g prot. /100 g · 2 €/kg
- poelee : Poêlée de légumes surgelés · 35 kcal, 1.5 g prot. /100 g · 1,6 €/kg
- epinards : Épinards hachés surgelés · 25 kcal, 3 g prot. /100 g · 1,8 €/kg
- semoule : Semoule (couscous) · 360 kcal, 12 g prot. /100 g · 1,4 €/kg · portion ajustée · CONTIENT DU GLUTEN
- poischiches : Pois chiches (boîte, 265 g égouttés) · 120 kcal, 7 g prot. /100 g · 3,2 €/kg · 1 boîte = 265 g
- hrouges : Haricots rouges (boîte, 250 g égouttés) · 115 kcal, 8 g prot. /100 g · 3 €/kg · 1 boîte = 250 g
- sardines : Sardines à l'huile (boîte, 95 g égouttées) · 210 kcal, 24 g prot. /100 g · 12,1 €/kg · 1 boîte = 95 g
- pain : Pain de mie complet (500 g) · 250 kcal, 9 g prot. /100 g · 2,8 €/kg · portion ajustée · CONTIENT DU GLUTEN
- pates_sg : Pâtes sans gluten, riz et maïs (500 g) · 355 kcal, 7 g prot. /100 g · 3 €/kg · portion ajustée
- polenta : Polenta, semoule de maïs (500 g) · 360 kcal, 8 g prot. /100 g · 2,6 €/kg · portion ajustée
- galettes_riz : Galettes de riz soufflé (130 g) · 385 kcal, 8 g prot. /100 g · 9,2 €/kg · 1 galette = 8 g · portion ajustée
- avoine_sg : Flocons d'avoine certifiés sans gluten (500 g) · 370 kcal, 13 g prot. /100 g · 5 €/kg · portion ajustée

INGRÉDIENTS NOUVEAUX
Si tu as besoin d'un ingrédient absent de la liste, déclare-le dans "foods" avec un identifiant simple (lettres sans accent, chiffres, _), et ses valeurs pour 100 g : "n" (nom affiché, avec la taille du paquet entre parenthèses), "k" (kcal), "p" (protéines g), "c" (glucides g), "f" (lipides g), "fi" (fibres g, facultatif), "eur" (prix réaliste au kg en discount), "pack" (taille du paquet en g), "aisle" (exactement "Fruits et légumes", "Frais", "Surgelés" ou "Épicerie"). Ajoute "unit" et "uname" pour ce qui se compte (une boîte, un œuf, un fruit), et "scale": true seulement pour un féculent ou une matière grasse. Utilise des valeurs nutritionnelles réalistes (table Ciqual).

VÉRIFICATION AVANT DE RÉPONDRE
Calcule pour chaque journée les calories, les protéines et le coût (prix au kg × grammes / 1000). Ajuste les quantités pour être vers 1 900 à 2 100 kcal, 130 g de protéines minimum et 5,50 € maximum par jour.

FORMAT DE RÉPONSE
Réponds UNIQUEMENT avec le JSON, sans texte avant ni après et sans bloc de code, exactement de cette forme :
{
  "format": "calorys-semaine",
  "version": 1,
  "name": "Semaine 7",
  "sub": "3 à 5 mots qui résument la semaine",
  "foods": { },
  "days": {
    "A": { "short": "Mot court", "name": "Plat du déjeuner · plat du dîner", "meals": [
      { "meal": "lunch", "name": "…", "items": [["riz", 80], ["oeuf", 110]], "how": "…" },
      { "meal": "snack", "name": "Fromage blanc, avoine, banane, lait", "items": [["fblanc", 400], ["avoine", 40], ["banane", 120], ["lait", 300]], "how": "…" },
      { "meal": "dinner", "name": "…", "items": [["…", 0]], "how": "…" }
    ] },
    "B": { … },
    "C": { … }
  },
  "week": ["A", "B", "C", "A", "B", "C", "A"]
}
"short" fait 14 caractères maximum. Le "name" de la semaine : "Semaine 7" (ou le numéro que je te donne).

---
