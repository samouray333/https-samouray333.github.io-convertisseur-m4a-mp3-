"""Installation à la demande des moteurs neuronaux dans des environnements Python isolés (via uv)."""

from __future__ import annotations

import hashlib
import json
import logging
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import urllib.request
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable

from ... import paths
from ..ffmpeg import Cancelled, popen_kwargs

log = logging.getLogger(__name__)

LogCb = Callable[[str], None]

TORCH_INDEX = "https://download.pytorch.org/whl/{flavor}"


@dataclass
class GpuInfo:
    name: str
    compute_cap: float
    vram_gb: float

    @property
    def blackwell(self) -> bool:
        return self.compute_cap >= 12.0


@dataclass
class EngineSpec:
    id: str
    packages: list[str]
    torch_version: str | None = None  # None = pas de PyTorch
    torch_version_blackwell: str | None = None
    python: str = "3.11"
    pin_torch: bool = False  # force la version de torch installée (le paquet en exige une autre)
    downloads: list[tuple[str, str, str]] = field(default_factory=list)  # (adresse, fichier, empreinte SHA-256)
    nodeps: list[str] = field(default_factory=list)  # paquets installés sans leurs dépendances
    size_gpu: str = ""
    size_cpu: str = ""
    model_size: str = ""
    version: int = 1  # incrémenté si la recette d'installation change


SPECS: dict[str, EngineSpec] = {
    "xtts": EngineSpec(
        id="xtts",
        # transformers 5 a supprimé des fonctions utilisées par XTTS (isin_mps_friendly)
        packages=["coqui-tts==0.27.5", "transformers>=4.57,<5", "soundfile"],
        torch_version="2.8.0",
        torch_version_blackwell="2.8.0",
        size_gpu="≈ 5 Go", size_cpu="≈ 1,5 Go", model_size="1,8 Go",
    ),
    "chatterbox": EngineSpec(
        id="chatterbox",
        # le filigrane « perth » importe pkg_resources, retiré des versions récentes de setuptools
        packages=["chatterbox-tts==0.1.7", "setuptools<81", "soundfile"],
        torch_version="2.6.0",
        torch_version_blackwell="2.7.1",
        pin_torch=True,
        size_gpu="≈ 6 Go", size_cpu="≈ 2,5 Go", model_size="3 Go",
    ),
    "whisper": EngineSpec(
        id="whisper",
        packages=["faster-whisper==1.2.1", "soundfile"],
        size_gpu="≈ 0,4 Go", size_cpu="≈ 0,4 Go", model_size="0,15 Go",
    ),
    "rvc": EngineSpec(
        id="rvc",
        # le paquet « rvc » dépend de fairseq (compilation impossible sous Windows sans outils) : on n'en prend que
        # le code d'inférence, l'analyseur ContentVec étant chargé avec transformers
        packages=["transformers>=4.46,<5", "huggingface-hub", "faiss-cpu", "praat-parselmouth", "librosa",
                  "soundfile", "scipy", "tqdm"],
        nodeps=["rvc==0.3.5"],
        torch_version="2.6.0",
        torch_version_blackwell="2.7.1",
        pin_torch=True,
        size_gpu="≈ 5 Go", size_cpu="≈ 1,5 Go", model_size="0,6 Go",
    ),
    "analysis": EngineSpec(
        id="analysis",
        # séparation des voix (Demucs), empreintes vocales (speechbrain ECAPA), traduction Opus-MT (transformers)
        packages=["demucs==4.0.1", "speechbrain==1.0.3", "transformers>=4.46,<5", "sentencepiece", "sacremoses",
                  "soundfile"],
        torch_version="2.6.0",
        torch_version_blackwell="2.7.1",
        pin_torch=True,
        size_gpu="≈ 5 Go", size_cpu="≈ 1,2 Go", model_size="0,2 à 1 Go",
    ),
    "ocr": EngineSpec(
        id="ocr",
        # lecture des sous-titres incrustés : modèles PP-OCRv4 (Apache 2.0) fournis dans le paquet
        packages=["rapidocr_onnxruntime==1.4.4", "onnxruntime==1.31.1"],
        size_gpu="≈ 0,35 Go", size_cpu="≈ 0,35 Go", model_size="0,02 Go",
    ),
    "kokoro": EngineSpec(
        id="kokoro",
        packages=["kokoro-onnx==0.6.1", "soundfile"],
        downloads=[
            ("https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/kokoro-v1.0.onnx",
             "kokoro-v1.0.onnx", "7d5df8ecf7d4b1878015a32686053fd0eebe2bc377234608764cc0ef3636a6c5"),
            ("https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0/voices-v1.0.bin",
             "voices-v1.0.bin", "bca610b8308e8d99f32e6fe4197e7ec01679264efed0cac9140fe9c29f1fbf7d"),
        ],
        size_gpu="≈ 0,6 Go", size_cpu="≈ 0,6 Go", model_size="0,3 Go",
    ),
}


