"""Génère les deux PDF (pip install reportlab). Usage : python docs/make_pdfs.py"""
import pathlib, re
from PIL import Image as PILImage
from reportlab.lib.colors import HexColor, white
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import cm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, Frame, Image, KeepTogether, NextPageTemplate, PageBreak,
                                PageTemplate, Paragraph, Spacer, Table, TableStyle)
from reportlab.platypus.tableofcontents import TableOfContents

HERE = pathlib.Path(__file__).parent
VERSION = re.search(r"project\(DynamicNotch VERSION ([\d.]+)", (HERE.parent / "CMakeLists.txt").read_text("utf-8")).group(1)
DATE = "27 décembre 2026"
F = "/usr/share/fonts/truetype/liberation/LiberationSans-"
pdfmetrics.registerFont(TTFont("R", F + "Regular.ttf")); pdfmetrics.registerFont(TTFont("B", F + "Bold.ttf"))
pdfmetrics.registerFontFamily("R", normal="R", bold="B")
DARK, TEAL, GREY = HexColor("#16181d"), HexColor("#127a70"), HexColor("#5a6272")
P  = ParagraphStyle("p", fontName="R", fontSize=10.5, leading=15, spaceAfter=7)
LI = ParagraphStyle("li", parent=P, leftIndent=14, bulletIndent=2, spaceAfter=4)
H1 = ParagraphStyle("h1", fontName="B", fontSize=16, leading=20, textColor=TEAL, spaceBefore=16, spaceAfter=8, keepWithNext=1)
H2 = ParagraphStyle("h2", fontName="B", fontSize=12, leading=16, spaceBefore=8, spaceAfter=4, keepWithNext=1)
C  = ParagraphStyle("c", parent=P, fontSize=9, leading=12, spaceAfter=0)
CH = ParagraphStyle("ch", parent=C, fontName="B", textColor=white)
CAP = ParagraphStyle("cap", parent=C, textColor=GREY, alignment=1, spaceAfter=10)

class Doc(BaseDocTemplate):
    def __init__(self, path, title, subtitle):
        super().__init__(str(path), pagesize=A4, title=f"DynamicNotch {VERSION} : {title}", author="DynamicNotch",
                         leftMargin=2*cm, rightMargin=2*cm, topMargin=2*cm, bottomMargin=2*cm)
        frame = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="f", leftPadding=0, rightPadding=0)
        def cover(c, d):
            w, h = A4
            c.setFillColor(DARK); c.rect(0, 0, w, h, stroke=0, fill=1)
            c.drawImage(str(HERE.parent / "assets/icon.png"), w/2 - 2.6*cm, h - 11*cm, 5.2*cm, 5.2*cm, mask="auto")
            c.setFillColor(white); c.setFont("B", 34); c.drawCentredString(w/2, h - 13.6*cm, "DynamicNotch")
            c.setFont("R", 19); c.setFillColor(HexColor("#35c4b5")); c.drawCentredString(w/2, h - 15*cm, title)
            c.setFont("R", 12); c.setFillColor(HexColor("#b6bdca")); c.drawCentredString(w/2, h - 16.1*cm, subtitle)
            c.drawCentredString(w/2, 2.5*cm, f"Version {VERSION}, {DATE}")
        def page(c, d):
            c.setFont("R", 8.5); c.setFillColor(GREY)
            c.drawString(2*cm, 1.1*cm, f"DynamicNotch {VERSION}, {title}"); c.drawRightString(A4[0] - 2*cm, 1.1*cm, str(d.page))
        self.addPageTemplates([PageTemplate("cover", [frame], onPage=cover), PageTemplate("page", [frame], onPage=page)])
    def afterFlowable(self, f):
        if isinstance(f, Paragraph) and f.style.name == "h1":
            key = f"s{self.page}-{id(f)}"; self.canv.bookmarkPage(key)
            self.notify("TOCEntry", (0, f.getPlainText(), self.page, key))

