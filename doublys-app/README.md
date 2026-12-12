# 🎬 Doublys — Echo Matras

**Vos vidéos en version française (anglais, japonais, espagnol, allemand…), créées sur votre ordinateur.**
Glissez une vidéo, cliquez sur **« Créer la VF automatiquement »** : Doublys isole les voix, écrit ce qui est dit,
reconnaît qui parle, traduit, donne à chaque personne une voix française proche de la sienne et la cale sur le temps
d'origine. La musique et les bruits sont gardés, la vidéo n'est pas réencodée.

Application Windows (installateur `.exe` ou version portable), 100 % locale par défaut, sans carte graphique.
Construite sur le moteur d'AudioLivre Studio (même dépôt, dossier `audiolivre-studio/`).

---

## ✨ Ce que fait Doublys

| Étape | Outil | Détail |
|---|---|---|
| 1. Extraction | FFmpeg | `original.wav` (44,1 kHz stéréo) et `original16.wav` (16 kHz mono) |
| 1 bis. Sous-titres existants | FFmpeg, RapidOCR | piste de la vidéo (SRT, ASS/SSA, mov_text, WebVTT), fichier à côté (`.srt`, `.ass`, `.vtt`, avec ou sans suffixe de langue) ou **sous-titres incrustés dans l'image lus par OCR** : leur texte devient celui des répliques (français d'abord : pas de traduction) |
| 2. Séparation | Demucs htdemucs | par blocs de 30 s avec 2 s de contexte (mémoire stable) → `voix.wav` + `fond.wav` (fond = mélange − voix). Option sans séparation : VO baissée de 18 dB sous la VF |
| 3. Transcription | faster-whisper | **langue parlée détectée** sur 5 extraits ; parole repérée (Silero, seuil bas, son d'origine + voix isolée) pour le recalage et la couverture ; sans sous-titres, modèle *small* par défaut (*medium*, *large-v3-turbo* en option), position de chaque mot, passages écartés listés |
| 4. Répliques | — | avec sous-titres : une réplique par sous-titre, recalée sur la parole (décalage global automatique, début et fin resserrés, jamais coupée), répliques à deux voix « - … - … » séparées, génériques chantés laissés en VO ; sinon coupure aux fins de phrase, aux silences > 0,7 s, 12 s au plus |
| 5. Personnes | speechbrain ECAPA | empreinte vocale par réplique, regroupement hiérarchique (cosinus, seuil réglable, nombre maximal optionnel), petits groupes fusionnés, P1…Pn par ordre d'apparition |
| 6. Traduction | Opus-MT / DeepSeek | `opus-mt-tc-big-en-fr` (défaut) ou `opus-mt-en-fr` (rapide), hors ligne ; ou DeepSeek en ligne, par lots, avec le contexte et un nombre de caractères par réplique (≈ 14,5 car./s) |
| 7. Voix | voir ci-dessous | extrait de référence de 12 à 25 s pris dans les répliques de chaque personne (voix isolée), genre estimé par la hauteur |
| 8. Calage | FFmpeg atempo | créneau = début de la réplique → début de la suivante − 0,1 s (au plus 1 s après la fin d'origine). Trop long : accélération jusqu'à ×1,12 ; au-delà, nouvelle synthèse plus rapide (×1,30 au plus, réglable) puis accélération du reste ; sinon alerte « raccourcis le texte » et bouton **Raccourcir** (DeepSeek). Niveau aligné sur la voix d'origine |
| 9. Mixage | — | par blocs : fond + VF compressée légèrement ; **voix d'origine remise là où il n'y a pas de VF** (jamais de trou), atténuée sous la VF |
| 10. Export | FFmpeg | MP4 ou MKV, vidéo copiée sans réencodage, piste VF AAC 192 kb/s normalisée à −16 LUFS, VO en option, sous-titres FR/EN intégrés (mov_text ou srt) et fichiers `.srt`, incrustation en option (libx264, sinon libopenh264, sinon Media Foundation), piste VF seule en WAV/MP3, aperçu rapide sans normalisation |

### Aucune réplique oubliée (1.2)

- **Couverture** : la parole détectée est comparée aux répliques ; tout passage parlé de plus de 0,4 s sans
  réplique est listé « Parole sans VF » (page **Contrôle**) : écouter, voir l'image, étendre la réplique voisine,
  saisir le texte, transcrire, garder la VO ou ne pas doubler. Indicateur sur la page Doublage :
  « 312 répliques, 100 % de la parole couverte ».
- Une réplique trop longue est accélérée puis **déborde** sur le silence (ou chevauche un peu la suivante, baissée de
  6 dB) : jamais supprimée. Une voix qui échoue est **retentée** (3 essais, puis voix de secours) et signalée en
  rouge si elle échoue encore ; la voix d'origine reste alors audible.
- Cris et répliques courtes doublés comme les autres (option « Garder les cris d'origine »).
- Tout ce qui est écarté (panneaux, génériques, lecture illisible, passage douteux pour Whisper) est listé avec la
  raison.

### Sous-titres incrustés (OCR)

Cas typique : épisode japonais avec des sous-titres anglais gravés dans l'image. Doublys trouve la bande des
sous-titres (réglable à la souris : bouton **Zone…**), lit la vidéo une seule fois en ne gardant que cette bande
(mémoire stable), repère chaque changement de sous-titre (début et fin à ± 0,08 s) et lit les lignes avec RapidOCR
(modèles PP-OCRv4, Apache 2.0, environ 25 ms par ligne sur le processeur). Les confusions de lecture classiques
(l/I/1, 0/O, apostrophes) et les noms du glossaire sont corrigés ; une lecture douteuse est signalée. Le résultat
est aussi enregistré en `<vidéo> (EN, OCR).srt`, réutilisé si vous rouvrez la vidéo. À l'export, les sous-titres
d'origine peuvent être **floutés** (ou couverts d'un bandeau) pendant qu'ils sont affichés, et les sous-titres
français incrustés à la place (vidéo réencodée avec Media Foundation ou OpenH264).

### Nouveautés 1.3.1 (testé sur un vrai épisode de sentai)

- **Chansons gardées en VO** : génériques et chansons entendues dans l'épisode repérés au chant (notes tenues dans la
  voix isolée) ; ils ne sont pas doublés et ne créent pas de personne. Réglage « Laisser les chansons en VO ».
- Une personne sans parole nette n'arrête plus l'étape Voix : voix de base utilisée, signalée dans le journal.
- Crédits de l'équipe de sous-titrage incrustés (« Translator: …, QC: … ») écartés.
- Chemins de projet toujours absolus (moteurs lancés dans un autre dossier courant).

### Nouveautés 1.3

- **Noms japonais bien prononcés** : « Proposer les noms propres » (Paramètres) ajoute aussi une prononciation
  française aux noms en romaji, pour que la voix ne dise pas « Jéki » mais « Guéki » (Geki → Guéki, Dan → Dane,
  Goushi → Gôchi, Daizyujin → Daïdjoudjine). Modifiable ; seules les répliques qui contiennent le nom sont refaites,
  sans retraduire.
- **Voix très proches** : la page Personnes signale deux personnes qui ont presque la même voix (la même personne
  séparée en deux par un cri ou une émotion) : écouter les deux extraits, puis « Fusionner » ou « Deux personnes ».
- **Moteurs à versions figées** : chaque moteur s'installe avec les versions de bibliothèques testées sous Windows
  (`doublys/core/engines/locks.py`) ; une mise à jour publiée ailleurs ne peut plus casser une installation.
- Fin de l'audit : moteurs chargés hors ligne une fois leurs modèles téléchargés, « Libérer l'espace » après
  l'export, modèles Kokoro vérifiés par empreinte (1.2.4).

### Outils de travail

- **Séries** (page Personnes) : nommez les personnages et choisissez leurs voix une fois ; dans les épisodes
  suivants, ils sont **reconnus automatiquement** par leur empreinte vocale (nom, voix, extrait, glossaire repris).
- **File d'attente** : glissez plusieurs vidéos (ou plusieurs épisodes d'une série) ; elles sont doublées l'une
  après l'autre, la nuit par exemple, et la file reprend après un arrêt ou une coupure.