# ---------------------------------------------------------------------------------------
# Détection du matériel
# ---------------------------------------------------------------------------------------
_gpu_cache: list[GpuInfo] | None = None


def detect_gpus(refresh: bool = False) -> list[GpuInfo]:
    global _gpu_cache
    if _gpu_cache is not None and not refresh:
        return _gpu_cache
    gpus: list[GpuInfo] = []
    exe = shutil.which("nvidia-smi")
    if exe is None and paths.IS_WINDOWS:
        cand = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32" / "nvidia-smi.exe"
        exe = str(cand) if cand.exists() else None
    if exe:
        try:
            out = subprocess.run(
                [exe, "--query-gpu=name,compute_cap,memory.total", "--format=csv,noheader,nounits"],
                capture_output=True, text=True, timeout=15, **popen_kwargs(),
            ).stdout
            for line in out.strip().splitlines():
                parts = [p.strip() for p in line.split(",")]
                if len(parts) >= 3:
                    try:
                        gpus.append(GpuInfo(parts[0], float(parts[1]), round(float(parts[2]) / 1024, 1)))
                    except ValueError:
                        gpus.append(GpuInfo(parts[0], 0.0, 0.0))
        except Exception as exc:
            log.debug("nvidia-smi : %s", exc)
    _gpu_cache = gpus
    return gpus


def recommended_device() -> str:
    gpus = detect_gpus()
    return "cuda" if gpus and gpus[0].vram_gb >= 3.5 else "cpu"


# ---------------------------------------------------------------------------------------
# Emplacements
# ---------------------------------------------------------------------------------------
def engine_root(engine_id: str) -> Path:
    return paths.engines_dir() / engine_id


def env_dir(engine_id: str) -> Path:
    return engine_root(engine_id) / "env"


def env_python(engine_id: str) -> Path:
    d = env_dir(engine_id)
    return d / "Scripts" / "python.exe" if paths.IS_WINDOWS else d / "bin" / "python"


def model_dir(engine_id: str) -> Path:
    d = paths.models_dir() / engine_id
    d.mkdir(parents=True, exist_ok=True)
    return d


def marker_file(engine_id: str) -> Path:
    return engine_root(engine_id) / "installed.json"


def installed_info(engine_id: str) -> dict | None:
    m = marker_file(engine_id)
    if not m.exists() or not env_python(engine_id).exists():
        return None
    try:
        return json.loads(m.read_text(encoding="utf-8"))
    except Exception:
        return None


def is_installed(engine_id: str) -> bool:
    info = installed_info(engine_id)
    spec = SPECS.get(engine_id)
    return bool(info) and (spec is None or info.get("recipe", 1) >= spec.version)


