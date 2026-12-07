"""Appendix C.5 — Lexical Delivery Score (heuristic composite)."""

from __future__ import annotations

import math
from typing import Optional


def _logistic(x: float) -> float:
    return 1.0 / (1.0 + math.exp(-x))


def _standardize(value: float, mean: float, std: float) -> float:
    if std <= 0:
        return 0.0
    return (value - mean) / std


# Documented default distributions when no reference corpus is available.
# These are illustrative placeholders; replace with empirical priors.
DEFAULT_PRIORS = {
    "MTLD": (80.0, 40.0),
    "TTR": (0.55, 0.12),
    "WPS": (2.5, 1.0),
    "rep": (0.4, 0.2),      # self_similarity_peak
    "ambig": (0.1, 0.08),
}


def compute_lds(
    mtld: float,
    ttr: float,
    wps: float,
    rep_peak: float,
    ambig_share: float,
    priors: Optional[dict] = None,
) -> dict:
    """
    LDS = σ(0.4·MTLD̃ + 0.3·TTR̃ + 0.2·WPS̃ − 0.2·rep̃ − 0.1·ambig̃)

    Always returns the required disclaimer label.
    """
    priors = priors or DEFAULT_PRIORS

    mtld_z = _standardize(mtld, *priors["MTLD"])
    ttr_z = _standardize(ttr, *priors["TTR"])
    wps_z = _standardize(wps, *priors["WPS"])
    rep_z = _standardize(rep_peak, *priors["rep"])
    ambig_z = _standardize(ambig_share, *priors["ambig"])

    linear = (
        0.4 * mtld_z
        + 0.3 * ttr_z
        + 0.2 * wps_z
        - 0.2 * rep_z
        - 0.1 * ambig_z
    )
    score = _logistic(linear)

    if score < 0.35:
        band = "sparse"
    elif score < 0.55:
        band = "typical"
    elif score < 0.75:
        band = "dense"
    else:
        band = "very_dense"

    return {
        "score": score,
        "band": band,
        "label": "heuristic composite; not a chart prediction",
        "weights": {
            "MTLD": 0.4,
            "TTR": 0.3,
            "WPS": 0.2,
            "rep": -0.2,
            "ambig": -0.1,
        },
    }
