"""Appendix C.3 — repetition / self-similarity."""

from __future__ import annotations

from collections import Counter
from typing import Sequence

import numpy as np


def _ngram_vector(tokens: Sequence[str], n: int = 3) -> Counter:
    if len(tokens) < n:
        return Counter([" ".join(tokens)] if tokens else [])
    return Counter(
        " ".join(tokens[i : i + n]) for i in range(len(tokens) - n + 1)
    )


def _cosine(a: Counter, b: Counter) -> float:
    keys = set(a) | set(b)
    if not keys:
        return 0.0
    va = np.array([a.get(k, 0) for k in keys], dtype=float)
    vb = np.array([b.get(k, 0) for k in keys], dtype=float)
    na, nb = np.linalg.norm(va), np.linalg.norm(vb)
    if na == 0 or nb == 0:
        return 0.0
    return float(np.dot(va, vb) / (na * nb))


def compute_repetition(
    tokens: Sequence[dict],
    window_s: float = 4.0,
    sim_threshold: float = 0.8,
) -> dict:
    """
    tokens must carry start_s.
    Returns chorus_count, longest_repeat_run_s, self_similarity_peak.
    """
    if not tokens:
        return {
            "chorus_count": 0,
            "longest_repeat_run_s": 0.0,
            "self_similarity_peak": 0.0,
        }

    # bucket tokens into successive windows
    max_t = max(t.get("end_s", t.get("start_s", 0)) for t in tokens)
    n_windows = max(1, int(np.ceil(max_t / window_s)))
    windows: list[list[str]] = [[] for _ in range(n_windows)]
    for t in tokens:
        idx = min(int(t.get("start_s", 0) / window_s), n_windows - 1)
        windows[idx].append(t.get("token", "").lower())

    vectors = [_ngram_vector(w) for w in windows]
    n = len(vectors)
    peak = 0.0
    sim_matrix = np.zeros((n, n))
    for i in range(n):
        for j in range(i + 1, n):
            s = _cosine(vectors[i], vectors[j])
            sim_matrix[i, j] = sim_matrix[j, i] = s
            if s > peak:
                peak = s

    # chorus runs: contiguous windows with similarity > threshold to a seed
    chorus_count = 0
    longest_run = 0
    visited = set()
    for i in range(n):
        if i in visited:
            continue
        run = [i]
        for j in range(i + 1, n):
            if sim_matrix[i, j] >= sim_threshold:
                run.append(j)
                visited.add(j)
        if len(run) >= 2:
            chorus_count += 1
            run_len_s = (max(run) - min(run) + 1) * window_s
            if run_len_s > longest_run:
                longest_run = run_len_s

    return {
        "chorus_count": chorus_count,
        "longest_repeat_run_s": float(longest_run),
        "self_similarity_peak": float(peak),
    }