def path_without_espeak(path: str) -> str:
    """Retire du PATH les dossiers qui contiennent eSpeak.

    Au démarrage, XTTS interroge le programme eSpeak s'il en trouve un, alors qu'il ne s'en sert pas : une
    installation d'eSpeak cassée sur l'ordinateur suffit à le faire planter.
    """
    system = os.path.normcase(os.environ.get("SystemRoot", "C:\\Windows"))
    keep = []
    for d in path.split(os.pathsep):
        has_espeak = d and any(os.path.isfile(os.path.join(d, name + ext)) for name in ("espeak-ng", "espeak")
                               for ext in ("", ".exe", ".com", ".bat", ".cmd"))
        if has_espeak and not os.path.normcase(d).startswith(system):
            continue
        keep.append(d)
    return os.pathsep.join(keep)


def models_marker(engine_id: str, worker: str = "") -> Path:
    # un marqueur par moteur chargé : deux moteurs d'un même environnement (Chatterbox, clonage rapide) n'utilisent
    # pas les mêmes modèles
    return engine_root(engine_id) / (f"modeles-ok-{worker}" if worker and worker != engine_id else "modeles-ok")


def models_cached(engine_id: str, worker: str = "") -> bool:
    """Le moteur a déjà été chargé une fois avec ses modèles : ils sont dans le cache local."""
    return models_marker(engine_id, worker).exists()


def mark_models_cached(engine_id: str, worker: str = "") -> None:
    try:
        models_marker(engine_id, worker).write_text(time.strftime("%Y-%m-%d %H:%M"), encoding="utf-8")
    except OSError:
        log.debug("Marqueur des modèles impossible à écrire", exc_info=True)


def worker_env(engine_id: str, offline: bool = False) -> dict[str, str]:
    """Variables d'environnement pour le processus du moteur (modèles rangés dans nos dossiers).

    ``offline`` : modèles déjà téléchargés, aucune vérification en ligne (un réseau lent ou filtré ne bloque plus
    le chargement) ; un modèle manquant fait redémarrer le moteur en ligne."""
    env = dict(os.environ)
    for k in ("PYTHONHOME", "PYTHONPATH", "VIRTUAL_ENV"):
        env.pop(k, None)
    env["PYTHONIOENCODING"] = "utf-8"
    env["PYTHONUNBUFFERED"] = "1"
    env["HF_HOME"] = str(paths.models_dir() / "huggingface")
    env["TORCH_HOME"] = str(paths.models_dir() / "torch")
    env["TTS_HOME"] = str(model_dir("xtts"))
    env["COQUI_TOS_AGREED"] = "1"
    env["TOKENIZERS_PARALLELISM"] = "false"
    env["HF_HUB_DISABLE_TELEMETRY"] = "1"
    env["GRADIO_ANALYTICS_ENABLED"] = "False"
    # délais réseau courts : un serveur qui ne répond pas ne fige plus le chargement d'un modèle
    env.setdefault("HF_HUB_ETAG_TIMEOUT", "10")
    env.setdefault("HF_HUB_DOWNLOAD_TIMEOUT", "60")
    if offline:
        env["HF_HUB_OFFLINE"] = "1"
        env["TRANSFORMERS_OFFLINE"] = "1"
    if engine_id == "xtts":
        env["PATH"] = path_without_espeak(env.get("PATH", ""))
    return env


def _uv_env() -> dict[str, str]:
    env = worker_env("uv")
    env["UV_CACHE_DIR"] = str(paths.data_dir() / "uv-cache")
    env["UV_PYTHON_INSTALL_DIR"] = str(paths.data_dir() / "python")
    env["UV_NO_PROGRESS"] = "1"
    env["UV_LINK_MODE"] = "copy"
    env["UV_HTTP_TIMEOUT"] = "300"
    return env


def uv_binary() -> str:
    uv = paths.find_tool("uv")
    if not uv:
        raise RuntimeError("L'outil d'installation « uv » est introuvable. Réinstallez Doublys.")
    return uv


# ---------------------------------------------------------------------------------------
# Installation
# ---------------------------------------------------------------------------------------
class InstallError(RuntimeError):
    pass


