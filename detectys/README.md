# Detectys 1.1.0 (Windows)

Analyse un titre et montre **où** se trouvent les traces laissées par un outil de musique IA : fréquences, moments, voie centre ou côtés. Tout se passe sur le PC, l'appli bloque toute connexion sortante.

## Ce qu'elle cherche
- **Signatures d'outils** : pics fins et réguliers laissés par le générateur. Suno (un tous les 200 Hz) et Udio (un tous les 93,75 Hz) sont intégrés. Flow Music, Treblo et tout autre outil s'apprennent avec 5 titres bruts ou plus.
- **Motif inconnu** : pics posés sur une grille parfaitement régulière, signe d'une machine, même si l'outil n'a pas été appris.
- **AudioSeal** : vrai filigrane public (Meta), avec son détecteur officiel.
- **Fichier** : étiquettes, mentions d'outils IA, déclaration C2PA (présence, sans vérifier la signature).

Une signature est l'empreinte du générateur, pas la preuve d'un filigrane officiel. SynthID et les filigranes internes de Suno et Treblo n'ont pas de détecteur public.

## Fichiers enregistrés
Rapports PDF et CSV : `Documents\Detectys`. Signatures apprises et historique : `%APPDATA%\Detectys\etat.json`.

## Code
- `src/core.js` : moteur (FFT, relief, signatures, seuils, vitesse). `src/moteur.worker.js` : exécution en arrière-plan et AudioSeal. `src/infos.js` : étiquettes. `src/app.js`, `style.css` : interface.
- `electron/` : fenêtre et fichiers. `donnees/` : références (statistiques de 280 morceaux humains, aucun son), signatures, modèle AudioSeal.
- `tools/relever.mjs` puis `tools/references.mjs` : refabriquer et mesurer les références.

```
npm install
npm test
npm start
npm run windows     # dist/ ; sous Linux il faut Wine, variable TMPDIR retirée
node test/e2e.cjs <dossier de sons> <fichier AudioSeal.wav> <sortie> <motif-inconnu.wav>
```

## Licences
AudioSeal et ONNX Runtime (MIT), Electron (MIT), polices (OFL). Les références sont des statistiques tirées de collections publiques de recherche (Hugging Face : wavelets/suno-human-2, SleepyJesse/ai_music_tiny) dont la licence n'est pas précisée : à refaire avec tes propres titres avant une vente.