- **Contrôle qualité** : les répliques à vérifier sont signalées (⚠) — mots mal reconnus par Whisper, traduction
  douteuse ou absente, personne incertaine, voix mêlées ou bruit, réplique trop longue. Filtre « Seulement les
  répliques à vérifier », bouton « Vérifiée », clic droit → « Retraduire avec DeepSeek ».
- **Éditeur de calage** : sous le tableau, la forme d'onde de la voix d'origine ; glissez une réplique pour la
  déplacer, tirez ses bords pour changer sa durée : la voix française est recalée aussitôt.
- **Annuler / rétablir** (Ctrl+Z / Ctrl+Y) pour toutes les modifications (texte, découpage, personnes, réglages).
- **Nuances de l'original** : la voix française reprend les montées et les mots appuyés de la phrase d'origine.
- **Mise à jour en un clic**, **guide de démarrage** (F1) et **rapport de bug** (menu ⋯) à envoyer en cas de souci.

### Langues de départ

Anglais, **japonais**, espagnol, allemand, italien, portugais, coréen, chinois, russe, arabe, néerlandais, turc,
polonais, avec **détection automatique** par défaut (affichée et modifiable sur la page Doublage). Traduction locale directe vers le
français quand Opus-MT en propose une, sinon en passant par l'anglais (chinois, portugais). Pour le japonais, le
chinois et le coréen, Whisper « medium » est choisi automatiquement (bien plus précis) ; DeepSeek donne une
traduction nettement meilleure pour ces langues. **Mots à ne pas traduire** (Paramètres) : noms de personnages,
d'attaques, « 変身 = Henshin », avec une prononciation si besoin (« Daizyujin | Daïzyoudjine ») ; bouton
« Proposer les noms propres ». Les passages que Whisper invente en boucle sur de la musique ou du bruit sont écartés
et listés dans Contrôle.

