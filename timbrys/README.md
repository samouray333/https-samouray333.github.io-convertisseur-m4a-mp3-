# Timbrys 2.0 (Echo Matras)

Chaîne voix complète en un seul plugin : justesse, gate, EQ, dé-esseur, compression, couleur, reverb, delay et six effets.
Formats : VST3 et application autonome (Windows, Mac), AU (Mac). Tout tourne en local, sans compte ni connexion.

## Installer
- **Windows** : lance `Timbrys-Installeur-Windows.exe` (droits admin, le dossier VST3 commun l'exige), puis relance la recherche de plugins dans ton logiciel. L'installeur n'est pas signé : SmartScreen peut demander « Informations complémentaires » puis « Exécuter quand même ».
- **Mac** : copie `Timbrys.vst3` dans `/Library/Audio/Plug-Ins/VST3` et `Timbrys.component` dans `/Library/Audio/Plug-Ins/Components`. Sans certificat Apple, macOS peut bloquer : `sudo xattr -dr com.apple.quarantine` sur chacun des deux.

**Nouveau en 2.0**
- **Vue simple** : 40 presets visibles d'un coup et sept gros boutons. Le bouton Expert ouvre la vue complète.
- **Harmonies** : une ou deux voix ajoutées dans la gamme du morceau (tierces, quinte, accord, octaves).
- **Mode direct** : justesse avec 10 ms de latence au lieu de 22, pour chanter en s'entendant.
- **Volume égal** : compense le volume ajouté par la compression et la couleur.
- **Limiteur true peak** à -1 dBTP, distorsion avec beaucoup moins de repliement, plus aucun clic en automation, moins de processeur au repos.

L'installeur 2.0 remplace la 1.1. Les projets et presets de la 1.1 se rouvrent avec leurs réglages.

Presets perso : `Documents/Echo Matras/Timbrys/Presets`.

## Fichiers
- `Source/Params.h` : liste unique des paramètres
- `Source/Dsp.h` : moteur audio
- `Source/Presets.h` : presets d'usine
- `Source/Processor.*` : plugin, réglage auto, presets, A/B
- `Source/Editor.*` : interface
- `Tests/Main.cpp` : contrôles du moteur, rendu de fichiers, capture de l'interface
- `installer.nsi` : installeur Windows

## Compiler
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
JUCE 8.0.15 est téléchargé automatiquement. GitHub Actions (`.github/workflows/timbrys.yml`) compile et teste Windows et Mac.

## Licences
- **JUCE 8** : AGPLv3, ou licence commerciale JUCE. Pour vendre Timbrys sans publier le code, il faut prendre une licence JUCE (voir https://juce.com/get-juce/).
- Police **Barlow** : SIL Open Font License (`Assets/OFL.txt`).
- Le moteur, l'interface et les presets sont originaux.
