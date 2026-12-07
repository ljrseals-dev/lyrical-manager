#include "lyrical_manager/metrics/repetition.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace lyrical_manager::metrics {

Repetition compute_repetition(std::span<const TokenTiming> tokens,
                              double song_duration_s) {
  Repetition r;
  if (tokens.empty() || song_duration_s <= 0.0) return r;

  // Simple 3-gram self-similarity over 4-second windows
  constexpr double WIN = 4.0;
  const int n_windows = std::max(1, static_cast<int>(song_duration_s / WIN));

  auto window_tokens = [&](int wi) {
    double t0 = wi * WIN, t1 = t0 + WIN;
    std::vector<std::string> out;
    for (const auto& tok : tokens)
      if (tok.start_s >= t0 && tok.start_s < t1) out.push_back(tok.token);
    return out;
  };

  auto trigrams = [](const std::vector<std::string>& toks) {
    std::map<std::string, double> v;
    for (size_t i = 0; i + 2 < toks.size(); ++i)
      v[toks[i] + "|" + toks[i+1] + "|" + toks[i+2]] += 1.0;
    // L2-normalize
    double norm = 0.0;
    for (const auto& [_, c] : v) norm += c * c;
    norm = std::sqrt(norm);
    if (norm > 0.0) for (auto& [_, c] : v) c /= norm;
    return v;
  };

  double peak = 0.0;
  int chorus_blocks = 0;
  for (int i = 0; i < n_windows; ++i) {
    auto vi = trigrams(window_tokens(i));
    for (int j = i + 1; j < n_windows; ++j) {
      auto vj = trigrams(window_tokens(j));
      double cos = 0.0;
      for (const auto& [k, a] : vi) {
        auto it = vj.find(k);
        if (it != vj.end()) cos += a * it->second;
      }
      peak = std::max(peak, cos);
      if (cos > 0.8) ++chorus_blocks;
    }
  }
  r.self_similarity_peak = peak;
  r.chorus_count = std::max(1, chorus_blocks / std::max(1, n_windows / 2));
  r.longest_repeat_run_s = r.chorus_count * WIN * 0.5;  // heuristic
  return r;
}

}  // namespace lyrical_manager::metrics