### Pensé pour les vidéos longues (jusqu'à 1 h 30 et plus)

- **Passages sans parole sautés** : les silences et la musique seule ne passent pas par Demucs.
- **Reprise après un arrêt** : la séparation reprend au dernier bloc de 30 s, la transcription au dernier morceau
  d'environ 10 min (coupé dans un silence), le doublage à la dernière réplique ; le projet est enregistré toutes
  les 25 répliques. Fermer l'application, une coupure de courant ou « Arrêter » ne font rien perdre.
- **Pas de mise en veille** de l'ordinateur pendant le traitement (l'écran peut s'éteindre).
- **Temps estimé** affiché avant le lancement, et appris sur votre ordinateur au fil des projets.
- **Réglages rapides** : Whisper par lots, Demucs avec un recouvrement réduit, une seule analyse par voix
  gardée en mémoire pour la conversion de timbre.

### Traduction soignée

- Chaque réplique est traduite **phrase par phrase** : une phrase courte (« Almost. ») n'est plus avalée.
- Opus-MT propose 5 variantes par phrase ; Doublys garde celle qui respecte **le tutoiement ou le vouvoiement
  choisi entre les deux personnes qui se parlent** (le même tout au long de la vidéo) et qui **tient dans le temps**.

### Voix expressives

Les répliques nettement plus fortes que la voix habituelle de la personne (cris, colère, au moins +6 dB) sont
refaites avec **Chatterbox expressif** (25 au plus par vidéo, environ 25 s de calcul chacune sans carte graphique ;
désactivable dans Paramètres). Elles sont marquées ✦ dans la colonne Calage.

### Aperçu intégré

Double-cliquez sur le numéro d'une réplique (ou bouton **Aperçu**) : l'image de la vidéo défile dans la page
Doublage, synchronisée avec le son français, avec le sous-titre de la réplique. Clic droit → « Ouvrir 20 s dans le
lecteur de Windows » pour un extrait vidéo complet.

### Sous-titres seuls (VOSTFR)

Page Doublage, liste **Résultat** → « Sous-titres français seulement » : Doublys transcrit, reconnaît les personnes
et traduit, mais ne crée aucune voix française (beaucoup plus rapide). L'export donne `<titre> (VOSTFR).mp4` avec le
son d'origine et les sous-titres français affichés par défaut, plus les fichiers `.srt`.

**Une couleur par personne** : bouton **Couleur** sur chaque carte de la page Personnes. Les couleurs sont gardées
dans les `.srt` (VLC, MPC-HC, mpv), dans la piste intégrée et dans les sous-titres incrustés ; l'option se coupe dans
la page Export (« Une couleur par personne »). Elle vaut aussi pour la VF doublée.

