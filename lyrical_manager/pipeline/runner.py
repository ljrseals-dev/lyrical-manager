"""Orchestrates S1–S7 and assembles the Report."""

from __future__ import annotations

import logging
from pathlib import Path
from typing import Any, Optional

from lyrical_manager.config.defaults import DEFAULT_CONFIG
from lyrical_manager.metrics import (
    compute_delivery,
    compute_diversity,
    compute_keyness,
    compute_lds,
    compute_repetition,
)
from lyrical_manager.models.report import (
    CountWithCI,
    Coverage,
    CoverageStatus,
    Delivery,
    Diversity,
    LDS,
    Meta,
    Report,
    Repetition,
    ValueWithCI,
    ZipfFit,
)
from lyrical_manager.pipeline.stages import s1_ingest, s2_separate, s3_transcribe, s4_classify
from lyrical_manager.viz.dashboard import render_dashboard

logger = logging.getLogger(__name__)


def _count_with_ci(tokens: list[dict], cls: str, n_boot: int = 200) -> CountWithCI:
    """Confidence-weighted count + crude bootstrap interval."""
    subset = [t for t in tokens if t.get("class") == cls]
    point = len(subset)
    if not subset:
        return CountWithCI(value=0, ci95=[0, 0])

    # weight by confidence
    weights = [float(t.get("confidence", 0.8)) for t in subset]
    # bootstrap over inclusion probability ≈ confidence
    import numpy as np

    rng = np.random.default_rng(42)
    samples = []
    for _ in range(n_boot):
        included = sum(1 for w in weights if rng.random() < w)
        samples.append(included)
    lo, hi = np.percentile(samples, [2.5, 97.5])
    return CountWithCI(value=point, ci95=[int(lo), int(hi)])


