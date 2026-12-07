#pragma once

#include "lyrical_manager/models/report.hpp"
#include "lyrical_manager/metrics/delivery.hpp"
#include <span>

namespace lyrical_manager::metrics {

/// Self-similarity / chorus detection (Appendix C.3).
/// Uses 4-second windows of token 3-gram vectors and cosine similarity.
[[nodiscard]] Repetition compute_repetition(std::span<const TokenTiming> tokens,
                                            double song_duration_s);

}  // namespace lyrical_manager::metrics
