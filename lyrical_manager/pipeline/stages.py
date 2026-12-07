"""S1–S4 stage stubs. Replace bodies with real Demucs / Whisper / pitch analysis."""

from __future__ import annotations

import logging
from pathlib import Path
from typing import Any, Optional

import numpy as np

from lyrical_manager.config.defaults import NON_LEXICAL_WHITELIST

logger = logging.getLogger(__name__)


def s1_ingest(audio_path: str | Path) -> dict[str, Any]:
    """
    Decode to mono 22.05 kHz float32. Record duration, sample rate, LUFS.
    Stub: returns synthetic metadata if real decode libraries are missing.
    """
    audio_path = Path(audio_path)
    if not audio_path.exists():
        raise FileNotFoundError(f"Audio not found: {audio_path}")

    try:
        import soundfile as sf
        import librosa

        y, sr = librosa.load(str(audio_path), sr=22050, mono=True)
        duration = float(len(y) / sr)
        # crude LUFS proxy (real code would use pyloudnorm)
        lufs = float(20 * np.log10(np.sqrt(np.mean(y ** 2)) + 1e-12) - 0.691)
        return {
            "waveform": y,
            "sr": sr,
            "duration_s": duration,
            "lufs": lufs,
            "path": str(audio_path),
            "provenance": "MEASURED",
        }
    except Exception as e:
        logger.warning("Real decode failed (%s); using synthetic placeholder", e)
        # synthetic 30 s silence-ish
        sr = 22050
        duration = 30.0
        y = np.zeros(int(sr * duration), dtype=np.float32)
        return {
            "waveform": y,
            "sr": sr,
            "duration_s": duration,
            "lufs": -20.0,
            "path": str(audio_path),
            "provenance": "INFERRED",
            "warning": f"Decode fallback: {e}",
        }


def s2_separate(ingest: dict) -> dict[str, Any]:
    """
    Isolate vocal stem (Demucs-class). Record model + vocal energy ratio.
    Stub returns the original waveform as 'vocal'.
    """
    y = ingest["waveform"]
    # placeholder energy ratio
    vocal_energy_ratio = 0.45
    status_flag = None
    if vocal_energy_ratio < 0.20:
        status_flag = "ASR_UNRELIABLE"

    return {
        "vocal_waveform": y,
        "sr": ingest["sr"],
        "vocal_energy_ratio": vocal_energy_ratio,
        "model": "demucs-htdemucs (stub)",
        "status_flag": status_flag,
        "provenance": "INFERRED",
    }


def s3_transcribe(separated: dict, language: Optional[str] = None) -> list[dict]:
    """
    ASR with word-level timestamps + confidence (Whisper-class).
    Stub emits a short synthetic transcript so the rest of the pipeline runs.
    """
    # Synthetic tokens for demonstration / unit tests
    demo = [
        ("yeah", 0.5, 0.8, 0.92, "VOCALIZED"),
        ("i", 1.0, 1.15, 0.95, "SUNG"),
        ("see", 1.2, 1.5, 0.91, "SUNG"),
        ("the", 1.55, 1.7, 0.88, "SUNG"),
        ("light", 1.75, 2.3, 0.90, "SUNG"),
        ("coming", 2.4, 2.9, 0.87, "SUNG"),
        ("down", 3.0, 3.5, 0.89, "SUNG"),
        ("on", 3.6, 3.75, 0.93, "RAPPED"),
        ("me", 3.8, 4.1, 0.94, "RAPPED"),
        ("oh", 4.5, 5.2, 0.85, "VOCALIZED"),
        ("la", 5.3, 5.6, 0.80, "VOCALIZED"),
        ("la", 5.7, 6.0, 0.82, "VOCALIZED"),
        ("keep", 6.5, 6.8, 0.91, "RAPPED"),
        ("pushing", 6.9, 7.4, 0.88, "RAPPED"),
        ("forward", 7.5, 8.1, 0.90, "RAPPED"),
        ("never", 8.2, 8.6, 0.92, "RAPPED"),
        ("look", 8.7, 9.0, 0.93, "RAPPED"),
        ("back", 9.1, 9.5, 0.91, "RAPPED"),
    ]
    tokens = []
    for tok, start, end, conf, cls in demo:
        tokens.append(
            {
                "token": tok,
                "start_s": start,
                "end_s": end,
                "confidence": conf,
                "class": cls,  # pre-filled for stub; real code classifies in S4
            }
        )
    return tokens


def s4_classify(tokens: list[dict], vocal_waveform=None, sr: int = 22050) -> list[dict]:
    """
    Classify each token into SUNG / RAPPED / VOCALIZED / AMBIGUOUS.
    Uses whitelist + simple duration heuristics when class not already set.
    Real implementation would use onset density + pitch variance.
    """
    classified = []
    for t in tokens:
        tok = t["token"].lower().strip(".,!?;:\"'")
        duration = float(t.get("end_s", 0) - t.get("start_s", 0))
        existing = t.get("class")

        if existing in ("SUNG", "RAPPED", "VOCALIZED", "AMBIGUOUS"):
            cls = existing
        elif tok in NON_LEXICAL_WHITELIST:
            cls = "VOCALIZED"
        elif duration > 0.8:
            # elongated → likely vocalized or sung; default AMBIGUOUS without pitch
            cls = "AMBIGUOUS"
        else:
            cls = "AMBIGUOUS"  # never silently assign SUNG

        out = dict(t)
        out["class"] = cls
        out["token"] = tok
        classified.append(out)
    return classified