def bullets(*items): return [Paragraph(i, LI, bulletText="•") for i in items]
def steps(*items):   return [Paragraph(t, LI, bulletText=f"{n}.") for n, t in enumerate(items, 1)]
def table(head, rows, widths):
    t = Table([[Paragraph(x, CH) for x in head]] + [[Paragraph(x, C) for x in r] for r in rows], [w*cm for w in widths], repeatRows=1)
    t.setStyle(TableStyle([("BACKGROUND", (0,0), (-1,0), TEAL), ("ROWBACKGROUNDS", (0,1), (-1,-1), [white, HexColor("#f1f5f6")]),
        ("LINEBELOW", (0,0), (-1,-1), .4, HexColor("#cfd6dc")), ("VALIGN", (0,0), (-1,-1), "MIDDLE"),
        ("TOPPADDING", (0,0), (-1,-1), 5), ("BOTTOMPADDING", (0,0), (-1,-1), 5)]))
    return [t, Spacer(1, 10)]
def picture(name, caption, width=15.5):
    w, h = PILImage.open(HERE / "images" / name).size
    img = Image(str(HERE / "images" / name), width*cm, width*cm*h/w)
    img.keepWithNext = 1
    return [img, Paragraph(caption, CAP)]
def build(filename, title, subtitle, story):
    toc = TableOfContents(); toc.levelStyles = [ParagraphStyle("t", fontName="R", fontSize=11.5, leading=21)]
    head = ParagraphStyle("toc", parent=H1, spaceBefore=0)
    Doc(HERE / filename, title, subtitle).multiBuild(
        [NextPageTemplate("page"), PageBreak(), Paragraph("Sommaire", head), toc, PageBreak()] + story)

# ------------------------------------------------------------------ Tuto
t = [Paragraph("1. À quoi ça sert", H1),
 Paragraph("DynamicNotch repère des pics très étroits dans l'aigu d'un son (sifflements, résonances, composantes répétées à intervalle régulier) et les baisse seulement quand ils dépassent ce qui les entoure. Le reste du son n'est presque pas touché.", P),
 Paragraph("Il existe sous deux formes, installées ensemble :", P)] + bullets(
 "<b>l'application Windows</b>, pour ouvrir un fichier, l'écouter, régler et exporter ;",
 "<b>le plugin VST3</b>, pour FL Studio, REAPER, Cubase, Ableton Live et les autres DAW.")
t += [Paragraph("2. Installation", H1)] + steps(
 f"Lancez <b>DynamicNotch-Setup-{VERSION}.exe</b>.",
 "L'application n'est pas signée : si Windows affiche « Windows a protégé votre ordinateur », cliquez sur « Informations complémentaires » puis « Exécuter quand même ».",
 "Acceptez la demande de droits administrateur : elle est nécessaire pour écrire dans le dossier VST3 commun.",
 "Laissez cochés « Application » et « Plugin VST3 », puis cliquez sur Installer.") + [
 Paragraph(f"<b>Mise à jour</b> : fermez votre DAW, puis lancez le nouvel installateur par-dessus l'ancien. <b>Version portable</b> : décompressez DynamicNotch-Portable-{VERSION}.zip et lancez DynamicNotch.exe. <b>Désinstallation</b> : Paramètres de Windows, Applications, DynamicNotch.", P)]
t += [Paragraph("3. L'application, pas à pas", H1)] + picture("app.png", "L'application pendant la lecture d'un fichier", 13) + steps(
 "<b>Ouvrir</b> : glissez un fichier dans la fenêtre ou cliquez sur Ouvrir. Avec plusieurs fichiers, l'application propose de tous les exporter dans un dossier avec les réglages en cours. Formats : WAV, AIFF, FLAC, OGG, plus MP3 et WMA grâce à Windows. Mono ou stéréo. <b>Récents</b> rouvre un des 12 derniers fichiers.",
 "<b>Lecture</b> : cliquez dans la forme d'onde pour vous déplacer. <b>Glissez</b> pour répéter un passage en boucle, double-cliquez pour arrêter la boucle. L'export traite toujours le fichier entier.",
 "<b>Régler</b> : les barres descendent quand une bande est réduite. Derrière, le spectre avant (gris) et après (blanc). Voir le chapitre 5.",
 "<b>Écouter l'original</b> : compare avec le son de départ. Ce bouton n'a aucun effet sur l'export.",
 "<b>Exporter</b> : choisissez WAV (16, 24 ou 32 bits flottant) ou FLAC (16 ou 24 bits), puis le nom du fichier. L'original n'est jamais modifié.") + picture("exp.png", "Le bilan affiché après un export", 12) + [
 Paragraph("Si la crête dépasse 0 dBFS, le bilan vous prévient : baissez Output Gain et recommencez. Le bouton <b>Audio</b> sert à choisir la carte son. Avec une interface comme une Focusrite, choisissez le type ASIO et son pilote.", P)]
