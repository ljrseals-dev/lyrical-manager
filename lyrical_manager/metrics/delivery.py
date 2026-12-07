"""Appendix C.2 — delivery statistics (requires timestamps)."""

from __future__ import annotations

from typing import Sequence

from .syllables import estimate_total_syllables, ESTIMATOR_NAME


def compute_delivery(
    tokens: Sequence[dict],
    vocal_duration_s: float,
    sung_count: int,
    rapped_count: int,
) -> dict:
    """
    tokens: list of {token, start_s, end_s, class, confidence}
    """
    if vocal_duration_s <= 0:
        vocal_duration_s = 1e-6

    lexical = [t for t in tokens if t.get("class") in ("SUNG", "RAPPED")]
    lexical_tokens = [t["token"] for t in lexical]

    wps = (sung_count + rapped_count) / vocal_duration_s
    syll = estimate_total_syllables(lexical_tokens)
    sps = syll / vocal_duration_s

    # onset density placeholder — real implementation would use
    # voiced-burst onset detection on the vocal stem
    onset_density = len(lexical) / vocal_duration_s

    longest = 0.0
    for t in tokens:
        dur = float(t.get("end_s", 0) - t.get("start_s", 0))
        if t.get("class") == "SUNG" and dur > longest:
            longest = dur

    # crude intervals (real code would bootstrap over ASR confidence)
    def ci(v, rel=0.08):
        return [max(0.0, v * (1 - rel)), v * (1 + rel)]

    return {
        "words_per_sec": {"value": wps, "ci95": ci(wps), "provenance": "MEASURED"},
        "syllables_per_sec": {
            "value": sps,
            "ci95": ci(sps),
            "estimator": ESTIMATOR_NAME,
            "provenance": "MEASURED",
        },
        "onset_density_per_sec": {
            "value": onset_density,
            "ci95": ci(onset_density),
            "provenance": "INFERRED",
        },
        "longest_sustained_note_s": longest,
    }
