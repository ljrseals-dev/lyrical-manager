# Methods — Lyrical Manager

This document is the methods paper referenced by the system prompt, the C++ implementation, and the dashboard. It defines every quantity that appears in `report.json` and on the nine-panel dashboard. Notation follows standard corpus linguistics and quantitative text analysis.

Two design constraints are non-negotiable:

1. **ASR on sung vocals is lossy.** Every count is reported as a point estimate together with a 95 % interval derived from per-token confidence (bootstrap or analytic). Bare integers are forbidden.
2. **Sung, rapped, and non-lexical vocalizations are three different measurands.** They are counted separately and never merged into a single “word count” without an immediate split.

---

## 1. Tokenisation and classification

After vocal separation (S2) and ASR (S3), each token carries:

| Field        | Meaning                                      |
|--------------|----------------------------------------------|
| `token`      | surface form (lower-cased for metrics)       |
| `start_s`    | onset time (seconds)                         |
| `end_s`      | offset time                                  |
| `confidence` | ASR posterior in \([0,1]\)                   |
| `class`      | `SUNG` \| `RAPPED` \| `VOCALIZED` \| `AMBIGUOUS` |

Classification (S4) uses onset density, pitch variance, and a fixed non-lexical whitelist (Appendix A). Ambiguous tokens are never silently reassigned to sung or rapped; their share is reported on the dashboard.

Lexical metrics (diversity, Zipf, keyness) operate only on the union of **sung + rapped** tokens. Delivery metrics use all timed tokens.

---

## 2. Basic counts

Let the cleaned lexical sequence be \(w_1,\dots,w_N\).

- **Total tokens**  
  \[
  N = \lvert\{w_i\}\rvert
  \]

- **Vocabulary size (types)**  
  \[
  V = \bigl\lvert\{w_1,\dots,w_N\}\bigr\rvert
  \]

- **Class-specific counts** \(N_{\mathrm{sung}}\), \(N_{\mathrm{rapped}}\), \(N_{\mathrm{vocalized}}\), \(N_{\mathrm{ambiguous}}\) are obtained by summing indicators over the classified token list. Each is reported as  
  \[
  \hat n \;\bigl[\ell,\,u\bigr]_{0.95}
  \]
  where the interval is produced by a confidence-weighted bootstrap (default 2 000 resamples) or an analytic normal approximation when closed-form variance exists.

---

## 3. Lexical diversity

### 3.1 Type–token ratio
\[
\mathrm{TTR} = \frac{V}{N}.
\]
Length-sensitive; always shown together with \(N\) and \(V\).

### 3.2 Moving-average TTR (MATTR)
For window width \(w\) (default \(w=50\)):
\[
\mathrm{MATTR}_w = \frac{1}{N-w+1}\sum_{i=1}^{N-w+1}\frac{\lvert\{w_i,\dots,w_{i+w-1}\}\rvert}{w}.
\]

### 3.3 Measure of Textual Lexical Diversity (MTLD)
Bidirectional factorisation at threshold \(t=0.72\). Higher values indicate greater diversity. Exact recursive definition follows McCarthy & Jarvis (2010); the implementation is in `metrics/diversity.cpp`.

### 3.4 Maas index
\[
a^2 = \frac{\log N - \log V}{(\log N)^2}.
\]
Lower values indicate higher diversity. Gate default: \(a^2\le 0.15\).

### 3.5 Herdan’s \(C\)
\[
C = \frac{\log V}{\log N}.
\]

### 3.6 Yule’s \(K\)
Let \(f_r\) be the number of types that occur exactly \(r\) times. Then
\[
K = 10^4\cdot\frac{\sum_r r^2 f_r - N}{N^2}.
\]
Higher \(K\) signals more repetition.

### 3.7 Hapax ratio
\[
\frac{f_1}{V}.
\]

---

## 4. Zipf–Mandelbrot law (rank–frequency)

Zipf’s empirical relation \(f(r)\propto r^{-\alpha}\) is **not** a probability mass function. For sampling and for MLE fitting we use the finite-support Zipf–Mandelbrot PMF

\[
P(r) = \frac{(r+\beta)^{-\alpha}}{Z_K(\alpha,\beta)},\qquad
Z_K(\alpha,\beta)=\sum_{j=1}^{K}(j+\beta)^{-\alpha}.
\]

- \(Z_K\) is the generalised harmonic number with shift; it is computed exactly (no zeta-function shortcut).
- The Mandelbrot shift \(\beta\approx 2.7\) flattens the head of the distribution, matching natural language.
- Parameters \((\hat\alpha,\hat\beta)\) are obtained by **maximum likelihood** on the observed rank frequencies:
  \[
  (\hat\alpha,\hat\beta)=\arg\max_{\alpha,\beta}\sum_r f_r\log P(r).
  \]
  Ordinary least-squares on \(\log f_r\) versus \(\log r\) is deliberately rejected; it estimates a regression model, not the PMF, and is inconsistent.

