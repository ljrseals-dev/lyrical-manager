# Lyrical Manager (C++23)

A measurement and reporting instrument for a single audio track.  
It isolates the vocal, transcribes it, classifies every token as **sung / rapped / non-lexical**, computes the fixed suite of lexical & delivery statistics from the methods paper, and renders a nine-panel color-coded dashboard plus a structured JSON report.

> You are a measuring instrument, not a critic and not a hit predictor.

This is a full C++23 port of the original Python skeleton, preserving the same honesty contracts, Appendix mathematics, Okabe-Ito palette, and JSON schema.

## Honesty guarantees (enforced)

- **Sung, rapped, and vocalized are counted separately.** Never merged without the split.
- **Every count carries a 95 % interval.** No bare integers on the dashboard or in the JSON.
- **ASR coverage and status** (`OK` | `PROVISIONAL` | `UNRELIABLE`) appear in the header strip.
- **The Lexical Delivery Score (LDS)** is always labeled  
  `"heuristic composite; not a chart prediction"`.
- **No fabricated numbers.** If a metric cannot be computed honestly → `null` + reason.

## Quick start

```bash
# Prerequisites: CMake ≥ 3.20, a C++23 compiler (GCC 13+, Clang 16+, MSVC 19.3+)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run the pipeline (stubs return realistic synthetic data)
./build/lyrical-manager analyze path/to/track.wav --out results/

# Outputs
#   results/report.json    source of truth
#   results/dashboard.svg  nine-panel view (Okabe-Ito)
#   results/summary.txt    one-paragraph plain-language summary
```

## Project layout

```
lyrical-manager-cpp/
├── include/lyrical_manager/
│   ├── config.hpp          # Appendix B defaults + Okabe-Ito palette + whitelist
│   ├── metrics/            # Appendix C mathematics
│   ├── models/report.hpp   # Appendix E schema
│   ├── pipeline/           # S1–S7 stages
│   └── viz/dashboard.hpp   # SVG renderer
├── src/                    # implementations
├── docs/                   # METHODS.md (paper) + MASTER_PROMPT + Appendices
├── tests/
├── CMakeLists.txt
└── README.md
```

## Pipeline (S1–S7)

| Stage | Responsibility |
|-------|----------------|
| S1 Ingest | Decode mono 22.05 kHz float32; record duration, LUFS |
| S2 Separate | Vocal stem (Demucs-class); vocal-energy ratio |
| S3 Transcribe | Word-level ASR + confidence (Whisper-class) |
| S4 Classify | SUNG / RAPPED / VOCALIZED / AMBIGUOUS |
| S5 Measure | Counts, delivery, diversity, repetition, keyness |
| S6 Score | Lexical Delivery Score (LDS) with mandatory label |
| S7 Visualize | Nine-panel SVG dashboard driven solely by the JSON |

Real Demucs / Whisper backends are intentionally stubbed. Swap the implementations in `pipeline/stages.cpp` without changing the report contract.

## Methods paper

The mathematical definitions that the pipeline implements live in:

- [`docs/Lexical_Diversity_Methods_Paper_002.pdf`](docs/Lexical_Diversity_Methods_Paper_002.pdf) — full methods paper (counts, diversity, Zipf–Mandelbrot MLE, delivery, repetition, keyness, LDS, coverage rules)
- [`docs/APPENDIX_C.md`](docs/APPENDIX_C.md) — compact formula sheet
- [`docs/APPENDIX_A.md`](docs/APPENDIX_A.md) — non-lexical whitelist
- [`docs/APPENDIX_D.md`](docs/APPENDIX_D.md) — dashboard specification (Okabe-Ito, 3×3 layout)
- [`docs/MASTER_PROMPT.md`](docs/MASTER_PROMPT.md) — system prompt for the agent

## Build options

| CMake option | Default | Meaning |
|--------------|---------|---------|
| `LYRICAL_MANAGER_BUILD_TESTS` | ON | Build & register unit tests |

`nlohmann/json` is vendored under `third_party/json.hpp` (no network fetch required).

## License

MIT — see LICENSE.