t += [Paragraph("4. Le plugin dans un DAW", H1)] + picture("plug.png", "Le plugin en mode Auto, pendant l'écoute du retiré : seuls les deux sifflements sortent", 14) + bullets(
 "<b>FL Studio</b> : Options, Manage plugins, Find installed plugins. Cherchez DynamicNotch, puis ajoutez-le sur une piste du Mixer.",
 "<b>REAPER</b> : bouton FX de la piste, Add, VST3, DynamicNotch. S'il manque : Preferences, VST, Re-scan.",
 "<b>Cubase, Ableton Live</b> : relancez l'analyse des plugins si besoin, puis insérez-le comme un effet.") + [
 Paragraph("Tous les réglages sont automatisables et enregistrés avec le projet. Le plugin n'ajoute aucune latence. Évitez d'en empiler plusieurs sur la même piste.", P)]
t += [Paragraph("5. Les réglages", H1)] + table(["Réglage", "Défaut", "Effet"], [
 ["Enable", "activé", "Active ou coupe le traitement."],
 ["Mode", "10 bandes", "<b>10 bandes</b> : fréquences préréglées, de 3200 à 14600 Hz. <b>Peigne</b> : bandes régulières entre Freq min et Freq max. <b>Auto</b> : cherche les pics entre Freq min et Freq max. <b>Manuel</b> : vos bandes, posées à la souris."],
 ["Freq min, Freq max, Step", "3000, 15800, 200 Hz", "Étendue traitée (Peigne et Auto) et espacement du peigne."],
 ["Q narrow", "200", "Finesse des filtres. Plus haut : plus étroit."],
 ["Q wide", "2", "Largeur de la zone servant de référence."],
 ["Threshold", "0 dB", "Dépassement nécessaire avant d'agir. Plus haut : plus sélectif."],
 ["Envelope", "50 ms", "Lissage de la mesure. Plus long : plus stable, moins réactif."],
 ["Patience", "0 s", "Mode Auto : durée d'un pic avant d'agir. 1 à 2 s épargnent les notes tenues."],
 ["Max reduction", "3 dB", "Plafond de réduction par bande. En Manuel, chaque bande a le sien."],
 ["Slope", "1", "Réduction appliquée pour chaque dB de dépassement."],
 ["Smooth", "0 dB", "Adoucit les résonances larges (voix nasillarde, cymbales dures). C'est le plafond de réduction. 0 : coupé."],
 ["Output Gain", "0 dB", "Niveau de sortie."],
 ["Stéréo liée", "non", "Même réduction à gauche et à droite : l'image stéréo reste stable."],
 ["Écouter le retiré", "non", "Fait entendre seulement ce qui est enlevé. Sans effet sur l'export de l'application, mais à couper avant un rendu dans un DAW."]], [4.2, 3.4, 9.4]) + [
 Paragraph("Méthode conseillée", H2)] + steps(
 "Choisissez le préréglage <b>Auto</b> : il trouve les pics lui-même et laisse le reste tranquille.",
 "Activez <b>Écouter le retiré</b> : vous devez entendre le défaut, pas la musique. Sinon, montez Threshold.",
 "Montez Max reduction jusqu'à ce que le défaut disparaisse, puis redescendez un peu.",
 "Si une longue note aiguë est prise pour un défaut, montez Patience, ou cliquez sur <b>Figer</b> et retirez la bande de trop.",
 "Comparez avec l'original à volume égal, au casque.") + [
 Paragraph("Travailler les bandes à la souris", H2)] + picture("manual.png", "Mode Manuel : écoute seule de la bande à 5317 Hz", 11.5) + bullets(
 "<b>Figer</b> garde les bandes affichées et passe en mode Manuel. C'est le meilleur départ : laissez Auto trouver, puis figez et ajustez.",
 "<b>Glisser</b> une bande : à gauche ou à droite pour la fréquence, en haut ou en bas pour son plafond (0 à 12 dB).",
 "<b>Double-clic</b> : ajoute une bande, ou retire celle qui est visée. 24 bandes au maximum.",
 "<b>Clic droit maintenu</b> sur une bande : vous n'entendez plus qu'elle, dans tous les modes.",
 "Une bande manuelle reste dynamique : elle n'agit que si le son dépasse Threshold à cet endroit.",
 "Les flèches <b>annulent</b> et <b>rétablissent</b> les réglages.") + [
 Paragraph("Adoucir les résonances larges", H2),
 Paragraph("Smooth s'ajoute au mode choisi, de 200 Hz à 14 kHz. Commencez à 3 dB. Mesures avec Smooth à 6 dB : une bosse de 12 dB à 3 kHz perd 3 dB, et un bruit rose sans défaut n'est pas modifié (moins de 0,1 dB). La courbe turquoise montre ce qui est réduit.", P),
 Paragraph("Préréglages et comparaison A/B", H2),
 Paragraph("Le bouton <b>Préréglages</b> propose onze réglages d'usine et permet d'enregistrer les vôtres, dans Documents\\DynamicNotch\\Presets. Ils sont communs au plugin et à l'application, et se partagent comme de simples fichiers. Le bouton <b>A</b> bascule vers un second réglage <b>B</b>, puis revient.", P),
 Paragraph("Ce que fait le mode Auto", H2),
 Paragraph("Il analyse le son en continu et n'agit que sur les pics étroits qui durent. Il lui faut environ une demi-seconde pour les repérer en lecture ou dans un DAW. À l'export, l'application écoute d'abord le début du fichier, donc le défaut est traité dès le départ. Essai sur une musique de synthèse avec deux sifflements ajoutés (5317 et 11873 Hz) :", P)] + table(
 ["Mode (Threshold 3 dB, Max 6 dB)", "Sifflement 5317 Hz", "Sifflement 11873 Hz"], [["Auto", "-5,5 dB", "-4,4 dB"], ["Peigne complet", "0 dB (raté)", "0 dB (raté)"]], [7, 5, 5]) + [
 Paragraph("Pourquoi 3 dB ? En mode 10 bandes, sur un bruit rose avec trois sifflements ajoutés, nous avons mesuré la réduction moyenne :", P)] + table(
 ["Threshold", "Sur les sifflements", "Ailleurs (à ne pas toucher)"], [
 ["0 dB (défaut)", "-3,0 dB", "-1,1 à -1,4 dB"], ["3 dB", "-2,1 à -2,8 dB", "moins de 0,1 dB"], ["6 dB", "-0,2 à -0,5 dB", "0 dB"]], [5, 6, 6])
