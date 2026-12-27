# Percys 1.0.0 (Echo Matras)

Studio et gestion de chaîne YouTube, pour Windows et Android. Même code pour les deux, tout est enregistré sur l'appareil.

## Ce que fait l'appli

- **Aujourd'hui** : la prochaine action, la semaine, la progression vers la monétisation, les conseils tirés de tes chiffres.
- **Vidéos** : idées, tableau de production, calendrier, script, prompteur, préparation de la publication.
- **Shorts** : moments forts, recadrage 9:16, coupe des silences, sous-titres automatiques, texte d'accroche, musique, diagnostic du début, export MP4 (jusqu'à 3 versions).
- **Miniatures** : modèles, calques, aperçu en taille réelle, export JPG sous 2 Mo.
- **Stats, Veille, Commentaires** : vidéos au-dessus de la médiane, rétention superposée au script, chaînes suivies, réponses.

## Où sont les fichiers

| | Windows | Android |
|---|---|---|
| Shorts | `Documents\Percys\Shorts` | `Movies/Percys` |
| Miniatures | `Documents\Percys\Miniatures` | `Pictures/Percys` |
| Sauvegardes, CSV | `Documents\Percys\Sauvegardes` | `Download/Percys` |

## Piloter YouTube

L'accès se crée une fois dans Google Cloud (étapes détaillées dans Réglages). Type de client : **Application de bureau**, y compris pour Android. Les jetons sont chiffrés par Windows ou par le Keystore Android et ne sont jamais dans les sauvegardes.

YouTube garde en privé toute vidéo envoyée par un projet Google qui n'a pas passé son audit. L'envoi direct est donc désactivé par défaut : on dépose le fichier dans YouTube Studio et Percys gère la suite.

## Reconstruire

Il faut Node 22, Java 17 ou plus, Gradle 8.14 et le SDK Android 35.

```
npm install
npm test               # logique et connexion Google
npm start              # lancer sur le PC
npm run windows        # dist/ : installeur et version portable
npm run android        # android/app/build/outputs/apk/release/
```

Tests complets (ffmpeg requis) : `node test/e2e.cjs video.mp4 musique.mp3 sortie studio` puis `youtube`, et `node test/sous-titres.cjs video.mp4 base sortie`.

Sous Linux, construire pour Windows demande Wine, avec la variable `TMPDIR` retirée.

### Signature Android

`android/percys.jks` et `android/keystore.properties` ne sont **pas** dans le dépôt (il est public). Ils sont dans l'archive des sources. Garde-les : sans cette clé, impossible de publier une mise à jour qui s'installe par-dessus. À chaque version, augmenter `versionCode` et `versionName` dans `android/app/build.gradle`, et `version` dans `package.json`.

## Organisation

- `src/core.js` : calculs (testés), `src/video.js` : moteur vidéo, `src/youtube.js` : API YouTube
- `src/app.js`, `shorts.js`, `miniatures.js`, `stats.js`, `veille.js`, `reglages.js` : écrans
- `src/platform.js` : pont vers `electron/` (Windows) et `android/` (Android)

## Licences, si tu vends l'appli

Mediabunny (MPL 2.0), encodeur AAC de secours issu de FFmpeg (LGPL 2.1), Transformers.js et modèles Whisper (Apache 2.0 et MIT), Electron et ONNX Runtime (MIT), polices (OFL et Apache 2.0). Aucun composant GPL. Il faut citer ces licences dans l'appli ou sur sa page. H.264 et AAC sont couverts par des brevets : à vérifier avant une vente à grande échelle.
