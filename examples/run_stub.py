#!/usr/bin/env python
"""Run the pipeline on a synthetic placeholder (no real audio required)."""

from pathlib import Path
import tempfile

from lyrical_manager.pipeline.runner import run_pipeline

# Create a tiny silent WAV so S1 can succeed or fall back cleanly
import numpy as np
import soundfile as sf

tmp = Path(tempfile.mkdtemp())
wav = tmp / "demo_track.wav"
sr = 22050
sf.write(wav, np.zeros(sr * 10, dtype=np.float32), sr)

out = tmp / "results"
report = run_pipeline(audio_path=wav, out_dir=out)

print("Status:", report.coverage.status.value)
print("Sung / Rapped / Vocalized / Ambiguous:",
      report.counts["sung"].value,
      report.counts["rapped"].value,
      report.counts["vocalized"].value,
      report.counts["ambiguous"].value)
print("LDS:", report.lds.score, report.lds.band)
print("Outputs written to:", out)
print("  - dashboard.png")
print("  - report.json")
print("  - summary.txt")