Without-replacement sampling (when used by a generator) recomputes the normaliser over the remaining support after every draw. A repetition-decay weight is unnecessary under correct WOR sampling and has been removed.

---

## 5. Delivery statistics

All rates are normalised by **vocal-stem duration** (not total song length).

- **Words per second**  
  \[
  \mathrm{WPS}=\frac{N_{\mathrm{sung}}+N_{\mathrm{rapped}}}{T_{\mathrm{vocal}}}.
  \]

- **Syllables per second**  
  Syllable count is estimated by a vowel-group heuristic (consecutive vowel letters, silent-\(e\) correction). The estimator name is always recorded (`"vowel-group"`).

- **Onset density**  
  Count of voiced burst onsets (or, as a proxy in the skeleton, token start times) divided by \(T_{\mathrm{vocal}}\).

- **Longest sustained note**  
  Maximum single-token duration whose pitch contour is classified as stable.

Each rate is accompanied by a 95 % interval.

---

## 6. Repetition

- Partition the timeline into non-overlapping 4-second windows.
- Represent each window by the L2-normalised vector of its token 3-grams.
- Compute pairwise cosine similarities; suppress the diagonal.
- **Self-similarity peak** = maximum off-diagonal entry.
- **Chorus count** = number of disjoint maximal runs whose similarity exceeds 0.8.
- **Longest repeat run** (seconds) is derived from the longest such run.

---

## 7. Keyness (two-corpus log-likelihood)

For a word with observed counts \(a\) (target) and \(b\) (reference) and corpus sizes \(c\), \(d\):

\[
E_a=\frac{c(a+b)}{c+d},\qquad
E_b=\frac{d(a+b)}{c+d},
\]

\[
LL=2\bigl(a\ln(a/E_a)+b\ln(b/E_b)\bigr).
\]

A word is retained when \(LL>10.83\) (approximately \(p<0.001\), \(\chi^2_1\)). Direction is signed by relative frequency.

**Hard constraint:** the reference corpus must be independent of the track under analysis. Self-comparison or same-artist comparison is refused and reported as a warning; the keyness panel is then null.

---

## 8. Lexical Delivery Score (LDS)

A deliberately transparent heuristic composite:

\[
\mathrm{LDS}=\sigma\bigl(
  0.4\,\widetilde{\mathrm{MTLD}}
+ 0.3\,\widetilde{\mathrm{TTR}}
+ 0.2\,\widetilde{\mathrm{WPS}}
- 0.2\,\widetilde{\mathrm{rep}}
- 0.1\,\widetilde{\mathrm{ambig}}
\bigr),
\]

where each \(\widetilde{x}\) is the metric standardised against a reference distribution (or a documented default when none is supplied) and \(\sigma\) is the logistic function.

| Band        | Range          |
|-------------|----------------|
| sparse      | \(<0.35\)      |
| typical     | \(0.35\)–\(0.55\) |
| dense       | \(0.55\)–\(0.75\) |
| very dense  | \(>0.75\)      |

**Required label** (present on every surface that displays the score):

```
heuristic composite; not a chart prediction
```

The weights are stated explicitly so a reader can disagree with them. The score is a style summary, never a chart forecast.

---

## 9. Coverage and provenance

- **ASR coverage** = fraction of vocal-stem duration covered by transcribed tokens. Below 0.7 every lexical statistic is marked `PROVISIONAL`.
- **Vocal-energy ratio** < 0.20 triggers `UNRELIABLE` and forces all downstream counts to intervals.
- Every numeric field carries a provenance flag: `MEASURED` | `PROVIDED` | `INFERRED`.
- If a metric cannot be computed honestly it is returned as `null` together with a one-line reason. Plausible numbers are never substituted.

---

## 10. Implementation notes

| Quantity              | Source file                          |
|-----------------------|--------------------------------------|
| Diversity suite       | `src/metrics/diversity.cpp`          |
| Delivery              | `src/metrics/delivery.cpp`           |
| Syllable heuristic    | `src/metrics/syllables.cpp`          |
| Repetition            | `src/metrics/repetition.cpp`         |
| Keyness               | `src/metrics/keyness.cpp`            |
| LDS                   | `src/metrics/lds.cpp`                |
| Schema + validators   | `include/.../models/report.hpp`      |

All formulas above are realised exactly in the C++23 code; the dashboard reads numbers exclusively from the JSON report.

---

*You are a measuring instrument, not a critic and not a hit predictor.*
