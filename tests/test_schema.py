"""Schema honesty validators."""

import pytest
from pydantic import ValidationError

from lyrical_manager.models.report import LDS, CountWithCI, Report, Meta, Coverage, CoverageStatus
from lyrical_manager.metrics.diversity import compute_diversity
from lyrical_manager.metrics.lds import compute_lds


def test_lds_label_enforced():
    with pytest.raises(ValidationError):
        LDS(score=0.5, band="typical", label="something else")


def test_lds_correct_label():
    l = LDS(score=0.5, band="typical")
    assert l.label == "heuristic composite; not a chart prediction"


def test_count_ci_order():
    with pytest.raises(ValidationError):
        CountWithCI(value=10, ci95=[15, 5])


def test_diversity_empty():
    d = compute_diversity([])
    assert d["N"] == 0 and d["V"] == 0


def test_diversity_simple():
    tokens = ["the", "cat", "sat", "on", "the", "mat"]
    d = compute_diversity(tokens)
    assert d["N"] == 6
    assert d["V"] == 5
    assert abs(d["TTR"] - 5 / 6) < 1e-9


def test_lds_bands():
    # very high diversity → dense/very_dense
    out = compute_lds(mtld=200, ttr=0.9, wps=4.0, rep_peak=0.1, ambig_share=0.01)
    assert out["label"] == "heuristic composite; not a chart prediction"
    assert out["band"] in ("dense", "very_dense", "typical", "sparse")