def _run(cmd: list[str], log_cb: LogCb, cancel: threading.Event | None, env: dict | None = None) -> None:
    log_cb("$ " + " ".join(Path(cmd[0]).name if i == 0 else c for i, c in enumerate(cmd)))
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                            errors="replace", env=env or _uv_env(), **popen_kwargs())
    assert proc.stdout is not None
    for line in proc.stdout:
        line = line.rstrip()
        if line:
            log_cb(line)
        if cancel is not None and cancel.is_set():
            proc.kill()
            proc.wait()
            raise Cancelled()
    proc.wait()
    if proc.returncode != 0:
        raise InstallError(f"La commande a échoué (code {proc.returncode}). Consultez le journal ci-dessus.")


def torch_flavor(device: str, gpu: GpuInfo | None) -> str:
    if device != "cuda":
        return "cpu"
    if gpu is not None and gpu.blackwell:
        return "cu128"
    return "cu126"


def download(url: str, dest: Path, log_cb: LogCb, cancel: threading.Event | None = None) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    tmp = dest.with_suffix(dest.suffix + ".part")
    req = urllib.request.Request(url, headers={"User-Agent": "Doublys"})
    with urllib.request.urlopen(req, timeout=60) as resp, open(tmp, "wb") as fh:
        total = int(resp.headers.get("Content-Length") or 0)
        done = 0
        last = 0.0
        while True:
            if cancel is not None and cancel.is_set():
                raise Cancelled()
            chunk = resp.read(1 << 20)
            if not chunk:
                break
            fh.write(chunk)
            done += len(chunk)
            if time.time() - last > 1.0:
                last = time.time()
                pct = f" ({done * 100 // total} %)" if total else ""
                log_cb(f"Téléchargement de {dest.name} : {done / 1e6:.0f} Mo{pct}")
    os.replace(tmp, dest)
    log_cb(f"{dest.name} téléchargé ({done / 1e6:.0f} Mo)")


def fetch_verified(url: str, target: Path, digest: str, log_cb: LogCb, cancel: threading.Event | None = None) -> Path:
    """Fichier de modèle téléchargé puis vérifié par son empreinte SHA-256 ; un fichier déjà présent mais abîmé
    est retéléchargé, un fichier qui ne correspond pas est supprimé et refusé."""
    if target.exists() and _sha256(target) != digest:
        log_cb(f"{target.name} abîmé ou incomplet : nouveau téléchargement…")
        target.unlink()
    if not target.exists():
        download(url, target, log_cb, cancel)
        if _sha256(target) != digest:
            target.unlink(missing_ok=True)
            raise RuntimeError(f"Le fichier {target.name} téléchargé ne correspond pas à l'empreinte attendue "
                               "(téléchargement corrompu ou fichier modifié). Réessayez l'installation.")
    return target


# Python de base des moteurs sous Windows, extrait dans un dossier ordinaire. Sinon, uv crée pour sa
# propre copie de Python un « lien de version » (jonction NTFS) que les versions récentes de Windows
# peuvent refuser de traverser (erreur 448 : « point de montage non approuvé »).
_PBS = "cpython-3.11.15+20260718-x86_64-pc-windows-msvc-install_only_stripped.tar.gz"
BASE_PYTHON_SHA256 = "a48c2dbe832319f61aa8557c9900caec70f7fed0cbee391a4c9ff9f98b50222d"
BASE_PYTHON_URLS = [
    f"https://github.com/astral-sh/python-build-standalone/releases/download/20260718/{_PBS.replace('+', '%2B')}",
    f"https://releases.astral.sh/github/python-build-standalone/releases/download/20260718/"
    f"{_PBS.replace('+', '%2B')}",
]


def base_python_dir() -> Path:
    return paths.data_dir() / "python-base" / "3.11"


