"""Appendix B defaults + Appendix D palette (Okabe-Ito, fixed semantic roles)."""

from __future__ import annotations

DEFAULT_CONFIG = {
    "pipeline": {
        "asr_model": "whisper-large-v3",
        "separator": "demucs-htdemucs",
        "confidence_floor": 0.0,
        "ambiguous_policy": "exclude_from_sung_and_rap",
    },
    "gates": {
        "min_ttr": 0.45,
        "min_ndw100": 60,
        "max_maas_a2": 0.15,
        "ll_threshold": 10.83,
    },
    "zipf": {"alpha": 1.0, "beta": 2.7, "fit": "MLE"},
    "bootstrap": {"n_resamples": 2000, "ci": 0.95},
}

# Okabe-Ito, fixed per semantic role — never cycle
PALETTE = {
    "sung": "#56B4E9",          # sky blue
    "rapped": "#E69F00",        # orange
    "vocalized": "#009E73",     # green
    "ambiguous": "#CC79A7",     # pink (hatched on panel 6)
    "diversity": "#0072B2",     # blue
    "repetition": "#D55E00",    # vermillion
    "keyness_pos": "#0072B2",   # blue
    "keyness_neg": "#D55E00",   # vermillion
    "score": "#F0E442",         # yellow
    "background": "#FFFFFF",
    "text": "#000000",
    "muted": "#666666",
    "header_ok": "#009E73",
    "header_provisional": "#E69F00",
    "header_unreliable": "#D55E00",
}

PANEL_TITLES = {
    1: "Unique words V",
    2: "TTR vs gate",
    3: "Delivery density (words/s)",
    4: "Vocabulary growth (cumulative types)",
    5: "Frequency spectrum (Zipf–Mandelbrot)",
    6: "What is vocalized",
    7: "Repetition heatmap",
    8: "Characteristic words",
    9: "Scorecard (LDS)",
}

# Appendix A — non-lexical whitelist
NON_LEXICAL_WHITELIST = frozenset(
    {
        "oh", "ooh", "ohh", "ah", "ahh", "yeah", "yea", "yeh",
        "la", "na", "nah", "hey", "whoa", "woah", "mmm", "hmm",
        "uh", "uh-huh", "ay", "ayy", "eh", "eh-eh", "da", "dum",
        "doo", "sha", "shh",
    }
)