t += [Paragraph("6. Raccourcis et fichiers", H1)] + table(["Touche", "Action"], [
 ["Ctrl + O", "Ouvrir un fichier"], ["Espace", "Lecture ou pause"], ["O", "Écouter l'original ou le son traité"], ["Ctrl + E", "Exporter"]], [5, 12]) + [
 Paragraph("Les exports vont dans le dossier que vous choisissez (le dernier utilisé est proposé). Les réglages de l'application sont gardés dans %APPDATA%\\DynamicNotch.", P)]
t += [Paragraph("7. Questions fréquentes", H1)]
for q, a in [("Je n'entends pas de différence.", "C'est normal si votre son n'a pas de pic aux fréquences surveillées. Regardez les barres : si elles ne bougent pas, il n'y a rien à corriger ou il faut essayer le mode Auto."),
 ("Le son devient terne ou creux.", "Montez Threshold ou baissez Max reduction. Une note utile qui tombe pile sur une bande est réduite elle aussi."),
 ("Le plugin n'apparaît pas.", "Vérifiez que DynamicNotch.vst3 est dans C:\\Program Files\\Common Files\\VST3, puis relancez l'analyse des plugins. Il faut un DAW 64 bits."),
 ("Aucun son dans l'application.", "Cliquez sur Audio et choisissez votre carte son. L'export marche même sans sortie audio."),
 ("Le processeur monte en mode Peigne.", "Plus Step est petit, plus il y a de bandes. Le réglage 200 Hz (65 bandes) reste léger.")]:
    t += [KeepTogether([Paragraph(q, H2), Paragraph(a, P)])]
build(f"DynamicNotch_Tuto_v{VERSION}.pdf", "Tuto", "Mode d'emploi de l'application et du plugin VST3", t)