def _sha256(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def _remove_links(folder: Path) -> None:
    """Supprime les jonctions laissées par uv (sans les traverser)."""
    try:
        entries = list(folder.iterdir())
    except OSError:
        return
    for entry in entries:
        try:
            if entry.is_symlink():
                entry.unlink()
            elif entry.is_junction():
                os.rmdir(entry)
        except OSError as exc:
            log.debug("Lien %s non supprimé : %s", entry, exc)


def ensure_base_python(log_cb: LogCb, cancel: threading.Event | None = None) -> Path:
    """Télécharge (une fois) Python 3.11 et renvoie le chemin de python.exe."""
    target = base_python_dir()
    exe = target / "python.exe"
    if exe.exists():
        return exe
    _remove_links(paths.data_dir() / "python")
    log_cb("Téléchargement de Python 3.11 (26 Mo, une seule fois)…")
    with tempfile.TemporaryDirectory(dir=str(paths.temp_dir())) as td:
        archive = Path(td) / "python.tar.gz"
        error: Exception | None = None
        for url in BASE_PYTHON_URLS:
            try:
                download(url, archive, log_cb, cancel)
                error = None
                break
            except Cancelled:
                raise
            except Exception as exc:
                error = exc
                log_cb(f"Source indisponible ({exc}), essai de la suivante…")
        if error is not None:
            raise InstallError(f"Impossible de télécharger Python : {error}. Vérifiez votre connexion Internet.")
        if _sha256(archive) != BASE_PYTHON_SHA256:
            raise InstallError("Le fichier Python téléchargé est incomplet ou altéré. Réessayez l'installation.")
        staging = Path(td) / "extrait"
        with tarfile.open(archive) as tf:
            tf.extractall(staging, filter="data")
        shutil.rmtree(target, ignore_errors=True)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(staging / "python"), str(target))
    log_cb("Python 3.11 prêt.")
    return exe


def constraints_for(engine_id: str) -> list[str]:
    """Versions figées du moteur (voir ``locks.py``), sans les paquets dont la recette impose déjà la version
    exacte (les plages de versions de la recette restent respectées : les versions figées en font partie)."""
    from .locks import ENGINE_LOCKS

    def norm(name: str) -> str:
        return re.sub(r"[-_.]+", "-", name).lower()

    spec = SPECS[engine_id]
    exact = {norm(p.split("==")[0]) for p in spec.packages if "==" in p}
    return [c for c in ENGINE_LOCKS.get(engine_id, []) if norm(c.split("==")[0]) not in exact]


