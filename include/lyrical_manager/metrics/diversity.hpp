#pragma once

#include "lyrical_manager/models/report.hpp"
#include <span>
#include <string>
#include <vector>

namespace lyrical_manager::metrics {

/// Compute the full diversity suite (Appendix C.1) from a token sequence.
/// Tokens should already be lower-cased / cleaned.
[[nodiscard]] Diversity compute_diversity(std::span<const std::string> tokens);

/// Type-token ratio
[[nodiscard]] double ttr(std::span<const std::string> tokens);

/// Moving-average TTR with fixed window (default 50)
[[nodiscard]] double mattr(std::span<const std::string> tokens, int window = 50);

/// Measure of Textual Lexical Diversity (bidirectional)
[[nodiscard]] double mtld(std::span<const std::string> tokens, double threshold = 0.72);

/// Maas a² = (log N − log V) / (log N)²
[[nodiscard]] double maas_a2(std::span<const std::string> tokens);

/// Herdan's C = log V / log N
[[nodiscard]] double herdan_c(std::span<const std::string> tokens);

/// Yule's K
[[nodiscard]] double yule_k(std::span<const std::string> tokens);

/// Hapax ratio = f₁ / V
[[nodiscard]] double hapax_ratio(std::span<const std::string> tokens);

/// Zipf–Mandelbrot MLE fit on observed rank frequencies.
/// Returns {alpha, beta, loglik}. Never uses OLS on log-log.
[[nodiscard]] ZipfFit zipf_mandelbrot_mle(std::span<const std::string> tokens);

}  // namespace lyrical_manager::metrics
