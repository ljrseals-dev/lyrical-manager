#pragma once

#include <string_view>

namespace lyrical_manager::metrics {

/// Simple vowel-group heuristic for English syllable estimation.
/// Counts groups of consecutive vowel letters (a,e,i,o,u,y).
/// Not perfect; the estimator name must be reported.
[[nodiscard]] int estimate_syllables(std::string_view token);

}  // namespace lyrical_manager::metrics
