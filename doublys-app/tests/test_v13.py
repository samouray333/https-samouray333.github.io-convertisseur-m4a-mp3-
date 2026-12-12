"""Doublys 1.3 : prononciation des noms japonais, personnes aux voix proches, versions figées des moteurs."""

import pytest

from doublys.core import glossary, speakers
from doublys.core.models import Line, Person, Project
from tests.conftest import needs_ffmpeg


# -- prononciation des noms japonais -----------------------------------------------------------
@pytest.mark.parametrize("word,spoken", [
    ("Geki", "Guéki"), ("Goushi", "Gôchi"), ("Dan", "Dane"), ("Boi", "Boï"), ("Burai", "Bouraï"),
    ("Daizyujin", "Daïdjoudjine"), ("Zyusouken", "Djoussôkéne"), ("Masaru", "Massarou"), ("Henshin", "Hénchine"),
])
def test_french_pronunciation_of_romaji(word, spoken):
    assert glossary.is_romaji(word)
    assert glossary.french_pronunciation(word) == spoken


@pytest.mark.parametrize("word", ["Zyuranger", "Dragonranger", "Ultraman", "Bandora's", "Go"])
def test_english_words_are_left_alone(word):
    assert glossary.french_pronunciation(word) == word


def test_glossary_gets_pronunciations_but_keeps_choices():
    entries, added = glossary.with_pronunciations([["Geki"], ["Red Ranger", "Ranger Rouge"],
                                                   ["Daizyujin", "Daizyujin", "Daïzyoudjine"], ["Bandora"]])
    assert added == 1
    assert entries[0] == ["Geki", "Geki", "Guéki"]
    assert entries[1] == ["Red Ranger", "Ranger Rouge"]  # pas japonais : inchangé
    assert entries[2][2] == "Daïzyoudjine"  # prononciation déjà choisie : gardée
    assert entries[3] == ["Bandora"]  # se prononce déjà bien


def test_pronunciation_change_redoes_only_concerned_lines():
    from doublys.core import pipeline

    pr = Project()
    with_name = Line(0, 1, "Geki!", "Geki, attention !")
    without = Line(2, 3, "Run!", "Cours !")
    k1, k2 = (pipeline._line_key(pr, ln, 1.0, "v") for ln in (with_name, without))
    pr.settings.glossary = [["Geki", "Geki", "Guéki"]]
    assert pipeline._line_key(pr, with_name, 1.0, "v") != k1
    assert pipeline._line_key(pr, without, 1.0, "v") == k2


# -- personnes aux voix proches ------------------------------------------------------------------
def _people_project():
    pr = Project()
    a = Person(name="Geki", gender="M", pitch_hz=130.0, embedding=[1.0, 0.1, 0.0])
    b = Person(name="P3", gender="M", pitch_hz=140.0, embedding=[0.95, 0.25, 0.05])  # même voix, criée
    c = Person(name="Mei", gender="F", pitch_hz=230.0, embedding=[0.9, 0.3, 0.1])  # proche mais femme nette
    d = Person(name="Dan", gender="M", pitch_hz=110.0, embedding=[0.0, 0.2, 1.0])
    pr.people = [a, b, c, d]
    pr.lines = [Line(0, 5, person_id=a.id), Line(6, 7, person_id=b.id), Line(8, 10, person_id=c.id),
                Line(11, 13, person_id=d.id)]
    return pr, a, b, c, d


def test_similar_people_found_and_ignored():
    pr, a, b, _c, _d = _people_project()
    pairs = speakers.similar_people(pr.people, pr.lines)
    assert [(k.name, x.name) for k, x, _dist in pairs] == [("Geki", "P3")]  # Mei : femme ; Dan : voix lointaine
    pr.distinct.append([a.id, b.id])
    assert speakers.similar_people(pr.people, pr.lines, pr.distinct) == []
    assert Project.from_dict(pr.to_dict()).distinct == [[a.id, b.id]]


def test_merge_people_moves_lines():
    pr, a, b, _c, _d = _people_project()
    pr.mark_step("dub")
    assert speakers.merge_people(pr, b.id, a.id) == 1
    assert b not in pr.people and all(ln.person_id != b.id for ln in pr.lines) and not pr.step_done("dub")


@needs_ffmpeg
def test_similar_banner_on_people_page(tmp_path, test_video, fakes):
    pytest.importorskip("PySide6.QtWidgets")
    from PySide6.QtWidgets import QApplication

    from doublys.core import pipeline
    from doublys.core import project as project_io
    from doublys.ui.main_window import MainWindow

    app = QApplication.instance() or QApplication([])
    pr = project_io.create_project(test_video, tmp_path / "p", "Essai")
    pr.settings.use_subtitles = False
    for step in ("extract", "subtitles", "separate", "transcribe", "segment", "speakers"):
        pipeline.run_step(pr, step, pipeline.Job())
    assert len(pr.people) == 2
    pr.people[1].embedding = list(pr.people[0].embedding)  # même empreinte : même personne
    pr.people[1].gender = pr.people[0].gender
    win = MainWindow()
    win.ctx.set_project(pr)
    win.show_page("people")
    app.processEvents()
    page = win.pages["people"]
    assert not page.similar_card.isHidden()
    keep, drop, _d = speakers.similar_people(pr.people, pr.lines)[0]
    page._merge_similar(keep, drop)
    app.processEvents()
    assert len(pr.people) == 1 and page.similar_card.isHidden()
    win.ctx.dirty = False
    win.close()


# -- versions figées des moteurs ----------------------------------------------------------------
def test_engine_locks_are_consistent():
    import re

    from doublys.core.engines import installer
    from doublys.core.engines.locks import ENGINE_LOCKS

    for engine, lock in ENGINE_LOCKS.items():
        names = [c.split("==")[0] for c in lock]
        assert len(names) == len(set(names)), engine  # un paquet, une version
        assert all(re.fullmatch(r"[a-z0-9][a-z0-9._-]*==[0-9][^\s]*", c) for c in lock), engine
        assert not {"torch", "torchaudio", "pip", "setuptools"} & set(names)  # figés autrement
        assert engine in installer.SPECS
    analysis = installer.constraints_for("analysis")
    assert any(c.startswith("transformers==4.") for c in analysis)  # dans la plage de la recette (<5)
    assert not any(c.startswith(("demucs==", "speechbrain==")) for c in analysis)  # version exacte déjà imposée
    assert installer.constraints_for("xtts") == []  # moteur non testé en CI : pas de versions figées
