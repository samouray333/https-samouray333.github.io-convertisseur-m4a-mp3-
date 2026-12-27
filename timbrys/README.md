# Timbrys 1.1 (Echo Matras)

Chaîne voix complète en un seul plugin : justesse, gate, EQ, dé-esseur, compression, couleur, reverb, delay et six effets.
Formats : VST3 et application autonome (Windows, Mac), AU (Mac). Tout tourne en local, sans compte ni connexion.

## Installer
- **Windows** : lance `Timbrys-Installeur-Windows.exe` (droits admin, le dossier VST3 commun l'exige), puis relance la recherche de plugins dans ton logiciel. L'installeur n'est pas signé : SmartScreen peut demander « Informations complémentaires » puis « Exécuter quand même ».
- **Mac** : copie `Timbrys.vst3` dans `/Library/Audio/Plug-Ins/VST3` et `Timbrys.component` dans `/Library/Audio/Plug-Ins/Components`. Sans certificat Apple, macOS peut bloquer : `sudo xattr -dr com.apple.quarantine` sur chacun des deux.

**Nouveau en 1.1** : Nivelage (volume de voix constant), Équilibre (EQ qui s’adapte à la voix), Pièce (reverb courte), compression plus dense, dé-esseur après la compression, limiteur à -1 dB. L’installeur 1.1 remplace la 1.0.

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
