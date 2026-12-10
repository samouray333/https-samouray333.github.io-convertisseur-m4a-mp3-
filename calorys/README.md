# Calorys 1.7.0 (QMTech)

Compteur de calories et coach nutritionnel, inspiré des fonctionnalités de YAZIO, écrit de zéro (aucun code, texte, image ni donnée de YAZIO). La version 1.1 fusionne Calorys avec le moteur de **Nutravyn** (QMTech) : objectif adaptatif, mode sèche pour les pesées officielles, séances de sports de combat avec RPE et gamification par ceintures.

Pas de compte, pas de serveur, pas d'abonnement. Tout fonctionne **hors ligne**, sauf deux options en ligne facultatives : l'analyse photo par Gemini et les produits Open Food Facts sortis après la date du catalogue.

## Fonctionnalités

**Journal**
- Repas (petit-déjeuner, déjeuner, dîner, collations), anneau des calories restantes, macros, « Comme hier ».
- Ajout en un geste (« + »), annulation depuis la notification, rapport du jour imprimable ou en PDF.

**Aliments**
- **894 337 produits de marque hors ligne** (Open Food Facts, export France du 28/10/2026), avec Nutri-Score, photo, portions et code-barres. Le catalogue se télécharge une seule fois (62 Mo, vérifié par SHA-256).
- Table Ciqual 2025 de l'ANSES (3 479 aliments génériques, 15 nutriments) et 336 aliments courants de Nutravyn.
- Scan de code-barres (caméra, photo ou saisie) : aliments perso, puis catalogue hors ligne, puis Open Food Facts en ligne.
- **Photo IA** : Gemini reconnaît chaque aliment de l'assiette et estime sa portion. Tu corriges avant d'ajouter. Il faut une clé gratuite Google AI Studio.
- Aliments perso, recettes perso, ajout rapide.

**Recettes**
- 72 recettes Nutravyn avec ingrédients, étapes, temps et filtres (sèche, protéinées, rapides, prise de masse…).
- Portions ajustables, ajout au journal, copie modifiable dans « Mes recettes », favoris.
- **Liste de courses** : regroupe les ingrédients, cases à cocher, partage.

**Moteur Nutravyn** (`app/js/engine.js`)
- **Objectif adaptatif** : la dépense réelle est mesurée sur 28 jours (calories moyennes + variation du poids lissé × 7 700 / jours). L'objectif se recale tout seul, même si le journal n'est pas parfait. Tant qu'il n'y a pas assez de données, l'estimation reste théorique (Mifflin-St Jeor).
- **Courbe de poids lissée** (moyenne mobile exponentielle) pour gommer les variations d'eau. Tour de taille facultatif.
- **Mode « Faire le poids »** : date de pesée officielle et poids de catégorie. Déficit plafonné à 25 %, plancher au métabolisme de base, protéines au moins 1,8 g/kg, alerte si la catégorie n'est pas atteignable proprement. Aucune coupe hydrique n'est planifiée.
- **Presets de macros** : équilibré, sèche, prise de masse, low-carb, cétogène, ou répartition perso.
- **Séances** : sparring, technique/pao, grappling, sac/shadow, renforcement, cardio, vélo, mobilité, avec intensité perçue (RPE) et estimation de la sudation. Il y a aussi 40 activités du quotidien, dont la marche sur tapis à 4, 5 et 5,5 km/h et la course sur tapis à 8 km/h. Pour la marche et la course, les pas sont estimés (distance / foulée déduite de la taille) et comptés dans l'objectif de pas.
- Calories des séances rendues à **50 %** par défaut (réglable).
- **Eau automatique** : repères EFSA en boisson (environ 2 L pour un homme, 1,6 L pour une femme, ajustés au poids), plus la sueur estimée des séances du jour.
- **Gamification** : ceintures de blanche à 2e dan, XP, séries, défis de la semaine, 9 badges. Seuls les comportements sont récompensés, jamais un déficit plus creux. Désactivable.

