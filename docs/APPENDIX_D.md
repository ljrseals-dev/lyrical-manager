# Appendix D — Dashboard specification

## D.1 Palette (Okabe-Ito, fixed per semantic role)

| Role        | Hex       | Used in          |
|-------------|-----------|------------------|
| Sung        | #56B4E9   | panels 3, 6      |
| Rapped      | #E69F00   | panels 3, 6      |
| Vocalized   | #009E73   | panel 6          |
| Ambiguous   | #CC79A7   | panel 6 (hatched)|
| Diversity   | #0072B2   | panels 2, 4      |
| Repetition  | #D55E00   | panel 7          |
| Keyness +   | #0072B2   | panel 8          |
| Keyness −   | #D55E00   | panel 8          |
| Score       | #F0E442   | panel 9          |

## D.2 Nine panels

| # | Title (with unit)                    | Chart                                      | Encodes                          |
|---|--------------------------------------|--------------------------------------------|----------------------------------|
| 1 | Unique words V                       | big-number card + interval ribbon          | \(V\) [lo, hi]                   |
| 2 | TTR vs gate                          | horizontal gauge, 0.45 band shaded         | TTR, MATTR₅₀, MTLD               |
| 3 | Delivery density (words/s)           | area chart over time, sung under rapped    | WPS over time                    |
| 4 | Vocabulary growth (cumulative types) | cumulative \(V\) vs tokens + Heaps fit     | growth vs length                 |
| 5 | Frequency spectrum                   | log-log rank–freq + Zipf–Mandelbrot line   | \(\hat\alpha, \hat\beta\)        |
| 6 | What is vocalized                    | 100% stacked bar, 4 segments               | sung / rapped / vocalized / ambig|
| 7 | Repetition heatmap                   | self-similarity matrix, diagonal suppressed| chorus blocks                    |
| 8 | Characteristic words                 | diverging horizontal bars, top 5 each dir  | \(LL\) signed                    |
| 9 | Scorecard                            | bullet chart LDS + coverage + status       | LDS band                         |

## D.3 Header strip

filename · duration · status: OK | PROVISIONAL | UNRELIABLE · ASR coverage % · one-line warning if any metric is null.
