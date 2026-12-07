# Lyrical Manager

**Measurement and reporting agent for vocal lexical analysis of audio tracks.**

A single-track measurement instrument that:

1. Isolates the vocal stem
2. Transcribes with word-level timestamps + confidence
3. Classifies each token as **SUNG / RAPPED / VOCALIZED / AMBIGUOUS**
4. Computes a fixed suite of lexical + delivery statistics (with 95% intervals)
5. Renders a colorblind-safe nine-panel dashboard
6. Emits a structured JSON report + plain-language summary

This is a **measuring instrument**, not a critic and not a hit predictor.

## Design Principles (non-negotiable)

- **Sung, rapped, and non-lexical tokens are different measurands.** They are always counted and displayed separately. Never merge without also showing the split.
- **Every count carries a 95% interval.** ASR on sung vocals is lossy; bare integers are forbidden.
- **ASR coverage is reported on the dashboard header.** Below 0.7 → status `PROVISIONAL`.
- **The Lexical Delivery Score (LDS) is explicitly labeled** *"heuristic composite; not a chart prediction"* on both the image and in the JSON schema.
- **No fabricated numbers.** If a metric cannot be computed honestly, return `null` + reason.

## Quick Start (skeleton)

```bash
# Create environment
python -m venv .venv
source .venv/bin/activate   # or .venv\Scripts\activate on Windows
pip install -e ".[dev]"

# Run the pipeline on an audio file (stubs return synthetic data)
python -m lyrical_manager.cli analyze path/to/track.wav --out results/
```

## Project Layout

```
lyrical-manager/
├── lyrical_manager/          # main package
│   ├── pipeline/             # S1–S7 stages (stubs ready for real models)
│   ├── metrics/              # Appendix C mathematics
│   ├── viz/                  # nine-panel dashboard (matplotlib)
│   ├── models/               # Pydantic schemas (Appendix E)
│   └── config/               # defaults (Appendix B) + palette (Appendix D)
├── docs/
│   ├── MASTER_PROMPT.md      # the full system prompt
│   ├── APPENDIX_A.md         # non-lexical whitelist
│   ├── APPENDIX_C.md         # formulas
│   └── APPENDIX_D.md         # dashboard specification
├── tests/
├── examples/
├── pyproject.toml
└── README.md
```

## Status of this skeleton

| Component | Status |
|-----------|--------|
| Pipeline stages S1–S7 | Stub implementations that return realistic synthetic data + correct interval structure |
| Pydantic report schema | Complete + validators for intervals & required LDS label |
| Okabe-Ito palette | Fixed semantic mapping |
| Dashboard renderer | Basic 3×3 matplotlib layout that reads **only** from the JSON report |
| Real Demucs / Whisper | Placeholder interfaces — swap in real models without changing the contract |
| Keyness | Requires external reference corpus; refuses self-comparison |

## Honesty Guarantees Enforced by Schema

- `counts.*.ci95` is required
- `lds.label` must equal exactly `"heuristic composite; not a chart prediction"`
- `coverage.status` ∈ {`OK`, `PROVISIONAL`, `UNRELIABLE`}
- Ambiguous tokens never silently reassigned to SUNG or RAPPED

## Citation / Provenance

When you replace a stub with a real model, record:

- model name + version
- language setting
- separation quality (vocal energy ratio)
- ASR coverage

These appear in `meta.models` and drive the `PROVISIONAL` / `UNRELIABLE` flags.

## License

MIT — see LICENSE.

---

*"You are a measuring instrument, not a critic and not a hit predictor."*
