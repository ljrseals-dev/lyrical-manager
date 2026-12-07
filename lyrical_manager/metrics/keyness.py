"""Appendix C.4 — two-corpus log-likelihood keyness."""

from __future__ import annotations

import math
from collections import Counter
from typing import Optional, Sequence


def _ll(a: float, b: float, c: float, d: float) -> float:
    """
    a = freq in target, b = freq in reference,
    c = total target tokens, d = total reference tokens.
    """
    if a == 0 and b == 0:
        return 0.0
    E_a = c * (a + b) / (c + d) if (c + d) else 0
    E_b = d * (a + b) / (c + d) if (c + d) else 0
    ll = 0.0
    if a > 0 and E_a > 0:
        ll += a * math.log(a / E_a)
    if b > 0 and E_b > 0:
        ll += b * math.log(b / E_b)
    return 2 * ll


def compute_keyness(
    target_tokens: Sequence[str],
    reference_freq: Optional[dict[str, int]] = None,
    reference_N: Optional[int] = None,
    ll_threshold: float = 10.83,
    top_k: int = 5,
) -> tuple[Optional[list[dict]], Optional[str]]:
    """
    Returns (list of keyness items, reason-if-null).
    Refuses if no independent reference corpus is supplied.
    """
    if reference_freq is None or reference_N is None:
        return None, "No independent reference corpus supplied; keyness panel skipped."

    target = [t.lower() for t in target_tokens]
    target_freq = Counter(target)
    c = len(target)
    d = reference_N

    if c == 0 or d == 0:
        return None, "Empty target or reference."

    items = []
    for word, a in target_freq.items():
        b = reference_freq.get(word, 0)
        ll = _ll(a, b, c, d)
        if ll > ll_threshold:
            # direction: over- or under-represented relative to expected
            E_a = c * (a + b) / (c + d)
            direction = "pos" if a > E_a else "neg"
            # approximate p from chi-square (1 df); coarse
            p = math.exp(-ll / 2)  # very rough
            items.append({"word": word, "LL": ll, "p": p, "direction": direction})

    items.sort(key=lambda x: -x["LL"])
    # keep top_k pos and top_k neg
    pos = [i for i in items if i["direction"] == "pos"][:top_k]
    neg = [i for i in items if i["direction"] == "neg"][:top_k]
    return pos + neg, None