**Piste ASS stylée** (option « Sous-titres ASS stylés », activée par défaut) : en MKV, les sous-titres intégrés sont
au format ASS, celui des séries et animés : police, contour, couleur et nom de chaque personne gardés (VLC, MPC-HC,
mpv, Kodi, Plex). Les sous-titres incrustés utilisent le même style. Le MP4 n'accepte que des sous-titres simples.

### Modes de voix (page Personnes)

| Mode | Hors ligne | Remarques |
|---|---|---|
| **Clonage rapide hors ligne** (défaut) | ✅ | Kokoro (voix française Siwis) lit le texte, Chatterbox VC lui donne le timbre de la personne |
| Clonage rapide Microsoft | ❌ | Henri ou Denise (selon le genre) + conversion Chatterbox : intonation plus naturelle |
| XTTS-v2 | ✅ | ressemblance la plus fidèle, plus lent, **usage non commercial** |
| Chatterbox | ✅ | clonage expressif, lent sans carte graphique |
| Modèle RVC (.pth) | ✅/❌ | modèle `.pth` (+ `.index`) entraîné pour la personne ; voix de base Microsoft (Henri, Denise…) ou Kokoro hors ligne. RVC ne clone pas depuis l'extrait de la vidéo |
| Voix Microsoft / Kokoro / Windows | ❌ / ✅ / ✅ | sans clonage |

---

## 📥 Installation

1. Téléchargez `Doublys-Setup-x.y.z.exe` (onglet **Releases** du dépôt, étiquettes `doublys-v…`, ou artefact du
   workflow « Doublys — build Windows » dans l'onglet **Actions**).
2. Lancez-le : **aucun droit administrateur** n'est nécessaire (installation dans `%LOCALAPPDATA%\Programs\Doublys`,
   raccourcis menu Démarrer et bureau, désinstallation dans « Applications et fonctionnalités »).
   Windows peut afficher « Windows a protégé votre ordinateur » (application non signée) :
   **Informations complémentaires → Exécuter quand même**.
3. Au premier lancement, cliquez sur **« Installer tout ce qu'il faut »** (accueil) : analyse, Whisper, Kokoro et
   Chatterbox sont téléchargés une fois (≈ 6 Go, 20 à 40 min selon la connexion), puis tout fonctionne hors ligne.

