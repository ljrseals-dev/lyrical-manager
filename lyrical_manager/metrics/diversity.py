"""Appendix C.1 — counts and diversity measures."""

from __future__ import annotations

import math
from collections import Counter
from typing import Sequence

import numpy as np
from scipy.optimize import minimize


def _mattr(tokens: Sequence[str], window: int = 50) -> float:
    if len(tokens) < window:
        return len(set(tokens)) / max(len(tokens), 1)
    ttrs = []
    for i in range(len(tokens) - window + 1):
        chunk = tokens[i : i + window]
        ttrs.append(len(set(chunk)) / window)
    return float(np.mean(ttrs))


def _mtld(tokens: Sequence[str], threshold: float = 0.72) -> float:
    """Moving-average type-token ratio length (simplified)."""
    if not tokens:
        return 0.0
    factors = 0.0
    types: set[str] = set()
    token_count = 0
    for tok in tokens:
        types.add(tok)
        token_count += 1
        ttr = len(types) / token_count
        if ttr <= threshold:
            factors += 1
            types = set()
            token_count = 0
    # residual
    if token_count > 0:
        ttr = len(types) / token_count
        factors += (1 - ttr) / (1 - threshold) if ttr < 1 else 0
    return len(tokens) / max(factors, 1e-9)


def _yule_k(freq: Counter) -> float:
    N = sum(freq.values())
    if N == 0:
        return 0.0
    sum_r2_fr = sum(r * r * fr for r, fr in Counter(freq.values()).items())
    return 1e4 * (sum_r2_fr - N) / (N * N)


def _zipf_mandelbrot_mle(ranks: np.ndarray, freqs: np.ndarray) -> tuple[float, float, float]:
    """
    Fit Zipf–Mandelbrot P(r) ∝ (r + β)^(-α) by MLE on observed rank frequencies.
    Never OLS on log-log.
    """
    freqs = freqs.astype(float)
    total = freqs.sum()
    if total == 0 or len(ranks) < 2:
        return 1.0, 2.7, 0.0

    def nll(params):
        alpha, beta = params
        if alpha <= 0 or beta <= -1:
            return 1e12
        unnorm = (ranks + beta) ** (-alpha)
        Z = unnorm.sum()
        if Z <= 0 or not np.isfinite(Z):
            return 1e12
        p = unnorm / Z
        # multinomial log-likelihood
        return -np.sum(freqs * np.log(np.clip(p, 1e-300, 1.0)))

    res = minimize(nll, x0=[1.0, 2.7], method="Nelder-Mead")
    alpha_hat, beta_hat = res.x
    loglik = -res.fun
    return float(alpha_hat), float(beta_hat), float(loglik)


def compute_diversity(tokens: Sequence[str]) -> dict:
    """
    Returns the full diversity block (Appendix C.1).
    tokens should already be the lexical tokens (sung + rapped), lower-cased, etc.
    """
    tokens = [t.lower() for t in tokens if t]
    N = len(tokens)
    if N == 0:
        return {
            "N": 0,
            "V": 0,
            "TTR": 0.0,
            "MATTR50": 0.0,
            "MTLD": 0.0,
            "Maas_a2": 0.0,
            "Herdan_C": 0.0,
            "Yule_K": 0.0,
            "hapax_ratio": 0.0,
            "zipf": {"alpha": 1.0, "beta": 2.7, "loglik": 0.0, "fit_method": "MLE"},
        }

    freq = Counter(tokens)
    V = len(freq)
    TTR = V / N
    MATTR50 = _mattr(tokens, 50)
    MTLD = _mtld(tokens)
    logN = math.log(N)
    logV = math.log(V) if V > 0 else 0.0
    Maas_a2 = (logN - logV) / (logN ** 2) if logN > 0 else 0.0
    Herdan_C = logV / logN if logN > 0 else 0.0
    Yule_K = _yule_k(freq)
    hapax = sum(1 for c in freq.values() if c == 1)
    hapax_ratio = hapax / V if V else 0.0

    # rank-frequency for Zipf–Mandelbrot
    ranks = np.arange(1, V + 1)
    freqs = np.array(sorted(freq.values(), reverse=True))
    alpha, beta, loglik = _zipf_mandelbrot_mle(ranks, freqs)

    return {
        "N": N,
        "V": V,
        "TTR": TTR,
        "MATTR50": MATTR50,
        "MTLD": MTLD,
        "Maas_a2": Maas_a2,
        "Herdan_C": Herdan_C,
        "Yule_K": Yule_K,
        "hapax_ratio": hapax_ratio,
        "zipf": {
            "alpha": alpha,
            "beta": beta,
            "loglik": loglik,
            "fit_method": "MLE",
        },
    }
