"""Repérage des passages chantés (génériques, chansons entendues dans l'épisode) dans la voix isolée.

Le chant tient des notes : la hauteur reste stable pendant plus de 0,2 s. La parole glisse sans arrêt d'une hauteur à
l'autre. On mesure, par fenêtres de 8 s, la part du temps voisé passée sur des notes tenues : environ 0,25 à 0,7 pour
une chanson, moins de 0,2 pour un dialogue (mesuré sur un épisode de sentai réel : génériques, chanson diffusée par une
radio, combats, cris de transformation).

Les chansons durent : un passage chanté de moins de 12 s n'est pas gardé (un cri tenu, « Daaa ! », n'en est pas un).
Au début et à la fin de la vidéo (génériques), deux morceaux de chanson proches sont réunis même si la voix chantée
faiblit entre les deux, tant qu'aucune parole ne s'y trouve.
"""
from __future__ import annotations

from pathlib import Path

import numpy as np

from . import audio

HOP_S = 0.01  # pas d'analyse de la hauteur
WIN_S = 0.04  # fenêtre d'analyse
NOTE_FRAMES = 20  # note tenue : au moins 0,2 s à hauteur stable
NOTE_STEP = 0.35  # écart maximal (demi-tons) entre deux pas d'une même note
WINDOW = 800  # fenêtre de décision : 8 s
STEP = 200  # pas des fenêtres : 2 s
SUNG = 0.3  # part du temps voisé sur des notes tenues pour dire « chanté »
VOICED_MIN = 0.3  # part de temps voisé minimale (milieu de la vidéo)
VOICED_MIN_EDGE = 0.15  # génériques : la voix chantée est souvent plus discrète sous la musique
EDGE = 0.15  # début et fin de la vidéo où se trouvent les génériques (part de la durée)
EDGE_GAP = 40.0  # génériques : deux morceaux séparés de moins de 40 s sans parole sont réunis
MID_GAP = 4.0
MIN_SONG = 12.0
EDGE_TALK = 2  # génériques : quelques secondes de voix non chantée entre deux morceaux (phrase parlée du générique)
LINE_SHARE = 0.4  # réplique chantée : au moins 40 % de sa durée dans une chanson
EDGE_EXTEND = 20.0  # génériques : prolongés jusqu'à la parole voisine (début chanté sans note tenue)
SPEECH_VOICED = 0.2  # fenêtre de parole : assez de voix…
SPEECH_SUNG = 0.15  # … et presque pas de notes tenues