# ----------------------------------------------------------- Améliorations
groups = [
 ("Fonctionnalités", [
  ("Export MP3", "Demande un encodeur externe et sa licence.", "Moyen", "Basse"),
  ("Mode mid/side", "Traiter le centre et les côtés séparément.", "Moyen", "Moyenne"),
  ("Réglage de Smooth par zone", "Dessiner où lisser plus ou moins, comme sur les produits haut de gamme.", "Gros chantier", "Moyenne"),
  ("Écoute à volume égal", "Compenser le niveau pour comparer sans être trompé par le volume.", "Facile", "Moyenne")]),
 ("Ergonomie", [
  ("Interface en anglais", "Nécessaire pour un public international.", "Facile", "Moyenne"),
  ("Zoom sur le spectre et la forme d'onde", "Viser plus précisément une bande ou un passage court.", "Moyen", "Moyenne"),
  ("Saisie d'une fréquence au clavier", "Poser une bande manuelle au Hz près.", "Facile", "Moyenne")]),
 ("Son et performances", [
  ("Mode phase linéaire", "Supprimer le déphasage autour des bandes, au prix d'une latence.", "Gros chantier", "Moyenne"),
  ("Calcul AVX2", "Réduire la charge en mode Peigne serré (jusqu'à 191 bandes).", "Moyen", "Basse")]),
 ("Fiabilité et distribution", [
  ("Signature de l'installateur", "Supprimer l'avertissement de Windows. Demande un certificat payant.", "Moyen", "Haute si vente"),
  ("Tests dans de vrais DAW", "FL Studio, REAPER, Cubase, Ableton : enregistrement, automatisation, rendu.", "Facile", "Haute"),
  ("Format CLAP", "Utile pour FL Studio, REAPER et Bitwig.", "Moyen", "Basse"),
  ("Licences JUCE et ASIO", "Obligatoires pour vendre en code fermé : la version actuelle est à code ouvert (AGPLv3 et GPLv3).", "Facile", "Haute si vente")])]
a = [Paragraph("Où en est la version " + VERSION, H1),
 Paragraph("Le traitement, le plugin, l'application et l'installateur sont complets. Le plugin passe pluginval au niveau 10, le plus strict. Pour rivaliser avec un produit comme soothe2 (oeksound), il manque surtout le réglage du lissage par zone, le mode mid/side et des mois d'essais sur de vrais morceaux. La 2.0 a ajouté les bandes manuelles, Figer, l'écoute d'une seule bande, le lissage des résonances larges, la patience du mode Auto, l'annulation, la lecture en boucle, les fichiers récents, l'export FLAC et les pilotes ASIO.", P),
 Paragraph("Limites actuelles", H1)] + bullets(
 "Le traitement est soustractif : une note utile sur une bande est réduite comme un défaut.",
 "Le mode Auto vise les pics étroits et stables. Une longue note aiguë peut être prise pour un défaut : essayez alors Patience ou Figer.",
 "Smooth travaille par sixièmes d'octave avec un réglage unique : il adoucit, il ne sculpte pas.",
 "En lecture et dans un DAW, le mode Auto met environ une demi-seconde à repérer un nouveau pic.",
 "Avec Threshold à 0 dB (défaut du cahier des charges), un son sans défaut perd en moyenne 1 dB sur les bandes. 3 dB est plus sélectif.",
 "Il reste toujours un résidu mesurable : l'outil atténue, il n'efface pas.",
 "Non testé : vraie carte son, pilotes ASIO, vrai DAW, vrais morceaux (les essais utilisent des sons de synthèse).")
n = 0; rows = []
for g, items in groups:
    a.append(Paragraph(g, H1))
    for name, desc, diff, prio in items:
        n += 1; rows.append([str(n), name, diff, prio])
        a.append(KeepTogether([Paragraph(f"{n}. {name}", H2), Paragraph(f"{desc}<br/><font color='#5a6272'>Difficulté : {diff.lower()}. Priorité : {prio.lower()}.</font>", P)]))
a += [Paragraph("Récapitulatif", H1)] + table(["N°", "Amélioration", "Difficulté", "Priorité"], rows, [1.2, 8.4, 3.7, 3.7])
a += [Paragraph("Proposition pour la version 2.1", H1)] + bullets("Corrections issues de vos essais dans FL Studio, en priorité.", "Écoute à volume égal.", "Saisie d'une fréquence au clavier et zoom.", "Interface en anglais.")
build(f"DynamicNotch_Ameliorations_v{VERSION}.pdf", "Améliorations", "Limites actuelles et pistes pour la suite", a)
