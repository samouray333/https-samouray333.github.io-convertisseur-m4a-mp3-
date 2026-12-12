"""Glossaire de la série : noms propres proposés automatiquement à partir du texte d'origine."""

from __future__ import annotations

import re
from collections import Counter

# mots capitalisés fréquents qui ne sont pas des noms propres
_COMMON = set("""I I'm I'll I've I'd The A An And But Or So If It It's Its This That These Those There Then Than What
Why Who Where When How Yes No Oh Ah Hey Hi Hello Okay OK Well Now Here Let Let's Come Go Get Got Look Wait Stop Run
Please Thank Thanks Sorry Good Great Right You You're Your We We're Our They They're Their He She His Her Him Them Me My
Mine Is Are Was Were Be Do Don't Did Not All Just Only Even Still Very Really Maybe Sure Of In On At To For With From By
Mr Mrs Ms Miss Sir Lady Lord Master King Queen Prince Princess Doctor Captain Mom Dad Brother Sister Everyone Nothing
Something Anything Everything Someone Anyone Monday Tuesday Wednesday Thursday Friday Saturday Sunday Ha Huh Hmm Whoa
Wow Damn God Ranger Rangers Power""".split())


def suggest_terms(texts: list[str], known: list[str] | None = None, min_count: int = 2) -> list[str]:
    """Mots capitalisés qui reviennent (au milieu d'une phrase, ou en début de phrase plusieurs fois) et ne sont pas
    des mots courants : noms de personnages, de robots, d'attaques. Triés par fréquence."""
    known_l = {k.lower() for k in known or []}
    counts: Counter[str] = Counter()
    for t in texts:
        for sentence in re.split(r"(?<=[.!?…])\s+|\n", t):
            words = re.findall(r"[A-Z][A-Za-z'-]{2,}", sentence)
            for w in words:
                w = w.strip("'-")
                if w.endswith("'s"):
                    w = w[:-2]
                if w in _COMMON or w.lower() in known_l or len(w) < 3:
                    continue
                counts[w] += 1
    return [w for w, n in counts.most_common() if n >= min_count]


# ---------------------------------------------------------------------------------------
# Prononciation française des noms japonais (romaji)
# ---------------------------------------------------------------------------------------
# une syllabe japonaise transcrite (Hepburn, ou Nihon-shiki pour « zy ») : consonne(s) facultative(s) puis voyelle,
# ou « n » final / devant une consonne
_SYL = re.compile(r"(ch|sh|ts|zy|jy|j|[kgsztdnhbpmrwfv])?(y)?(ou|oo|aa|ii|uu|ee|[aeiou])|n(?![aeiouy])")
_CONS = {"ch": "tch", "sh": "ch", "zy": "dj", "jy": "dj", "j": "dj"}
_VOW = {"a": "a", "i": "i", "u": "ou", "e": "é", "o": "o", "aa": "a", "ii": "i", "uu": "ou", "ee": "é", "oo": "ô",
        "ou": "ô"}


def is_romaji(word: str) -> bool:
    """Le mot se découpe entièrement en syllabes japonaises (Geki, Goushi, Daizyujin) ; un mot anglais
    (Zyuranger, Dragon) ne passe pas."""
    w = word.lower()
    if len(w) < 3 or not w.isalpha():
        return False
    pos = 0
    for m in _SYL.finditer(w):
        if m.start() != pos:
            return False
        pos = m.end()
    return pos == len(w)


def french_pronunciation(word: str) -> str:
    """Comment faire dire un nom japonais à une voix française : « Geki » → « Guéki » (et non « Jéki »),
    « Dan » → « Dane » (et non « dent »), « Goushi » → « Gôchi », « Daizyujin » → « Daïdjoudjine ». Renvoie le mot
    tel quel s'il n'est pas en romaji."""
    if not is_romaji(word):
        return word
    out = ""
    prev_vowel = ""
    for m in _SYL.finditer(word.lower()):
        if m.group(0) == "n":
            out += "n" if m.end() < len(word) else "ne"  # « n » final : sinon le français en fait une nasale
            prev_vowel = ""
            continue
        cons, glide, vow = m.group(1) or "", m.group(2) or "", m.group(3)
        fr_cons = _CONS.get(cons, cons)
        if cons == "g" and vow[0] in "ei":
            fr_cons = "gu"  # « ge » se lirait « je »
        if cons == "s" and prev_vowel:
            fr_cons = "ss"  # « s » entre deux voyelles se lirait « z »
        fr_vow = _VOW[vow]
        if not cons and not glide and vow == "i" and prev_vowel in ("a", "o", "u"):
            fr_vow = "ï"  # « ai » se lirait « è », « oi » se lirait « oi »
        out += fr_cons + glide + fr_vow
        prev_vowel = vow[-1]
    return out[:1].upper() + out[1:] if word[:1].isupper() else out


def with_pronunciations(entries: list[list]) -> tuple[list[list], int]:
    """Ajoute la prononciation française aux noms japonais du glossaire qui n'en ont pas (le rendu choisi par
    l'utilisateur et les prononciations déjà saisies sont gardés). Renvoie (glossaire, nombre d'ajouts)."""
    out, added = [], 0
    for g in entries:
        g = list(g)
        if not g:
            continue
        term = str(g[0]).strip()
        fr = str(g[1]).strip() if len(g) > 1 and str(g[1]).strip() else term
        if len(g) < 3 or not str(g[2]).strip():
            pron = french_pronunciation(fr)
            if pron != fr:
                g = [term, fr, pron]
                added += 1
        out.append(g)
    return out, added