> **Clé de signature remplacée le 10 décembre 2026** : la clé d'origine a été perdue. Depuis la 1.8.0, l'APK est signée avec une nouvelle clé (empreinte SHA-256 `F8:0F:A8:5F:…:44:ED:97`, copie privée dans le Google Drive du propriétaire). Une APK 1.7.0 ou plus ancienne ne peut pas être mise à jour par-dessus : sauvegarder ses données, désinstaller, installer la 1.8.0, restaurer. L'AAB et la version Windows de `release/` sont encore en 1.7.0.

**Nouveau en 1.9.0 : 27 semaines petit budget intégrées**
- Les semaines 4 à 27 sont dans l'appli, plus besoin de les importer : hiver, Tex-Mex, Méditerranée, Asie, batch cooking, poisson, Italie, végétarien, Maghreb, bistrot, fêtes, Inde, puis 9 semaines à thème inspirées de séries. Toutes compatibles avec le bouton « Sans gluten » (aucun boulgour, nouilles de blé, vermicelles ni chapelure ; pâtes, semoule, pain et avoine remplacés).
- Environ 2 000 kcal et 124 à 140 g de protéines par jour en moyenne ; environ 35 à 42 € de nourriture par semaine en sans gluten (semaine poisson environ 43 €).
- Une semaine importée identique à une semaine intégrée n'est plus affichée en double.

**Coller une semaine (1.8.5)**
- « + Ajouter » ouvre « Ajouter une semaine » : on colle directement la réponse de l'IA (plus besoin de créer un fichier sur le téléphone), ou on choisit un fichier. Le texte autour du JSON, les balises de code, les nombres entre guillemets et les ingrédients sous forme d'objets sont acceptés ; en cas d'erreur, la liste des problèmes reste affichée pour la recopier à l'IA.