def install_engine(engine_id: str, device: str = "auto", log_cb: LogCb = print,
                   cancel: threading.Event | None = None) -> dict:
    """Crée l'environnement du moteur et installe ses dépendances. Peut prendre plusieurs minutes."""
    spec = SPECS[engine_id]
    if device == "auto":
        device = recommended_device()
    gpus = detect_gpus()
    gpu = gpus[0] if gpus else None
    uv = uv_binary()
    root = engine_root(engine_id)
    root.mkdir(parents=True, exist_ok=True)
    venv = env_dir(engine_id)
    marker_file(engine_id).unlink(missing_ok=True)
    if venv.exists():
        log_cb("Suppression de l'ancienne installation…")
        shutil.rmtree(venv, ignore_errors=True)

    log_cb(f"Création de l'environnement Python {spec.python} pour « {engine_id} »…")
    if sys.platform == "win32":
        base = ensure_base_python(log_cb, cancel)
        _run([uv, "venv", "--python", str(base), "--python-preference", "only-system", "--no-python-downloads",
              "--seed", str(venv)], log_cb, cancel)
    else:
        _run([uv, "venv", "--python", spec.python, "--python-preference", "only-managed", "--seed", str(venv)],
             log_cb, cancel)
    py = str(env_python(engine_id))

    flavor = None
    torch_ver = None
    if spec.torch_version:
        flavor = torch_flavor(device, gpu)
        torch_ver = spec.torch_version_blackwell if flavor == "cu128" else spec.torch_version
        if flavor == "cu128" and engine_id == "chatterbox":
            log_cb("Carte graphique récente détectée (RTX 50xx) : PyTorch compatible sélectionné.")
        log_cb(f"Installation de PyTorch {torch_ver} ({'GPU ' + flavor if flavor != 'cpu' else 'processeur'})… "
               "(téléchargement volumineux, patience)")
        _run([uv, "pip", "install", "--python", py, f"torch=={torch_ver}", f"torchaudio=={torch_ver}",
              # avec uv, l'index « extra » est prioritaire : PyTorch vient donc de l'index CUDA/CPU officiel
              "--index-url", "https://pypi.org/simple", "--extra-index-url", TORCH_INDEX.format(flavor=flavor)],
             log_cb, cancel)

    log_cb("Installation du moteur de synthèse…")
    cmd = [uv, "pip", "install", "--python", py, *spec.packages]
    temps: list[Path] = []
    if spec.pin_torch and torch_ver:
        fd, name = tempfile.mkstemp(suffix=".txt", prefix="override-")
        os.close(fd)
        temps.append(Path(name))
        temps[-1].write_text(f"torch=={torch_ver}\ntorchaudio=={torch_ver}\n", encoding="utf-8")
        cmd += ["--override", str(temps[-1])]
    lock = constraints_for(engine_id)
    if lock:  # versions testées : une dépendance publiée entre-temps ne change rien
        fd, name = tempfile.mkstemp(suffix=".txt", prefix="versions-")
        os.close(fd)
        temps.append(Path(name))
        temps[-1].write_text("\n".join(lock) + "\n", encoding="utf-8")
        cmd += ["--constraint", str(temps[-1])]
    try:
        _run(cmd, log_cb, cancel)
    finally:
        for t in temps:
            t.unlink(missing_ok=True)

    if spec.nodeps:
        _run([uv, "pip", "install", "--python", py, "--no-deps", *spec.nodeps], log_cb, cancel)

    for url, name, digest in spec.downloads:
        fetch_verified(url, model_dir(engine_id) / name, digest, log_cb, cancel)

    log_cb("Vérification de l'installation…")
    check = {"xtts": "import TTS, torch; print('torch', torch.__version__, 'cuda', torch.cuda.is_available())",
             "chatterbox": "import chatterbox, perth, torch; assert perth.PerthImplicitWatermarker is not None, "
                           "'module perth incomplet'; print('torch', torch.__version__, 'cuda', torch.cuda.is_available())",
             "kokoro": "import kokoro_onnx, onnxruntime; print('onnxruntime', onnxruntime.__version__)",
             "whisper": "import faster_whisper, ctranslate2; print('ctranslate2', ctranslate2.__version__)",
             "ocr": "import numpy, onnxruntime; from rapidocr_onnxruntime import RapidOCR; RapidOCR(); "
                    "print('onnxruntime', onnxruntime.__version__)",
             "analysis": "import torch, demucs, speechbrain, transformers, sentencepiece; "
                         "from demucs.apply import apply_model; from speechbrain.inference.speaker import "
                         "EncoderClassifier; print('torch', torch.__version__, 'cuda', torch.cuda.is_available())",
             "rvc": "import torch, transformers, faiss, parselmouth; "
                    "from rvc.lib.infer_pack.models import SynthesizerTrnMs768NSFsid; from rvc.lib.rmvpe import RMVPE; "
                    "print('torch', torch.__version__, 'cuda', torch.cuda.is_available())"}[engine_id]
    _run([py, "-c", check], log_cb, cancel, env=worker_env(engine_id))

    info = {"engine": engine_id, "device": device, "flavor": flavor, "torch": torch_ver, "recipe": spec.version,
            "gpu": gpu.name if gpu else None, "date": time.strftime("%Y-%m-%d %H:%M")}
    marker_file(engine_id).write_text(json.dumps(info, indent=2), encoding="utf-8")
    log_cb("Installation terminée ✔")
    return info


def uninstall_engine(engine_id: str, remove_models: bool = True) -> None:
    shutil.rmtree(engine_root(engine_id), ignore_errors=True)
    if remove_models:
        shutil.rmtree(paths.models_dir() / engine_id, ignore_errors=True)


def disk_usage(path: Path) -> int:
    total = 0
    if path.exists():
        for f in path.rglob("*"):
            try:
                if f.is_file():
                    total += f.stat().st_size
            except OSError:
                pass
    return total
