#pragma once

#include "lyrical_manager/models/report.hpp"

namespace lyrical_manager::metrics {

/// Lexical Delivery Score (Appendix C.5).
/// LDS = σ(0.4·MTLD̃ + 0.3·TTR̃ + 0.2·WPS̃ − 0.2·rep̃ − 0.1·ambig̃)
/// where each ·̃ is a standardized metric (or documented default).
/// Label is mandatory: "heuristic composite; not a chart prediction".
[[nodiscard]] LDS compute_lds(const Diversity& div,
                              const Delivery& del,
                              const Repetition& rep,
                              double ambiguous_share);

}  // namespace lyrical_manager::metrics