**Version portable** : décompressez `Doublys-Portable-x.y.z.zip` et lancez `Doublys.exe` (les données restent dans
le dossier `data` à côté de l'exécutable tant que le fichier `portable.txt` est présent).

**Configuration conseillée** : Windows 10/11 64 bits, 8 Go de RAM (16 Go confortable), 10 Go libres.
Sur un portable sans carte graphique, comptez quelques minutes de calcul par minute de vidéo (mesure sur 4 cœurs :
31 s de vidéo à deux voix doublées en 3 min, chargement des modèles compris).

---

## 🚀 Utilisation

1. **Accueil** → glissez la vidéo (MP4, MKV, MOV, AVI, WEBM…). Le projet est créé dans
   `Documents\Doublys\<titre>\` ; la vidéo reste à sa place.
2. **Doublage** → **Créer la VF automatiquement**. Progression, temps restant et bouton **Arrêter** ; tout ce qui est
   fait est gardé : la relance reprend où elle s'est arrêtée. Chaque étape peut être relancée seule (bouton ⟳).
3. Tableau des répliques : début, durée, personne, anglais, **français modifiable** (double-clic), calage, état.
   Boutons : écouter VO / VF / mixé, aperçu vidéo (20 s dans le lecteur de Windows), retraduire, raccourcir,
   refaire la voix, fusionner, couper, supprimer ; clic droit → « Attribuer à » une autre personne.
4. **Personnes** → nom, couleur des sous-titres, extrait (écouter, autre extrait, fichier), mode de voix, voix de
   base, **Essai**.
5. **Export** → MP4/MKV, pistes, sous-titres, piste VF seule, aperçu rapide.

### Fichiers d'un projet

```
Documents\Doublys\Ma vidéo\
  Ma vidéo.doublys        projet (JSON : réglages, répliques, personnes, étapes faites)
  Ma vidéo (VF).mp4       vidéo doublée (exportée ici par défaut)
  Ma vidéo.fr.srt / .en.srt
  travail\                original.wav, voix.wav, fond.wav, transcription.json, vf_mix.wav,
                          personnes\ (extraits de référence), voix\ (voix française de chaque réplique, en cache)
```

Moteurs et modèles : `%LOCALAPPDATA%\Doublys` ; préférences et clé DeepSeek (chiffrée DPAPI) : `%APPDATA%\Doublys`.

---

## 🛠️ Développement

```bash
cd doublys-app
pip install -r requirements-dev.txt
python main.py                          # lancer l'application
python -m pytest                        # tests (FFmpeg requis pour les tests audio et vidéo)
python main.py --selftest rapport.json  # autotest : vidéo synthétique, chaîne complète (moteurs factices), export vérifié
python scripts/engine_smoke.py --full   # test réel : installe les moteurs et double une vidéo anglaise à deux voix
```

### Compilation Windows

Automatisée par `.github/workflows/doublys-windows.yml` : tests Linux + autotest, puis sous Windows : tests,
FFmpeg **LGPL** (BtbN), PyInstaller, autotest de l'exécutable, installateur **NSIS**, test d'installation et de
désinstallation silencieuses, version portable et zip des sources. Un tag `doublys-v1.0.0` publie une Release.
Le lancement manuel « Tester les vrais moteurs IA » (ou `[engines]` dans le message de commit) installe et essaie
les moteurs sur le processeur du runner Windows, puis double une vidéo de test complète.

À la main sous Windows :

```powershell
pip install -r requirements-dev.txt
# placer ffmpeg.exe, ffprobe.exe (+ DLL, build LGPL) et uv.exe dans packaging\tools\
python packaging\make_assets.py
pyinstaller --noconfirm packaging\doublys.spec
& "C:\Program Files (x86)\NSIS\makensis.exe" /DAPP_VERSION=1.0.0 packaging\installer.nsi
```

### Architecture

```
doublys/
  core/            pipeline (étapes), segment (répliques), speakers (personnes), timing (calage), mixer,
                   media (FFmpeg : extraction, vignettes, export), refs (extraits, genre), dubvoice (voix),
                   ai (DeepSeek), project (fichiers .doublys), subtitles
  core/engines/    repris d'AudioLivre : installateur uv, processus moteurs JSON, Edge, SAPI, XTTS, Chatterbox,
                   Kokoro, clonage rapide, RVC, Whisper + environnement « analyse » (Demucs, ECAPA, Opus-MT)
  worker/          processus de calcul exécuté dans l'environnement de chaque moteur
  core/            (1.2) subsources (pistes, fichiers, SRT/ASS/VTT), ocr (sous-titres incrustés), align
                   (recalage), coverage (parole sans VF, écarts), glossary
  ui/              interface PySide6 (Accueil, Doublage, Contrôle, Personnes, Export, Moteurs IA, Paramètres)
packaging/         PyInstaller, NSIS, icônes
scripts/           engine_smoke.py (tests réels des moteurs)
tests/             tests automatisés
```

---

## 📜 Licences et usage commercial

Doublys intègre Qt for Python (LGPL), FFmpeg en version **LGPL** (BtbN), NumPy (BSD), libsndfile (LGPL),
num2words (LGPL), edge-tts (LGPL), uv (MIT/Apache). Moteurs installés à la demande :
Demucs (MIT), faster-whisper et Whisper (MIT), Silero VAD (MIT), RapidOCR et PP-OCR (Apache 2.0), onnxruntime
(MIT), speechbrain ECAPA (Apache 2.0), **Opus-MT (CC-BY 4.0 : citer
« traduction Opus-MT, Helsinki-NLP » si vous publiez)**, Kokoro (Apache 2.0), Chatterbox (MIT, filigrane inaudible),
**XTTS-v2 (CPML : usage non commercial uniquement)**, RVC (MIT), PyTorch (BSD).

Pour vendre ou monétiser une vidéo doublée : évitez XTTS-v2 (préférez le clonage rapide ou Chatterbox), vérifiez les
conditions des voix Microsoft si vous les utilisez, et assurez-vous d'avoir **les droits sur la vidéo d'origine et
l'accord des personnes dont la voix est clonée**.
