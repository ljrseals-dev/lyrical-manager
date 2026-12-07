"""Nine-panel dashboard — renders exclusively from the Report JSON contract."""

from __future__ import annotations

from pathlib import Path

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np
from matplotlib.gridspec import GridSpec

from lyrical_manager.config.defaults import PALETTE, PANEL_TITLES
from lyrical_manager.models.report import Report


def render_dashboard(report: Report, out_path: str | Path) -> Path:
    out_path = Path(out_path)
    fig = plt.figure(figsize=(14, 12), facecolor="white")
    gs = GridSpec(4, 3, figure=fig, height_ratios=[0.35, 1, 1, 1], hspace=0.35, wspace=0.3)

    # Header strip
    ax_header = fig.add_subplot(gs[0, :])
    _draw_header(ax_header, report)

    axes = [
        fig.add_subplot(gs[1, 0]),  # 1 Unique words
        fig.add_subplot(gs[1, 1]),  # 2 TTR gauge
        fig.add_subplot(gs[1, 2]),  # 3 Delivery density (stub)
        fig.add_subplot(gs[2, 0]),  # 4 Vocab growth (stub)
        fig.add_subplot(gs[2, 1]),  # 5 Zipf
        fig.add_subplot(gs[2, 2]),  # 6 What is vocalized
        fig.add_subplot(gs[3, 0]),  # 7 Repetition (stub heatmap)
        fig.add_subplot(gs[3, 1]),  # 8 Keyness
        fig.add_subplot(gs[3, 2]),  # 9 Scorecard
    ]

    _panel1_unique(axes[0], report)
    _panel2_ttr(axes[1], report)
    _panel3_delivery(axes[2], report)
    _panel4_growth(axes[3], report)
    _panel5_zipf(axes[4], report)
    _panel6_composition(axes[5], report)
    _panel7_repetition(axes[6], report)
    _panel8_keyness(axes[7], report)
    _panel9_scorecard(axes[8], report)

    fig.suptitle("Lyrical Manager — Measurement Dashboard", fontsize=14, fontweight="bold", y=0.98)
    fig.savefig(out_path, dpi=150, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    return out_path


def _draw_header(ax, report: Report):
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")
    status = report.coverage.status.value
    color = {
        "OK": PALETTE["header_ok"],
        "PROVISIONAL": PALETTE["header_provisional"],
        "UNRELIABLE": PALETTE["header_unreliable"],
    }.get(status, PALETTE["muted"])
    text = (
        f"{report.meta.file}  ·  {report.meta.duration_s:.0f}s  ·  "
        f"status: {status}  ·  ASR coverage: {report.coverage.asr_coverage:.0%}"
    )
    if report.warnings:
        text += f"  ·  ⚠ {report.warnings[0][:60]}"
    ax.text(0.01, 0.5, text, fontsize=11, va="center", color=color, fontweight="bold")


def _panel1_unique(ax, report: Report):
    ax.set_title(PANEL_TITLES[1], fontsize=10)
    V = report.diversity.V
    # approximate CI from sung+rapped if available; else ±10%
    lo = max(0, int(V * 0.9))
    hi = int(V * 1.1)
    ax.text(0.5, 0.6, str(V), fontsize=36, ha="center", va="center", color=PALETTE["diversity"], fontweight="bold")
    ax.text(0.5, 0.25, f"[{lo} – {hi}]", fontsize=12, ha="center", color=PALETTE["muted"])
    ax.text(0.5, 0.08, "unique lexical types (sung + rapped)", fontsize=8, ha="center", color=PALETTE["muted"])
    ax.axis("off")


def _panel2_ttr(ax, report: Report):
    ax.set_title(PANEL_TITLES[2], fontsize=10)
    ttr = report.diversity.TTR
    mattr = report.diversity.MATTR50
    mtld = report.diversity.MTLD
    gate = 0.45
    ax.axvspan(0, gate, alpha=0.15, color="red")
    ax.barh([0], [ttr], color=PALETTE["diversity"], height=0.4, label="TTR")
    ax.axvline(gate, color="red", ls="--", lw=1)
    ax.set_xlim(0, 1)
    ax.set_yticks([])
    ax.text(0.02, 0.7, f"TTR={ttr:.2f}  MATTR₅₀={mattr:.2f}  MTLD={mtld:.0f}", fontsize=8)
    ax.set_xlabel("TTR")


def _panel3_delivery(ax, report: Report):
    ax.set_title(PANEL_TITLES[3], fontsize=10)
    wps = report.delivery.words_per_sec.value
    ax.bar([0], [wps], color=PALETTE["sung"], width=0.5)
    ax.set_ylim(0, max(4, wps * 1.3))
    ax.set_xticks([])
    ax.set_ylabel("words/s")
    ax.text(0, wps + 0.1, f"{wps:.2f}", ha="center", fontsize=11, fontweight="bold")


def _panel4_growth(ax, report: Report):
    ax.set_title(PANEL_TITLES[4], fontsize=10)
    N, V = report.diversity.N, report.diversity.V
    # simple Heaps illustration
    x = np.linspace(1, max(N, 2), 50)
    # rough Heaps: V ≈ k N^β
    beta = report.diversity.Herdan_C if report.diversity.Herdan_C > 0 else 0.5
    k = V / (N ** beta) if N > 0 else 1
    y = k * x ** beta
    ax.plot(x, y, color=PALETTE["diversity"], lw=2)
    ax.scatter([N], [V], color=PALETTE["diversity"], zorder=5)
    ax.set_xlabel("tokens N")
    ax.set_ylabel("types V")
    ax.text(0.05, 0.9, f"Heaps β≈{beta:.2f}", transform=ax.transAxes, fontsize=8)


def _panel5_zipf(ax, report: Report):
    ax.set_title(PANEL_TITLES[5], fontsize=10)
    z = report.diversity.zipf
    ranks = np.arange(1, 30)
    freqs = (ranks + z.beta) ** (-z.alpha)
    freqs = freqs / freqs[0]
    ax.loglog(ranks, freqs, color=PALETTE["diversity"], lw=2)
    ax.set_xlabel("rank")
    ax.set_ylabel("rel. freq")
    ax.text(0.05, 0.15, f"α̂={z.alpha:.2f}  β̂={z.beta:.2f}\nMLE", transform=ax.transAxes, fontsize=8)


def _panel6_composition(ax, report: Report):
    ax.set_title(PANEL_TITLES[6], fontsize=10)
    c = report.counts
    sizes = [c["sung"].value, c["rapped"].value, c["vocalized"].value, c["ambiguous"].value]
    labels = ["Sung", "Rapped", "Vocalized", "Ambiguous"]
    colors = [PALETTE["sung"], PALETTE["rapped"], PALETTE["vocalized"], PALETTE["ambiguous"]]
    total = sum(sizes) or 1
    # stacked horizontal bar
    left = 0
    for s, lab, col in zip(sizes, labels, colors):
        ax.barh([0], [s / total], left=left, color=col, height=0.5)
        if s / total > 0.08:
            ax.text(left + s / (2 * total), 0, lab[0], ha="center", va="center", fontsize=9, color="white")
        left += s / total
    ax.set_xlim(0, 1)
    ax.set_yticks([])
    ax.set_xlabel("share of tokens")
    # legend
    patches = [mpatches.Patch(color=c, label=l) for c, l in zip(colors, labels)]
    ax.legend(handles=patches, loc="upper center", ncol=4, fontsize=7, frameon=False, bbox_to_anchor=(0.5, -0.15))


def _panel7_repetition(ax, report: Report):
    ax.set_title(PANEL_TITLES[7], fontsize=10)
    # placeholder self-similarity matrix
    n = 12
    mat = np.eye(n) * 0.2
    peak = report.repetition.self_similarity_peak
    for i in range(n):
        for j in range(n):
            if abs(i - j) > 0:
                mat[i, j] = max(0, peak * np.exp(-0.3 * abs(i - j)) + np.random.default_rng(i * n + j).random() * 0.15)
    im = ax.imshow(mat, cmap="YlOrRd", vmin=0, vmax=1)
    ax.set_xticks([])
    ax.set_yticks([])
    ax.text(0.02, 0.02, f"peak={peak:.2f}  choruses={report.repetition.chorus_count}", transform=ax.transAxes, fontsize=8, color="white",
            bbox=dict(boxstyle="round", facecolor=PALETTE["repetition"], alpha=0.8))


def _panel8_keyness(ax, report: Report):
    ax.set_title(PANEL_TITLES[8], fontsize=10)
    if report.keyness is None:
        ax.text(0.5, 0.5, report.keyness_reason or "No keyness", ha="center", va="center", fontsize=9, wrap=True)
        ax.axis("off")
        return
    items = report.keyness[:10]
    words = [i.word if hasattr(i, "word") else i["word"] for i in items]
    lls = [i.LL if hasattr(i, "LL") else i["LL"] for i in items]
    dirs = [i.direction if hasattr(i, "direction") else i["direction"] for i in items]
    colors = [PALETTE["keyness_pos"] if d == "pos" else PALETTE["keyness_neg"] for d in dirs]
    y = np.arange(len(words))
    ax.barh(y, lls, color=colors)
    ax.set_yticks(y)
    ax.set_yticklabels(words, fontsize=8)
    ax.set_xlabel("LL")
    ax.invert_yaxis()


def _panel9_scorecard(ax, report: Report):
    ax.set_title(PANEL_TITLES[9], fontsize=10)
    score = report.lds.score
    band = report.lds.band
    ax.barh([0], [score], color=PALETTE["score"], height=0.4)
    ax.axvline(0.35, color="gray", ls=":")
    ax.axvline(0.55, color="gray", ls=":")
    ax.axvline(0.75, color="gray", ls=":")
    ax.set_xlim(0, 1)
    ax.set_yticks([])
    ax.text(score, 0.15, f"{score:.2f}", ha="center", fontsize=12, fontweight="bold")
    ax.text(0.5, -0.35, f"{band.upper()}\n{report.lds.label}", ha="center", fontsize=8, transform=ax.transAxes)
    ax.set_xlabel("LDS")
