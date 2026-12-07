#include "lyrical_manager/metrics/keyness.hpp"
#include <cmath>
#include <algorithm>
#include <unordered_map>

namespace lyrical_manager::metrics {

namespace {
double xlogx(double x) { return x <= 0.0 ? 0.0 : x * std::log(x); }

double ll_one(int a, int b, int c, int d) {
  // a = target freq, b = ref freq, c = target size, d = ref size
  const double ea = c * (a + b) / static_cast<double>(c + d);
  const double eb = d * (a + b) / static_cast<double>(c + d);
  return 2.0 * (xlogx(a) - xlogx(ea) + xlogx(b) - xlogx(eb));
}

double p_value(double ll) {
  // Survival function of χ²(1): erfc(√(ll/2))
  return std::erfc(std::sqrt(std::max(ll, 0.0) / 2.0));
}
}  // namespace

std::optional<std::vector<KeynessItem>>
compute_keyness(std::span<const std::string> target_tokens,
                const std::map<std::string, int>& reference,
                double ll_threshold) {
  if (reference.empty() || target_tokens.empty()) return std::nullopt;

  std::unordered_map<std::string, int> tc;
  for (const auto& t : target_tokens) ++tc[t];
  const int c = static_cast<int>(target_tokens.size());
  int d = 0;
  for (const auto& [_, v] : reference) d += v;
  if (d == 0) return std::nullopt;

  std::vector<KeynessItem> out;
  for (const auto& [w, a] : tc) {
    int b = 0;
    auto it = reference.find(w);
    if (it != reference.end()) b = it->second;
    double ll = ll_one(a, b, c, d);
    if (ll >= ll_threshold) {
      KeynessItem item;
      item.word = w;
      item.LL = ll;
      item.p = p_value(ll);
      // direction: positive if over-represented in target
      const double rel_t = static_cast<double>(a) / c;
      const double rel_r = static_cast<double>(b) / d;
      item.direction = (rel_t >= rel_r) ? KeyDirection::POS : KeyDirection::NEG;
      out.push_back(item);
    }
  }
  std::sort(out.begin(), out.end(),
            [](const auto& x, const auto& y) { return x.LL > y.LL; });
  return out;
}

}  // namespace lyrical_manager::metrics
