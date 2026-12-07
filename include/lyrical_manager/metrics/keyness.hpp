#pragma once

#include "lyrical_manager/models/report.hpp"
#include <map>
#include <span>
#include <string>
#include <vector>

namespace lyrical_manager::metrics {

/// Two-corpus log-likelihood keyness (Dunning G²).
/// LL = 2(a ln(a/Ea) + b ln(b/Eb)), threshold 10.83.
/// Refuses if reference is empty or is the track itself.
[[nodiscard]] std::optional<std::vector<KeynessItem>>
compute_keyness(std::span<const std::string> target_tokens,
                const std::map<std::string, int>& reference,
                double ll_threshold = 10.83);

}  // namespace lyrical_manager::metrics
