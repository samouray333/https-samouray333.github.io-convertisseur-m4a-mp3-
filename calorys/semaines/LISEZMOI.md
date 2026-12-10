# Semaines petit budget à importer dans Calorys

Dans Calorys : **Ma semaine petit budget** (journal vide, onglet Recettes ou Profil) > **+ Ajouter** > choisir le fichier `.json`.
La semaine apparaît à côté des semaines 1 à 3 ; elle reste après un redémarrage et passe d'un appareil à l'autre avec la synchronisation.
Pour la retirer : la sélectionner, puis « Retirer cette semaine » (ce qui est déjà noté dans le journal reste).

| Fichier | Plats |
|---|---|
| `Calorys-semaine-4.json` | Riz cantonais, hachis parmentier, poulet basquaise, tortilla, carbonara légère, colin-semoule |
| `Calorys-semaine-5.json` | Maquereau-riz, omelette au chou-fleur, tofu sauté, steak-semoule, galettes de lentilles, poulet-patates |
| `Calorys-semaine-6.json` | Soupe de pois cassés, gratin pâtes-thon, chili con carne, curry poulet-pois chiches, œufs aux épinards |

Chaque semaine : environ 35 à 37 € de nourriture, 120 à 155 g de protéines par jour. Les portions de féculents et d'huile
s'ajustent à l'objectif calorique dans l'appli ; prix estimés en hard discount, à vérifier en magasin.

## Format (pour en écrire d'autres)

```json
{
  "format": "calorys-semaine", "version": 1,
  "name": "Semaine 7", "sub": "Ce qu'il y a dedans",
  "foods": {
    "tofu": { "n": "Tofu nature (400 g)", "k": 130, "p": 13, "c": 2, "f": 8, "eur": 6.5, "pack": 400, "aisle": "Frais" }
  },
  "days": {
    "A": { "short": "Tofu", "name": "Tofu sauté · omelette", "meals": [
      { "meal": "lunch", "name": "Tofu sauté, riz", "items": [["tofu", 200], ["riz", 80], ["huile", 10]], "how": "Recette en une ou deux phrases." }
    ] }
  },
  "week": ["A", "A", "A", "A", "A", "A", "A"]
}
```

- `meal` : `breakfast`, `lunch`, `snack` ou `dinner`. `items` : `[ingrédient, grammes]` (le lait en ml).
- Ingrédients déjà connus de Calorys (inutile de les redéfinir) : riz, pates, semoule, avoine, lentilles, tomate, thon, huile, steak, hv, fblanc, lait, oeuf, pdt, banane, carotte, oignon, clem, cuisse, colin, ppois, poelee, epinards, poischiches, hrouges, sardines, pain.
- Ingrédient nouveau dans `foods` : valeurs pour 100 g (`k` kcal, `p` protéines, `c` glucides, `f` lipides, `fi` fibres facultatif), `eur` prix au kg, `pack` taille du paquet en g,
  `aisle` rayon (`Fruits et légumes`, `Frais`, `Surgelés`, `Épicerie`), et au choix `unit` + `uname` (poids d'une pièce et son nom), `scale: true` si sa portion doit s'ajuster aux calories (féculents, huile).
- `week` : le type de journée de chaque jour, du lundi au dimanche.
