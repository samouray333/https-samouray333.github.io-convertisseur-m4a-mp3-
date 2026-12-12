"""Doublys 1.3.1 : corrections trouvées sur un vrai épisode (chansons gardées en VO, crédits de fansub, personne
sans parole nette, chemins relatifs)."""

import numpy as np

from doublys.core import ocr, songs, speakers
from doublys.core.models import Line
from tests.conftest import needs_ffmpeg

SR = 16000


def _sung(seconds: float, rng: np.random.Generator) -> np.ndarray:
    """Mélodie : notes tenues de 0,4 à 0,8 s, hauteurs prises dans une gamme."""
    out, t = [], 0.0
    while t < seconds:
        d = float(rng.uniform(0.4, 0.8))
        f = 220.0 * 2 ** (int(rng.integers(0, 8)) / 12)
        x = np.arange(int(d * SR)) / SR
        note = 0.3 * np.sin(2 * np.pi * f * x) + 0.1 * np.sin(4 * np.pi * f * x)
        out.append(note.astype(np.float32))
        t += d
    return np.concatenate(out)[: int(seconds * SR)]


def _speech(seconds: float, rng: np.random.Generator) -> np.ndarray:
    """Parole simplifiée : syllabes courtes dont la hauteur glisse, séparées de silences."""
    out, t = [], 0.0
    while t < seconds:
        d = float(rng.uniform(0.08, 0.18))
        f0 = float(rng.uniform(110, 180))
        x = np.arange(int(d * SR)) / SR
        f = f0 * (1 + 0.6 * x / d)  # glissement de hauteur
        syl = 0.3 * np.sin(2 * np.pi * np.cumsum(f) / SR)
        gap = np.zeros(int(float(rng.uniform(0.05, 0.25)) * SR), dtype=np.float32)
        out += [syl.astype(np.float32), gap]
        t += d + len(gap) / SR
    return np.concatenate(out)[: int(seconds * SR)]


def test_song_is_found_and_dialogue_is_not():
    rng = np.random.default_rng(1)
    # générique chanté (40 s), dialogue (3 min), chanson entendue dans l'épisode (20 s), dialogue (2 min)
    x = np.concatenate([_sung(40, rng), _speech(180, rng), _sung(20, rng), _speech(120, rng)])
    regions = songs.find_in_signal(x, SR)
    assert len(regions) == 2, regions
    (a0, b0), (a1, b1) = regions
    assert a0 <= 1.0 and 36.0 <= b0 <= 44.0
    assert 218.0 <= a1 <= 224.0 and 236.0 <= b1 <= 244.0
    assert songs.overlap_share(10, 12, regions) == 1.0
    assert songs.overlap_share(100, 102, regions) == 0.0


def test_short_held_shout_is_not_a_song():
    rng = np.random.default_rng(2)
    x = np.concatenate([_speech(200, rng), _sung(6, rng), _speech(200, rng)])  # « Daaa ! » tenu 6 s
    assert songs.find_in_signal(x, SR) == []


def test_dialogue_between_two_song_parts_stays_dubbed():
    rng = np.random.default_rng(3)
    # générique, dialogue de 25 s, chanson : le dialogue entre les deux ne doit pas être avalé
    x = np.concatenate([_sung(60, rng), _speech(25, rng), _sung(20, rng), _speech(500, rng)])
    regions = songs.find_in_signal(x, SR)
    assert regions and all(songs.overlap_share(65, 80, [r]) < songs.LINE_SHARE for r in regions)


def test_fansub_credits_are_dropped():
    seg = ocr.Segment(10.0, 12.0, names=["a", "b"])
    texts = {"a": ["Timer/Translator/DVD Provider: takenoko", 0.95], "b": ["QC: Spinel, Sun", 0.9]}
    cues, dropped = ocr.build_cues([seg], texts, 600.0)
    assert cues == [] and dropped and "équipe" in dropped[0]["reason"]
    seg2 = ocr.Segment(20.0, 22.0, names=["c"])
    cues, _ = ocr.build_cues([seg2], {"c": ["The translator said hello.", 0.98]}, 600.0)
    assert len(cues) == 1


def test_lines_kept_in_original_do_not_create_people():
    a = [1.0, 0.0, 0.0]
    b = [0.0, 1.0, 0.0]
    singer = [0.0, 0.0, 1.0]
    lines = [Line(0, 2, "hi"), Line(3, 5, "yo"), Line(6, 8, "la la", no_dub=True), Line(9, 11, "la", no_dub=True),
             Line(12, 14, "ok")]
    emb = {lines[0].id: a, lines[1].id: b, lines[2].id: singer, lines[3].id: singer, lines[4].id: a}
    people = speakers.assign_people(lines, emb, threshold=0.5, min_seconds=1.0)
    assert len(people) == 2  # la chanteuse ne devient pas une personne à doubler
    assert all(ln.person_id for ln in lines)


@needs_ffmpeg
def test_project_paths_are_absolute(tmp_path, monkeypatch, test_video):
    from doublys.core import project as project_io

    monkeypatch.chdir(tmp_path)
    pr = project_io.create_project(test_video, "projets", "Essai")
    assert project_io.work_dir(pr).is_absolute()