**Éditeur de liste de courses et PDF (1.8.4)**
- Pour chaque semaine (y compris importée, et en mode sans gluten) : cocher ce qu'on a déjà, changer le nombre de paquets, corriger le prix d'un paquet, ajouter ses propres articles (épices, entretien…) avec quantité, prix et rayon. Les produits qui durent (huile, riz, pâtes, lentilles, flocons…) sont rangés à part. Total à payer et barre de budget (40 €) en direct ; modifications gardées par semaine et synchronisées.
- Bouton PDF : liste imprimable par rayon avec cases à cocher, prix et totaux (Android : enregistrer en PDF via l'impression ; Windows et navigateur : impression ou PDF). « Dans l'appli » verse la liste dans la liste de courses de Calorys.

**Mode sans gluten (1.8.3)**
- Bouton « Sans gluten » dans Ma semaine petit budget : dans toutes les semaines (fichiers importés compris), pâtes, semoule, pain et flocons d'avoine sont remplacés par pâtes sans gluten, polenta, galettes de riz et avoine certifiée, à calories égales ; recettes, totaux et liste de courses suivent. Environ 36 à 40 € par semaine.
- Le coach IA est prévenu du régime sans gluten ; le prompt de `semaines/PROMPT.md` a une ligne « Régime ».

**Ajouter des semaines par fichier (1.8.2)**
- Bouton « + Ajouter » dans Ma semaine petit budget : importe un fichier `calorys-semaine` (.json). Les semaines importées s'affichent après les semaines 1 à 3, restent après redémarrage, passent par la synchronisation et se retirent en un geste.
- Fichiers prêts dans `semaines/` : semaines 4, 5 et 6 (format décrit dans `semaines/LISEZMOI.md`). Un fichier invalide est refusé avec la raison.

**Trois semaines petit budget (1.8.1)**
- Semaine 1 (lentilles, bœuf, thon), semaine 2 (poulet, pois chiches, poisson), semaine 3 (haricots rouges, œufs, poulet) : 9 journées types en tout, environ 2 000 kcal et 136 à 143 g de protéines par jour, 35 à 37 € de nourriture par semaine. Choix de la semaine en haut de l'écran, mémorisé.
- Page autonome : `site/mes-semaines-petit-budget.html`.

**Semaine petit budget (1.8.0)**
- **Ma semaine petit budget** (journal vide, onglet Recettes, Profil) : 3 journées types (chili lentilles-bœuf, pâtes au thon, dhal de lentilles) sur 7 jours, compatibles 16:8, environ 135 à 145 g de protéines par jour. Les portions de féculents et d'huile s'ajustent toutes seules à l'objectif calorique, les protéines restent fixes.
- Chaque repas a sa recette en deux lignes et un bouton pour l'ajouter au journal ; « Ajouter toute la journée » remplit la journée d'un coup.
- **Liste de courses** de la semaine par rayon, avec paquets à acheter et prix estimés (hard discount) : environ 35 € consommés par semaine, 48 € au premier passage (réserves pour 3 à 4 semaines), moins de 40 € par semaine en moyenne sur un mois. Elle se verse dans la liste de courses de l'appli.
- Version à lire sans l'appli : `site/mes-semaines-petit-budget.html`.

**Widget, bilan de la semaine, coach, et audit de sécurité (1.7.0)**
- **Widget Android** : calories restantes, eau avec un bouton « + 1 verre » (sans ouvrir l'appli) et chrono du jeûne en cours.
- **« Que manger avec ce qu'il me reste ? »** (carte du jour) : portions de tes favoris, aliments récents et recettes qui tiennent dans les calories restantes et complètent les protéines.
- **Bilan de la semaine** (Analyse, bannière du journal, notification du dimanche à 18 h) : poids moyen contre la semaine d'avant, calories, protéines, jours notés, composition, eau, activité, jeûnes, et des conseils.
- **Rapport du mois** imprimable en PDF, **coach IA** (Gemini, après accord explicite), **étiquette nutritionnelle lue par IA** pour créer un aliment.
- **Pas automatiques** via Health Connect (Android 14+), **mensurations** avec courbes, **carnet de musculation** avec force estimée et alerte si elle baisse pendant une perte de poids.
- **Audit** : politique de sécurité du contenu (CSP) et échappement des textes importés, clé Gemini envoyée en en-tête et retirée des sauvegardes, alerte si le stockage du navigateur est plein, copie `data.json.bak` sous Windows, pesées mal formées ignorées à l'import.

**Toutes les courbes de composition (1.6.5)**
- Analyse > Composition corporelle : une pastille par mesure (poids, masse grasse, graisse en kg, masse maigre, muscle, eau, graisse viscérale, métabolisme, os, âge métabolique), chacune avec sa couleur, sa courbe, sa valeur, son écart (vert si c'est dans le bon sens) et son minimum et maximum sur la période.
- Les pastilles Masse grasse, Muscle et Tendance de la carte Poids du journal ouvrent directement la bonne courbe.

**Carte Poids redessinée (1.6.4)**
- Gros chiffre, écart avec la pesée précédente en pastille colorée (vert si ça va dans le sens de l'objectif), mini-courbe des 14 dernières pesées avec la tendance en pointillés, barre de progression vers le poids visé, pastilles tendance, masse grasse, muscle, IMC et balance d'origine.

**Écart de poids clair (1.6.3)**
- Journal et Analyse affichent l'écart réel avec la pesée précédente (par exemple −1,2 kg) à côté de la tendance lissée (qui ne retient qu'un quart de chaque pesée et sert au calcul de l'objectif), avec une explication.
- Le message après une pesée donne l'écart avec la précédente.

**Lecture des rapports plus fiable (1.6.2)**
- Gemini : si un modèle est absent, saturé ou en quota dépassé, Calorys essaie le suivant (3.5 Flash-Lite, 3.1 Flash-Lite, Flash-Lite latest, 2.5 Flash-Lite) ; délai maximum de 90 s ; réponse en plusieurs morceaux acceptée.
- En cas d'échec, l'erreur reste affichée avec « Réessayer » et « Saisir à la main » (au lieu d'un message qui disparaît).
- Partage Android : fichiers sans type (application/octet-stream) ou envoyés à plusieurs acceptés, PDF reconnu par son contenu, vrai nom du fichier, et un ancien partage n'est plus relu à la réouverture.

**Calculs sur la masse maigre (1.6.1)**
- **Métabolisme sur la masse maigre** (Katch-McArdle, 370 + 21,6 × masse maigre) dès qu'une masse grasse de moins de 60 jours est connue (balance, rapport ou saisie). Plus juste pour les personnes musclées ou en surpoids. Désactivable dans Objectifs.
- **Protéines sur la masse maigre** : au moins 2,2 g par kg de masse maigre en perte ou en sèche, 1,8 g sinon (au lieu d'un plancher calculé sur le poids total).
- **Alerte perte de muscle** : si la masse maigre baisse d'au moins 1 kg sur 3 semaines ou plus et représente plus de 40 % de la perte de poids, un conseil s'affiche (Journal et Analyse).

**Balance connectée (1.6.0)**
- **Health Connect** (Android 14 et plus, Profil > Balance connectée) : Calorys lit le poids et la masse grasse que l'appli de ta balance (Fitdays, Renpho, Withings, Zepp Life, Huawei Santé, Fitbit, Samsung Health…) écrit dans Health Connect. Synchro automatique à chaque ouverture, tout l'historique à la première connexion.
- **Import CSV** (Android et Windows) : exports Fitdays, Renpho, Withings, Garmin, Excel… Date, poids (kg ou lb) et masse grasse (%) sont reconnus automatiquement.
- **Rapport de balance lu par IA** (PDF ou capture, avec ta clé Gemini) : pour les applis qui ne partagent rien, comme Fit Profile. Sur Android, « Partager » le rapport vers Calorys suffit. Tu vérifies les valeurs avant d'enregistrer.
- **Composition corporelle** : masse grasse, muscle squelettique, eau, graisse viscérale, métabolisme de base, masse osseuse, âge métabolique (aussi en saisie manuelle dans « Nouvelle pesée ») ; carte dédiée dans Analyse avec masse grasse et masse maigre en kg et leur évolution.
- Une pesée par jour (la première du matin, ou la dernière au choix). Une pesée saisie à la main n'est jamais remplacée. La masse grasse et l'appli d'origine s'affichent dans l'historique des pesées.

**Prête pour le Play Store (1.5.1)**
- **Version Play Store** (`release/Calorys-1.7.0.aab`, Android App Bundle) : cible Android 16 (API 36), bouton retour compatible avec le retour prédictif, droits conformes aux règles Google (alarmes exactes activées par l'utilisateur, réglages batterie ouverts sans demande directe). Guide pas à pas, textes de la fiche, réponses aux questionnaires et visuels dans `play-store/` (voir `play-store/GUIDE-PLAY-STORE.md`).
- **Politique de confidentialité** : bouton dans À propos, copie dans `site/confidentialite.html`.
- **Sauvegarde Google réparée** : le catalogue (140 Mo) est exclu de la sauvegarde Android ; avant, il dépassait la limite de 25 Mo et rien n'était sauvegardé.

**Rappels vocaux (1.5.0)**
- **Lire les rappels à voix haute** (Profil > Rappels) : en plus de la notification, Calorys dit le rappel en français (« Hydratation : 300 millilitres », « Un grand verre d'eau avant le déjeuner »…). Au choix : le titre seulement ou le titre et les détails, avec un bouton « Écouter un exemple ».
- Android : voix de synthèse du téléphone, même appli fermée, au volume des notifications. Rien n'est dit en silencieux, en vibreur, en « Ne pas déranger » ni pendant un appel.
- Windows : voix française de Windows (Hortense, Julie ou Paul), même appli fermée. Navigateur : tant que Calorys est ouvert.

**Rappels fiables (1.4.3)**
- **Android, rappels à l'heure exacte** : avant, ils étaient programmés en alarmes « inexactes », qu'Android peut décaler d'une heure ou plus quand le téléphone dort. Ils utilisent maintenant des alarmes exactes, autorisées même en veille.
- **Rappels de la même minute regroupés** : une seule notification au lieu de trois (par exemple à 12 h en 16:8 : fenêtre ouverte, eau et verre avant le déjeuner). En veille, Android n'en laissait passer qu'une.
- **Diagnostic dans Profil > Rappels** : liste des prochains rappels, bouton « Envoyer une notification de test » et, sur Android, des alertes quand quelque chose bloque, avec le bouton qui ouvre le bon réglage (notifications bloquées, alarmes exactes, économie de batterie).

**Rappels d'eau à tes horaires (1.4.2)**
- **Eau réglable** (Profil > Rappels) : « Régulièrement » (toutes les 1 h à 4 h entre deux heures, par défaut toutes les 2 h de 8 h à 20 h) ou « Mes heures » (liste libre). La quantité de chaque rappel est l'objectif du jour divisé par le nombre de rappels, et les mêmes créneaux s'affichent dans la carte Eau. Avec un programme, une case permet d'utiliser ces horaires à la place de son planning d'eau.
- **Un grand verre avant chaque repas** : rappel 30 min avant chaque repas prévu. Avec un jeûne, seulement pour les repas de la fenêtre (par exemple 12 h et 18 h 30 en 16:8).

**Nouveau en 1.4 : programmes**
- **Programmes importables** (Profil > Programmes) : un fichier `.json` règle l'appli. Il fixe la fenêtre de jeûne avec un minuteur lancé et arrêté automatiquement, les repas supprimés (par exemple pas de petit-déjeuner), la répartition des calories, l'objectif, les macros et les jours spéciaux (5:2). Il programme aussi l'eau (heure et quantité, créneaux à cocher dans le journal) et les notifications (avec jours de la semaine), et fournit des règles et un conseil du jour.
- Carte du programme dans le journal : jour X/Y, fenêtre de repas ouverte ou fermée avec compte à rebours, conseil du jour. Un avertissement s'affiche si on note un aliment pendant le jeûne.
- 5 programmes fournis : Jeûne 16:8 sans petit-déjeuner, Rééquilibrage 3 repas, Jeûne 18:6, Jeûne 5:2, Sèche sports de combat. On peut importer ses propres fichiers, les partager, exporter un modèle à remplir (format détaillé dans `programmes/LISEZMOI.md`).
- Arrêter un programme rétablit les réglages d'avant.

**Nouveau en 1.3**
- **Apparence** (Profil > Apparence) : 10 couleurs (Émeraude, Océan, Lagon, Lavande, Framboise, Corail, Ambre, Combat, Graphite et « Ma ceinture », qui prend la couleur de ta ceinture et change à chaque grade). S'y ajoutent le mode **Couleurs vives** (dégradés, fonds teintés, activé par défaut) et le thème clair, sombre ou automatique.

**Nouveau en 1.2**
- **Synchronisation téléphone ↔ PC** (ou entre deux téléphones), sans compte ni serveur. Le téléphone affiche une adresse et un code sur le Wi-Fi local, l'autre appareil s'y connecte. Chaque élément (aliment noté, séance, pesée, recette, liste de courses, profil…) est daté automatiquement, et la fusion garde la version la plus récente de chacun. Les suppressions sont propagées, et les données voyagent chiffrées (AES-256-GCM, clé dérivée du code). Un nouvel appareil peut tout récupérer dès l'accueil (« Déjà utilisateur ? »).
- **Photos des produits** : miniature dans la recherche et le journal, grande photo sur la fiche (95 % des 894 337 produits). Elles sont chargées depuis Open Food Facts quand il y a du réseau, et masquées sinon.
- **Rappels Windows même appli fermée** : via le Planificateur de tâches, sans droits administrateur, en notifications Windows au nom de Calorys avec un bouton « Ouvrir Calorys ».
- **Signature de l'exe prête** : `windows/sign.sh` signe l'exe, l'installeur et le désinstalleur dès qu'un certificat est fourni (voir plus bas).

**Le reste**
- Jeûne intermittent (12:12 à 23:1), minuteur, étapes, historique.
- Analyse sur 7, 30 ou 90 jours : calories, macros, fibres, sucres, AG saturés, sel, dépense réelle, poids.
- **Rappels** : repas, eau, pesée, fin du jeûne. Notifications Android et Windows, même appli fermée.
- Export CSV, sauvegarde et restauration JSON, thème clair, sombre ou automatique.

## Téléchargements (`release/`)

| Fichier | Plateforme | Taille |
|---|---|---|
| `Calorys-1.7.0.apk` | Android 8.0 et plus (cible Android 16), installation directe | 1,4 Mo |
| `Calorys-1.7.0.aab` | Version Play Store (à importer dans la Play Console) | 1,2 Mo |
| `Calorys-Setup-1.7.0.exe` | Windows 10/11, installeur | 1,8 Mo |
| `Calorys-Portable-1.7.0.zip` | Windows 10/11, sans installation | 2,0 Mo |

Le catalogue de produits n'est pas dans ces fichiers : il se télécharge depuis l'appli (Profil > Catalogue produits hors ligne, ou depuis la recherche). Il est publié dans `catalog/` de ce dépôt.

**Android** : ouvre l'APK sur le téléphone. La 1.3 s'installe par-dessus les versions précédentes sans perte de données (même clé de signature, versionCode 19). Si le catalogue de la 1.1 est installé, l'appli propose « Mettre à jour » pour récupérer les photos.

**Synchroniser** : sur le téléphone, Profil > Synchroniser mes appareils > « Ce téléphone sert d'hôte ». Sur le PC, même menu : saisis l'adresse et le code affichés, puis Synchroniser. Les deux appareils doivent être sur le même Wi-Fi.

**Windows** : installation sans droits administrateur dans `%LOCALAPPDATA%\Programs\Calorys`, raccourcis menu Démarrer et bureau, désinstallation via « Applications et fonctionnalités ». L'exe n'est pas encore signé avec un certificat de code : SmartScreen peut afficher un avertissement (« Informations complémentaires » puis « Exécuter quand même »). Voir « Signature de l'exe Windows » plus bas. Calorys utilise Microsoft Edge WebView2, inclus dans Windows 11 et Windows 10 à jour.

## Où sont enregistrées les données

| Plateforme | Journal | Catalogue | Exports |
|---|---|---|---|
| Android | stockage interne (WebView + `calorys-data.json`) | stockage interne (`catalog.db`, 139 Mo) | `Documents/Calorys/`, bouton Partager |
| Windows | `%APPDATA%\Calorys\data.json` | `%APPDATA%\Calorys\catalog.db.gz` (62 Mo) | « Enregistrer sous », par défaut `Documents\Calorys` |
| Web | stockage du navigateur | IndexedDB (si l'espace le permet) | Téléchargements |

## Structure du projet

```
calorys/
├── app/                    Appli (HTML/CSS/JS, commune aux 3 plateformes)
│   ├── js/app.js           Interface et écrans
│   ├── js/engine.js        Moteur Nutravyn (objectifs, adaptatif, sèche, séances, gamification)
│   ├── js/nutrition.js     Ciqual, recherche, portions, Open Food Facts en ligne
│   ├── js/catalog.js       Catalogue hors ligne (SQLite natif Android, sql.js ailleurs)
│   ├── js/program.js       Programmes (validation, fenêtre de repas, notifications)
│   ├── js/sync.js          Synchronisation (horodatage, fusion, chiffrement, transport Wi-Fi)
│   ├── js/winrem.js        Rappels Windows (Planificateur de tâches + notifications)
│   ├── js/platform.js      Stockage et fichiers selon la plateforme
│   ├── js/charts.js        Graphiques SVG
│   ├── data/foods.js       Table Ciqual générée
│   └── data/nutravyn.js    Aliments courants et recettes Nutravyn
├── catalog/                Catalogue Open Food Facts (morceaux gzip + manifeste SHA-256)
├── programmes/             Programmes fournis (.json) et description du format
├── android/                Coquille Android native (WebView, SQLite, rappels, impression, serveur de synchro)
├── windows/                Neutralino + installeur NSIS
├── tools/                  Scripts de génération des données et des icônes
└── release/                Fichiers prêts à installer
```

## Reconstruire

Données :

```bash
python3 tools/build_foods.py              # Ciqual -> app/data/foods.js
python3 tools/build_nutravyn.py           # Nutravyn -> app/data/nutravyn.js
node tools/make_icons.js                  # icônes (Playwright + Chromium)

# Catalogue Open Food Facts (environ 2 min, export public sur S3)
curl -s https://openfoodfacts-ds.s3.eu-west-3.amazonaws.com/fr.openfoodfacts.org.products.csv.zst \
  | zstd -dc | python3 tools/filter_off.py | gzip > off-fr.tsv.gz
python3 tools/build_catalog.py off-fr.tsv.gz catalog/ AAAA-MM-JJ
# puis régénérer app/js/catalog-manifest.js depuis catalog/catalog.json
```

APK Android :

```bash
cd android
ANDROID_JAR=/chemin/android-35/android.jar \
KEYSTORE=/chemin/calorys-release.jks KS_PASS='mot de passe' ./build.sh
```

Si ton `aapt2` refuse l'android.jar récent, ajoute `ANDROID_RES_JAR=/chemin/android-33/android.jar`. Avec le SDK officiel, ajoute `D8=/chemin/build-tools/35.0.0/d8`.

Version Play Store (Android App Bundle, dans `android/build-play/`) : mêmes variables, plus `FLAVOR=play` et `BUNDLETOOL=/chemin/bundletool-all.jar` (https://github.com/google/bundletool/releases). Elle retire `USE_EXACT_ALARM` et `REQUEST_IGNORE_BATTERY_OPTIMIZATIONS` du manifeste (lignes marquées `<!--apk-->`).

Windows (Linux ou WSL : neu, makensis, zip, et wine + rcedit pour l'icône) :

```bash
cd windows
NEU_ZIP=neutralinojs-v6.9.0.zip RCEDIT=rcedit-x64.exe ./build.sh
```

## Signature de l'exe Windows (SmartScreen)

Sans signature de code, Windows SmartScreen affiche « Windows a protégé votre ordinateur » au premier lancement. La chaîne de signature est prête et testée (exe, désinstalleur et installeur signés en SHA-256, avec horodatage) :

```bash
cd windows
NEU_ZIP=… RCEDIT=… SIGN_PFX=certificat.pfx SIGN_PASS='mot de passe' ./build.sh
```

Il faut un certificat de signature de code reconnu par Windows, qui ne peut pas se générer soi-même :
- **Azure Trusted Signing** (Microsoft), la solution la moins chère pour un particulier ou une micro-entreprise : abonnement mensuel modeste, vérification d'identité. Il se pilote avec leur outil plutôt qu'un fichier .pfx.
- **Certificat OV** d'une autorité (Certum, Sectigo…) : quelques dizaines à quelques centaines d'euros par an. La réputation SmartScreen se construit au fil des téléchargements.
- **Microsoft Store** : l'appli est signée par Microsoft et SmartScreen ne s'affiche plus.

## Signature Android et mises à jour

APK signée avec `calorys-release.jks` (alias `calorys`). **La clé et son mot de passe ne sont pas dans ce dépôt public** : ils sont fournis à part (`CLE-SIGNATURE.txt`). Toutes les mises à jour doivent être signées avec cette clé.

Empreinte SHA-256 du certificat : `B4:5A:96:6C:49:59:27:2D:55:EC:AB:BC:CB:7F:29:07:99:54:95:22:E9:C2:29:4F:5E:AE:40:DC:D5:27:1B:E3`

Pour une nouvelle version, incrémente `versionCode` et `versionName` (`android/AndroidManifest.xml`), `version` (`windows/neutralino.config.json`), `APP_VERSION` (`app/js/app.js`) et le cache de `app/sw.js`.

## Sources, licences et publication

- **Table Ciqual 2025**, ANSES : Licence Ouverte / Open Licence Etalab 2.0 (réutilisation commerciale autorisée, source citée dans l'appli).
- **Open Food Facts** : base sous licence ODbL. Le catalogue dérivé de `catalog/` est redistribué sous la même licence, et la mention est affichée.
- **Nutravyn** (QMTech) : moteur, aliments courants et recettes, repris de ton propre projet.
- **ZXing** : Apache 2.0. **sql.js** : MIT. **Neutralinojs** : MIT. Aucun composant GPL.
- **Gemini** (facultatif) : sur le palier gratuit, Google peut utiliser les photos envoyées pour améliorer ses modèles. C'est indiqué dans l'appli.
- Pour le Play Store (marque QMTech) : compte développeur, politique de confidentialité, bundle AAB signé. Ne cite pas YAZIO dans la fiche.

Calorys ne remplace pas l'avis d'un médecin ou d'un diététicien.
