#pragma once

#include "lyrical_manager/models/report.hpp"
#include <span>
#include <string>
#include <vector>

namespace lyrical_manager::metrics {

struct TokenTiming {
  std::string token;
  double      start_s = 0.0;
  double      end_s   = 0.0;
  double      confidence = 1.0;
  enum class Class { SUNG, RAPPED, VOCALIZED, AMBIGUOUS } cls = Class::SUNG;
};

/// Words per second = (sung + rapped) / vocal_duration
[[nodiscard]] ValueWithCI<double>
words_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s);

/// Syllables per second using vowel-group heuristic
[[nodiscard]] ValueWithCI<double>
syllables_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s);

/// Onset density (stub: uses token starts as proxy)
[[nodiscard]] ValueWithCI<double>
onset_density_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s);

/// Longest single-token duration with stable pitch (uses end−start as proxy)
[[nodiscard]] double longest_sustained_note_s(std::span<const TokenTiming> tokens);

[[nodiscard]] Delivery compute_delivery(std::span<const TokenTiming> tokens,
                                        double vocal_duration_s);

}  // namespace lyrical_manager::metrics
