# Analogys 1.0.0 (Echo Matras)

Plugin VST3 Windows 64 bits : quatre gros boutons sur de vrais algorithmes Airwindows.

| Bouton | Algorithme | Effet |
|---|---|---|
| Chaleur | ToTape6 | Saturation de bande magnétique |
| Punch | Pressure4 | Compression avec rattrapage de niveau |
| Espace | Galactic | Grande réverbe ajoutée au son d'origine |
| Volume | ADClip7 | Jusqu'à +12 dB, avec limiteur |

Ordre : Chaleur > Punch > Espace > Volume > Mix > Sortie. À 0 %, un étage est totalement transparent. Aucune latence.
« Sortie » agit après le limiteur : au-dessus de 0 dB, elle peut faire saturer.

## Installer
- Lancer `Analogys-1.0.0-Setup.exe`, puis relancer l'analyse des plugins dans le DAW.
- Ou, à la main, copier le dossier `Analogys.vst3` du zip dans `C:\Program Files\Common Files\VST3`.

## Utiliser
Glisser verticalement pour régler, Maj pour le réglage fin, molette, double-clic pour remettre à zéro.
Les réglages sont enregistrés dans le projet du DAW.

## Recompiler
`./build.sh` sous Linux ou WSL (dépendances en tête du script). Résultat dans `dist/`.

## Fichiers
- `airwindows/` : sources d'origine non modifiées (MIT), version dans `COMMIT`
- `src/Engine.cpp` : chaîne audio et réglages ; `src/audioeffectx.h` : remplace le SDK VST2
- `src/Plugin.cpp`, `src/UI.cpp`, `src/Params.hpp` : plugin, interface, presets
- `tests/test_engine.cpp` : tests audio ; `installer/` : installeur NSIS et licences

## Licences
Airwindows (MIT), DPF, pugl (ISC), NanoVG (zlib), police DejaVu : usage commercial autorisé en gardant `licences.txt`.
Projet indépendant, ni affilié à Airwindows ni approuvé par Airwindows.