def pitch_frames(x: np.ndarray, sr: int) -> tuple[np.ndarray, np.ndarray]:
    """(voisé, hauteur en demi-tons) pour chaque pas de 10 ms, par autocorrélation (70 à 500 Hz)."""
    hop, win = max(1, int(HOP_S * sr)), max(8, int(WIN_S * sr))
    n = max(0, (len(x) - win) // hop)
    voiced = np.zeros(n, dtype=bool)
    semis = np.zeros(n, dtype=np.float32)
    lo, hi = max(1, sr // 500), max(2, sr // 70)
    chunk = 3000  # 30 s à la fois : mémoire stable même pour un film
    base = np.arange(win)[None, :]
    for s in range(0, n, chunk):
        m = min(chunk, n - s)
        idx = base + hop * (s + np.arange(m))[:, None]
        f = x[idx].astype(np.float32)
        f -= f.mean(axis=1, keepdims=True)
        energy = np.sqrt((f ** 2).mean(axis=1))
        spec = np.fft.rfft(f, 2 * win, axis=1)
        ac = np.fft.irfft(np.abs(spec) ** 2, axis=1)[:, :win]
        k = lo + ac[:, lo:hi].argmax(axis=1)
        ok = (energy > 0.01) & (ac[np.arange(m), k] > 0.5 * np.maximum(ac[:, 0], 1e-12))
        voiced[s:s + m] = ok
        semis[s:s + m] = np.where(ok, 12.0 * np.log2(sr / k / 100.0), 0.0)
    return voiced, semis


def held_notes(voiced: np.ndarray, semis: np.ndarray) -> np.ndarray:
    """Pas qui appartiennent à une note tenue (hauteur stable pendant au moins 0,2 s)."""
    n = len(voiced)
    link = np.zeros(n, dtype=bool)
    if n > 1:
        link[1:] = voiced[1:] & voiced[:-1] & (np.abs(np.diff(semis)) < NOTE_STEP)
    held = np.zeros(n, dtype=bool)
    i = 0
    while i < n:
        if link[i]:
            j = i
            while j < n and link[j]:
                j += 1
            if j - i >= NOTE_FRAMES:
                held[max(0, i - 1):j] = True
            i = j
        else:
            i += 1
    return held


def find_in_signal(x: np.ndarray, sr: int) -> list[list[float]]:
    """Passages chantés [[début, fin], …] (secondes) d'une voix isolée."""
    voiced, semis = pitch_frames(x, sr)
    held = held_notes(voiced, semis)
    n = len(voiced)
    total = n * HOP_S
    if n < WINDOW:
        return []
    windows = []  # (début, fin, chanté, parole, bord)
    for s in range(0, n - WINDOW + 1, STEP):
        v = voiced[s:s + WINDOW]
        vr = float(v.mean())
        sung = float(held[s:s + WINDOW].sum()) / max(1, int(v.sum()))
        edge = s * HOP_S < EDGE * total or (s + WINDOW) * HOP_S > (1 - EDGE) * total
        is_song = sung >= SUNG and vr >= (VOICED_MIN_EDGE if edge else VOICED_MIN)
        speech = vr >= SPEECH_VOICED and sung < SPEECH_SUNG
        a = b = 0.0
        if is_song:
            notes = np.where(held[s:s + WINDOW])[0]
            a, b = (s + notes[0]) * HOP_S, (s + notes[-1] + 1) * HOP_S
        windows.append((s * HOP_S, (s + WINDOW) * HOP_S, is_song, speech, edge, a, b))
    regions: list[list] = []  # [début, fin, bord]
    for w0, w1, is_song, _speech, edge, a, b in windows:
        if not is_song:
            continue
        if regions and regions[-1][2] == edge:
            prev = regions[-1]
            gap = a - prev[1]
            limit = EDGE_GAP if edge else MID_GAP
            # pas de parole entre les deux morceaux (fenêtres entièrement dans l'intervalle)
            talk = sum(1 for ws, we, _s, sp, _e, _a, _b in windows if sp and ws >= prev[1] and we <= a)
            if gap <= limit and (gap <= MID_GAP or talk <= EDGE_TALK):
                prev[1] = max(prev[1], b)
                continue
        regions.append([a, b, edge])
    out = []
    for k, (a, b, edge) in enumerate(regions):
        # générique : le premier passage est prolongé vers le début de la vidéo, le dernier vers la fin, jusqu'à la
        # parole voisine et dans la limite fixée (début chanté sans note tenue, dernière note qui s'éteint)
        if edge and k == 0 and a < EDGE * total:
            before = [we for ws, we, _s, sp, _e, _a, _b in windows if sp and we <= a]
            a = max(a - EDGE_EXTEND, before[-1] if before else 0.0)
        if edge and k == len(regions) - 1 and b > (1 - EDGE) * total:
            after = [ws for ws, we, _s, sp, _e, _a, _b in windows if sp and ws >= b]
            b = min(b + EDGE_EXTEND, after[0] if after else total)
        if b - a >= MIN_SONG:
            out.append([round(float(a), 2), round(float(b), 2)])
    return out


def find_songs(voice_wav: str | Path) -> list[list[float]]:
    """Passages chantés d'un fichier de voix isolée (16 kHz de préférence)."""
    data, sr = audio.read_audio(voice_wav)
    if data.ndim > 1:
        data = data.mean(axis=1)
    return find_in_signal(np.asarray(data, dtype=np.float32), sr)


def overlap_share(start: float, end: float, regions: list[list[float]]) -> float:
    """Part d'un passage [start, end] comprise dans les passages chantés."""
    length = max(1e-6, end - start)
    inside = sum(max(0.0, min(end, float(b)) - max(start, float(a))) for a, b in regions)
    return min(1.0, inside / length)
