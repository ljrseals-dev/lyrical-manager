"""Command-line interface."""

from __future__ import annotations

from pathlib import Path
from typing import Optional

import typer
from rich.console import Console
from rich.table import Table

from lyrical_manager.pipeline.runner import run_pipeline

app = typer.Typer(name="lyrical-manager", help="Vocal lexical measurement instrument.")
console = Console()


@app.command()
def analyze(
    audio: Path = typer.Argument(..., help="Path to audio file"),
    out: Path = typer.Option("results", "--out", "-o", help="Output directory"),
    lyrics: Optional[Path] = typer.Option(None, "--lyrics", help="Optional lyric sheet"),
):
    """Run the full S1–S7 pipeline and write dashboard + report + summary."""
    console.print(f"[bold]Lyrical Manager[/] analyzing [cyan]{audio}[/]")
    report = run_pipeline(audio_path=audio, lyrics_path=lyrics, out_dir=out)

    table = Table(title="Headline numbers")
    table.add_column("Metric")
    table.add_column("Value")
    table.add_column("95% CI / note")
    table.add_row("Status", report.coverage.status.value, f"ASR {report.coverage.asr_coverage:.0%}")
    table.add_row("Sung", str(report.counts["sung"].value), str(report.counts["sung"].ci95))
    table.add_row("Rapped", str(report.counts["rapped"].value), str(report.counts["rapped"].ci95))
    table.add_row("Vocalized", str(report.counts["vocalized"].value), str(report.counts["vocalized"].ci95))
    table.add_row("Ambiguous", str(report.counts["ambiguous"].value), str(report.counts["ambiguous"].ci95))
    table.add_row("V (unique)", str(report.diversity.V), f"N={report.diversity.N}")
    table.add_row("TTR", f"{report.diversity.TTR:.3f}", f"MTLD={report.diversity.MTLD:.1f}")
    table.add_row("WPS", f"{report.delivery.words_per_sec.value:.2f}", str(report.delivery.words_per_sec.ci95))
    table.add_row("LDS", f"{report.lds.score:.3f} ({report.lds.band})", report.lds.label)
    console.print(table)
    console.print(f"\nWrote [green]{out}/dashboard.png[/], report.json, summary.txt")


@app.command()
def version():
    from lyrical_manager import __version__
    console.print(__version__)


if __name__ == "__main__":
    app()
