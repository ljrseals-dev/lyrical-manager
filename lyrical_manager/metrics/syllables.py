"""Vowel-group heuristic for syllable estimation (reported by name)."""

from __future__ import annotations

import re

VOWEL_GROUP = re.compile(r"[aeiouy]+", re.IGNORECASE)

ESTIMATOR_NAME = "vowel-group"


def estimate_syllables(token: str) -> int:
    """
    Rough syllable count via consecutive vowel groups.
    Not exact; the pipeline always reports the estimator name.
    """
    token = token.strip()
    if not token:
        return 0
    groups = VOWEL_GROUP.findall(token)
    n = len(groups)
    # Silent-e adjustment (very crude)
    if token.lower().endswith("e") and n > 1:
        n -= 1
    return max(1, n) if any(c.isalpha() for c in token) else 0


def estimate_total_syllables(tokens: list[str]) -> int:
    return sum(estimate_syllables(t) for t in tokens)
