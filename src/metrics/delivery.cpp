#include "lyrical_manager/metrics/delivery.hpp"
#include "lyrical_manager/metrics/syllables.hpp"
#include <algorithm>
#include <cmath>

namespace lyrical_manager::metrics {

namespace {
ValueWithCI<double> make_ci(double v, double rel = 0.05) {
  ValueWithCI<double> out;
  out.value = v;
  out.ci95  = {std::max(0.0, v * (1.0 - rel)), v * (1.0 + rel)};
  out.provenance = Provenance::MEASURED;
  return out;
}
}  // namespace

ValueWithCI<double>
words_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s) {
  if (vocal_duration_s <= 0.0) return make_ci(0.0);
  int lexical = 0;
  for (const auto& t : tokens) {
    if (t.cls == TokenTiming::Class::SUNG ||
        t.cls == TokenTiming::Class::RAPPED)
      ++lexical;
  }
  return make_ci(lexical / vocal_duration_s);
}

ValueWithCI<double>
syllables_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s) {
  if (vocal_duration_s <= 0.0) return make_ci(0.0);
  int syl = 0;
  for (const auto& t : tokens) syl += estimate_syllables(t.token);
  return make_ci(syl / vocal_duration_s);
}

ValueWithCI<double>
onset_density_per_sec(std::span<const TokenTiming> tokens, double vocal_duration_s) {
  if (vocal_duration_s <= 0.0) return make_ci(0.0);
  // Proxy: each token start is an onset
  return make_ci(static_cast<double>(tokens.size()) / vocal_duration_s);
}

double longest_sustained_note_s(std::span<const TokenTiming> tokens) {
  double best = 0.0;
  for (const auto& t : tokens)
    best = std::max(best, t.end_s - t.start_s);
  return best;
}

Delivery compute_delivery(std::span<const TokenTiming> tokens,
                          double vocal_duration_s) {
  Delivery d;
  d.words_per_sec           = words_per_sec(tokens, vocal_duration_s);
  d.syllables_per_sec       = syllables_per_sec(tokens, vocal_duration_s);
  d.onset_density_per_sec   = onset_density_per_sec(tokens, vocal_duration_s);
  d.longest_sustained_note_s = longest_sustained_note_s(tokens);
  d.syllables_estimator     = "vowel-group";
  return d;
}

}  // namespace lyrical_manager::metrics