def run_pipeline(
    audio_path: str | Path,
    lyrics_path: Optional[str | Path] = None,
    reference_corpus: Optional[dict[str, int]] = None,
    reference_N: Optional[int] = None,
    config: Optional[dict] = None,
    out_dir: Optional[str | Path] = None,
) -> Report:
    """
    Execute S1–S7. Returns the validated Report.
    If out_dir is given, also writes dashboard.png, report.json, summary.txt.
    """
    cfg = {**DEFAULT_CONFIG, **(config or {})}
    warnings: list[str] = []

    # S1
    ingest = s1_ingest(audio_path)
    if "warning" in ingest:
        warnings.append(ingest["warning"])

    # S2
    separated = s2_separate(ingest)
    if separated.get("status_flag") == "ASR_UNRELIABLE":
        warnings.append("Vocal energy < 20% of mix — ASR_UNRELIABLE")

    # S3
    tokens = s3_transcribe(separated)

    # S4
    tokens = s4_classify(tokens, separated.get("vocal_waveform"), separated.get("sr", 22050))

    # Coverage
    vocal_dur = ingest["duration_s"]
    covered = sum(
        max(0.0, float(t["end_s"]) - float(t["start_s"])) for t in tokens
    )
    asr_coverage = min(1.0, covered / vocal_dur) if vocal_dur > 0 else 0.0
    ambig = sum(1 for t in tokens if t["class"] == "AMBIGUOUS")
    ambig_share = ambig / max(len(tokens), 1)

    if separated.get("status_flag") == "ASR_UNRELIABLE":
        status = CoverageStatus.UNRELIABLE
    elif asr_coverage < 0.7:
        status = CoverageStatus.PROVISIONAL
        warnings.append(f"ASR coverage {asr_coverage:.2f} < 0.7 → PROVISIONAL")
    else:
        status = CoverageStatus.OK

    # Counts
    counts = {
        "sung": _count_with_ci(tokens, "SUNG"),
        "rapped": _count_with_ci(tokens, "RAPPED"),
        "vocalized": _count_with_ci(tokens, "VOCALIZED"),
        "ambiguous": _count_with_ci(tokens, "AMBIGUOUS"),
    }

    # Lexical tokens for diversity
    lexical_tokens = [
        t["token"] for t in tokens if t["class"] in ("SUNG", "RAPPED")
    ]

    # S5 metrics
    diversity_raw = compute_diversity(lexical_tokens)
    delivery_raw = compute_delivery(
        tokens,
        vocal_dur,
        counts["sung"].value,
        counts["rapped"].value,
    )
    repetition_raw = compute_repetition(tokens)

    keyness_items, keyness_reason = compute_keyness(
        lexical_tokens,
        reference_freq=reference_corpus,
        reference_N=reference_N,
        ll_threshold=cfg["gates"]["ll_threshold"],
    )

    # S6 LDS
    lds_raw = compute_lds(
        mtld=diversity_raw["MTLD"],
        ttr=diversity_raw["TTR"],
        wps=delivery_raw["words_per_sec"]["value"],
        rep_peak=repetition_raw["self_similarity_peak"],
        ambig_share=ambig_share,
    )

    # Assemble Report
    report = Report(
        meta=Meta(
            file=Path(audio_path).name,
            duration_s=ingest["duration_s"],
            lufs=ingest.get("lufs"),
            models={
                "separator": separated.get("model", "stub"),
                "asr": cfg["pipeline"]["asr_model"] + " (stub)",
                "asr_version": "stub-0.1",
            },
        ),
        coverage=Coverage(
            asr_coverage=asr_coverage,
            vocal_energy_ratio=separated["vocal_energy_ratio"],
            ambiguous_share=ambig_share,
            status=status,
        ),
        counts=counts,
        delivery=Delivery(
            words_per_sec=ValueWithCI(**delivery_raw["words_per_sec"]),
            syllables_per_sec=ValueWithCI(
                value=delivery_raw["syllables_per_sec"]["value"],
                ci95=delivery_raw["syllables_per_sec"]["ci95"],
            ),
            onset_density_per_sec=ValueWithCI(
                **delivery_raw["onset_density_per_sec"]
            ),
            longest_sustained_note_s=delivery_raw["longest_sustained_note_s"],
        ),
        diversity=Diversity(
            N=diversity_raw["N"],
            V=diversity_raw["V"],
            TTR=diversity_raw["TTR"],
            MATTR50=diversity_raw["MATTR50"],
            MTLD=diversity_raw["MTLD"],
            Maas_a2=diversity_raw["Maas_a2"],
            Herdan_C=diversity_raw["Herdan_C"],
            Yule_K=diversity_raw["Yule_K"],
            hapax_ratio=diversity_raw["hapax_ratio"],
            zipf=ZipfFit(**diversity_raw["zipf"]),
        ),
        repetition=Repetition(**repetition_raw),
        keyness=keyness_items,
        keyness_reason=keyness_reason,
        lds=LDS(**lds_raw),
        warnings=warnings,
    )

    if out_dir is not None:
        out_dir = Path(out_dir)
        out_dir.mkdir(parents=True, exist_ok=True)

        # JSON
        import orjson

        (out_dir / "report.json").write_bytes(
            orjson.dumps(report.to_json_dict(), option=orjson.OPT_INDENT_2)
        )

        # Dashboard
        render_dashboard(report, out_dir / "dashboard.png")

        # Summary
        summary = _plain_summary(report)
        (out_dir / "summary.txt").write_text(summary, encoding="utf-8")

        logger.info("Wrote results to %s", out_dir)

    return report


def _plain_summary(report: Report) -> str:
    """One-paragraph non-specialist summary. Never quotes >8 consecutive words."""
    c = report.counts
    d = report.diversity
    cov = report.coverage
    lds = report.lds
    return (
        f"Track “{report.meta.file}” ({report.meta.duration_s:.0f}s) was measured "
        f"with ASR coverage {cov.asr_coverage:.0%} (status: {cov.status.value}). "
        f"Lexical tokens split as sung {c['sung'].value} [{c['sung'].ci95[0]}–{c['sung'].ci95[1]}], "
        f"rapped {c['rapped'].value} [{c['rapped'].ci95[0]}–{c['rapped'].ci95[1]}], "
        f"non-lexical vocalizations {c['vocalized'].value}, ambiguous {c['ambiguous'].value}. "
        f"Vocabulary: N={d.N}, V={d.V}, TTR={d.TTR:.2f}, MTLD={d.MTLD:.1f}. "
        f"Delivery ≈ {report.delivery.words_per_sec.value:.2f} words/s. "
        f"Lexical Delivery Score {lds.score:.2f} ({lds.band}) — {lds.label}."
    )
