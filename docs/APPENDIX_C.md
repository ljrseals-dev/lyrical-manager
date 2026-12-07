# Appendix C — Mathematics

## C.1 Counts and diversity

- \(N\) — token count (lexical: sung + rapped)
- \(V\) — type count
- \(\mathrm{TTR} = V/N\)
- \(\mathrm{MATTR}_{50}\) — moving-average TTR, window 50
- \(\mathrm{MTLD}\) — measure of textual lexical diversity
- Maas \(a^2 = (\log N - \log V)/(\log N)^2\)
- Herdan \(C = \log V / \log N\)
- Yule \(K = 10^4(\sum_r r^2 f_r - N)/N^2\)
- hapax ratio \(f_1 / V\)

Zipf–Mandelbrot parameters fitted by **MLE** on observed rank frequencies (never OLS on log-log).

## C.2 Delivery

- words per second = (sung + rapped) / vocal duration
- syllables per second: vowel-group heuristic on transcript / vocal duration (estimator name always reported)
- onset density per second: syllable onsets from vocal stem / duration
- longest sustained note: longest single-token duration with stable pitch contour

## C.3 Repetition

- self-similarity: 4 s windows, cosine of token 3-gram vectors; peak off-diagonal
- chorus count: disjoint maximal runs where window similarity > 0.8
- longest repeat run (seconds)

## C.4 Keyness

Two-corpus log-likelihood:

\[
LL = 2\bigl(a\ln(a/E_a) + b\ln(b/E_b)\bigr)
\]

with \(E_a = c(a+b)/(c+d)\), \(E_b = d(a+b)/(c+d)\); threshold \(LL > 10.83\).

Requires an **independent** reference corpus. Refuse if corpus is the track itself or the same artist.

## C.5 Lexical Delivery Score (heuristic)

\[
\mathrm{LDS} = \sigma\bigl(0.4\,\tilde{\mathrm{MTLD}} + 0.3\,\tilde{\mathrm{TTR}} + 0.2\,\tilde{\mathrm{WPS}} - 0.2\,\tilde{\mathrm{rep}} - 0.1\,\tilde{\mathrm{ambig}}\bigr)
\]

where each \(\tilde{x}\) is standardized against a reference (or documented default) and \(\sigma\) is the logistic.

Bands: <0.35 sparse · 0.35–0.55 typical · 0.55–0.75 dense · >0.75 very dense.

**Required label on every surface:** `"heuristic composite; not a chart prediction"`.
