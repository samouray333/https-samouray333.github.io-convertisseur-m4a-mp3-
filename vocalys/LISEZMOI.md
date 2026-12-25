# Vocalys 1.1.0

Plugin VST3 de mixage de voix : 12 effets, autotune, détection de tonalité, 105 préréglages et analyse de la voix.

## Installer (Windows 64 bits)
Ferme ton logiciel de musique, puis lance `Vocalys-Setup-1.1.0.exe`. Windows peut afficher « Éditeur inconnu », car l'installateur n'est pas signé.
Sans installateur : copie le dossier `Vocalys.vst3` dans `C:\Program Files\Common Files\VST3`.
Relance ensuite la recherche de plugins dans ton logiciel.

## Utiliser
1. Mets Vocalys sur la piste de voix.
2. **Tonalité** : mets une 2e copie sur la piste du beat et active « Écoute du beat ». Lance la lecture une dizaine de secondes : la tonalité arrive sur la voix. Si elle est fausse, coupe « Auto » et choisis-la.
3. Clique sur **Analyser ma voix** pendant la lecture, puis applique ce qui te convient.
4. Choisis un préréglage et ajuste en mode **Simple**. En mode **Avancé**, le voyant allume un effet, et glisser une carte change l'ordre.
5. Active **Direct** pour t'enregistrer en t'écoutant.

Les préréglages « Façon … » (33 voix principales et 33 ad-libs) sont des réglages originaux inspirés d'un style. Les noms sont indicatifs : aucun lien avec les artistes, ni avec Muze.

« Écoute du beat » ne fonctionne pas si le logiciel isole chaque plugin dans un processus séparé : règle alors la tonalité à la main.

## Compiler
`cmake -S . -B build && cmake --build build --config Release` (JUCE 8.0.10 est téléchargé, ou `-DJUCE_DIR=chemin`).

JUCE est sous double licence : AGPLv3 ou licence JUCE. À vérifier avant de vendre ou de distribuer le plugin sans son code source.
