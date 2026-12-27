# DynamicNotch

Plugin **VST3** et **application Windows** (64 bits) qui détectent et atténuent des pics spectraux étroits, avec un plafond de réduction réglable. JUCE 8, C++17.

## Installer

Prendre `DynamicNotch-Setup-x.y.z.exe` dans les Releases du dépôt. Il installe l'application dans `C:\Program Files\DynamicNotch` et le plugin dans `C:\Program Files\Common Files\VST3`. Les réglages de l'application sont dans `%APPDATA%\DynamicNotch`.

## Versions

- **2.0.0** : bandes manuelles à la souris, Figer, écoute d'une seule bande, lissage des résonances larges (Smooth), patience du mode Auto, annuler/rétablir, lecture en boucle, fichiers récents, export FLAC, pilotes ASIO. Les anciens projets gardent leur son.
- **1.2.0** : mode Auto, qui trouve lui-même les pics étroits et y place jusqu'à 24 bandes, sans latence. Les anciens projets gardent leur son.
- **1.1.0** : spectre avant/après, écoute du retiré, préréglages d'usine et personnels, comparaison A/B, stéréo liée, export de plusieurs fichiers. Les projets de la 1.0 s'ouvrent sans changement de son.
- **1.0.0** : première version.

## Compiler

Prérequis : Visual Studio 2022 ou plus récent (développement Desktop C++), CMake 3.22+, Git.

```powershell
cd DynamicNotch
cmake -B C:/dn -A x64
cmake --build C:/dn --config Release
ctest --test-dir C:/dn -C Release
```

Le dossier de compilation est volontairement court : le nom de ce dépôt est si long que Windows dépasse sinon sa limite de 260 caractères.

JUCE 8.0.15 est téléchargé automatiquement, sauf si un dossier `JUCE/` est présent. Résultats :

- `C:/dn/DynamicNotch_artefacts/Release/VST3/DynamicNotch.vst3`
- `C:/dn/DynamicNotchApp_artefacts/Release/DynamicNotch.exe`

`-DDYNAMICNOTCH_COPY_PLUGIN=ON` copie le VST3 dans le dossier système (terminal administrateur).

Un commit dont le message contient `[release]` publie la version indiquée dans `CMakeLists.txt`.

## Fichiers

| Dossier | Rôle |
|---|---|
| `Source/DynamicNotchEngine.*`, `DynamicNotchCore.*`, `PeakFinder.*` | DSP pur, sans JUCE. Engine enchaîne pics étroits puis résonances larges |
| `Source/Plugin*`, `SpectrumDisplay.*`, `Presets.*`, `Theme.h` | Plugin et interface, partagés avec l'application |
| `App/` | Application : lecture, export, ligne de commande |
| `tests/` | Tests du DSP et test de bout en bout |
| `installer/` | Script NSIS |
| `docs/` | PDF Tuto et Améliorations, et leur générateur |

## Ligne de commande

```
DynamicNotch.exe --render entree.wav sortie.wav|.flac [--auto | --comb | --manual Hz:dB,Hz:dB] [--patience s] [--smooth dB]
    [--bits 16|24|32] [--max dB] [--threshold dB]
    [--slope x] [--q-narrow x] [--q-wide x] [--envelope ms] [--fmin Hz] [--fmax Hz] [--step Hz]
    [--gain dB] [--link] [--log rapport.txt]
```

## Écarts avec le document technique d'origine

- **Peigne** : 3000 à 15800 Hz par pas de 200 donne 65 bandes, le tableau en prévoyait 64. Il y en a maintenant 192 (pire cas des réglages : 191).
- **Nyquist** : les bandes au-delà de la moitié de la fréquence d'échantillonnage sont ignorées.
- **Filtres** : le biquad devenait instable sous automation rapide. Remplacé par un filtre d'état TPT de même réponse.
- **Plafond** : avec des bandes serrées, les soustractions se cumulaient au-delà du plafond. Elles sont maintenant normalisées.
- **Enveloppes** : vraies RMS, comme décrit (le code utilisait la moyenne des valeurs absolues).
- **CPU** : gains recalculés tous les 16 échantillons et interpolés, au lieu d'un `log10` et d'un `pow` par bande et par échantillon.
- **Bypass** : fondu de 20 ms, puis copie exacte.
- **Application** : le Standalone JUCE prévu ne sait ni ouvrir ni exporter un fichier. Une vraie application le remplace.
- **Ringing** : à Q = 200 et 9,6 kHz, la constante de temps est Q / (π f), soit environ 6,6 ms et non 0,08 ms.

## Licence

AGPLv3, à cause de JUCE. Une vente en code fermé demande une licence JUCE. Ne jamais renommer les identifiants de paramètres : les projets enregistrés les utilisent.
