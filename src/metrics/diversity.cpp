#include "lyrical_manager/metrics/diversity.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lyrical_manager::metrics {

double ttr(std::span<const std::string> tokens) {
  if (tokens.empty()) return 0.0;
  std::unordered_set<std::string> types(tokens.begin(), tokens.end());
  return static_cast<double>(types.size()) / static_cast<double>(tokens.size());
}

double mattr(std::span<const std::string> tokens, int window) {
  const int n = static_cast<int>(tokens.size());
  if (n == 0) return 0.0;
  if (n < window) return ttr(tokens);

  double sum = 0.0;
  for (int i = 0; i <= n - window; ++i) {
    std::unordered_set<std::string> s;
    for (int j = 0; j < window; ++j) s.insert(tokens[i + j]);
    sum += static_cast<double>(s.size()) / window;
  }
  return sum / (n - window + 1);
}

double mtld(std::span<const std::string> tokens, double threshold) {
  auto one_pass = [&](auto first, auto last) {
    double factors = 0.0;
    std::unordered_set<std::string> seen;
    int n = 0;
    for (auto it = first; it != last; ++it) {
      seen.insert(*it);
      ++n;
      if (static_cast<double>(seen.size()) / n <= threshold) {
        factors += 1.0;
        seen.clear();
        n = 0;
      }
    }
    if (n > 0) {
      double t = static_cast<double>(seen.size()) / n;
      factors += (1.0 - t) / (1.0 - threshold);
    }
    const int len = static_cast<int>(std::distance(first, last));
    return factors > 0.0 ? len / factors : static_cast<double>(len);
  };

  if (tokens.empty()) return 0.0;
  return 0.5 * (one_pass(tokens.begin(), tokens.end()) +
                one_pass(tokens.rbegin(), tokens.rend()));
}

double maas_a2(std::span<const std::string> tokens) {
  const int N = static_cast<int>(tokens.size());
  if (N <= 1) return 0.0;
  std::unordered_set<std::string> types(tokens.begin(), tokens.end());
  const int V = static_cast<int>(types.size());
  const double logN = std::log(static_cast<double>(N));
  const double logV = std::log(static_cast<double>(V));
  return (logN - logV) / (logN * logN);
}

double herdan_c(std::span<const std::string> tokens) {
  const int N = static_cast<int>(tokens.size());
  if (N <= 1) return 0.0;
  std::unordered_set<std::string> types(tokens.begin(), tokens.end());
  return std::log(static_cast<double>(types.size())) /
         std::log(static_cast<double>(N));
}

double yule_k(std::span<const std::string> tokens) {
  if (tokens.empty()) return 0.0;
  std::unordered_map<std::string, int> freq;
  for (const auto& t : tokens) ++freq[t];
  const int N = static_cast<int>(tokens.size());
  // frequency-of-frequencies
  std::map<int, int> r_fr;
  for (const auto& [_, c] : freq) ++r_fr[c];
  double sum_r2_fr = 0.0;
  for (const auto& [r, fr] : r_fr)
    sum_r2_fr += static_cast<double>(r) * r * fr;
  return 1e4 * (sum_r2_fr - N) / (static_cast<double>(N) * N);
}

double hapax_ratio(std::span<const std::string> tokens) {
  if (tokens.empty()) return 0.0;
  std::unordered_map<std::string, int> freq;
  for (const auto& t : tokens) ++freq[t];
  int f1 = 0;
  for (const auto& [_, c] : freq) if (c == 1) ++f1;
  return static_cast<double>(f1) / static_cast<double>(freq.size());
}

ZipfFit zipf_mandelbrot_mle(std::span<const std::string> tokens) {
  ZipfFit fit;
  if (tokens.empty()) return fit;

  std::unordered_map<std::string, int> freq;
  for (const auto& t : tokens) ++freq[t];

  // Rank by frequency descending
  std::vector<std::pair<int, std::string>> ranked;
  ranked.reserve(freq.size());
  for (const auto& [w, c] : freq) ranked.emplace_back(c, w);
  std::sort(ranked.begin(), ranked.end(),
            [](const auto& a, const auto& b) { return a.first > b.first; });

  const int K = static_cast<int>(ranked.size());
  std::vector<double> ranks(K), freqs(K);
  for (int i = 0; i < K; ++i) {
    ranks[i] = i + 1.0;
    freqs[i] = ranked[i].first;
  }
  const double total = std::accumulate(freqs.begin(), freqs.end(), 0.0);
  if (total <= 0.0 || K < 2) return fit;

  // Grid search MLE (alpha ∈ [0.6,1.4], beta ∈ [0,6])
  double best_ll = -1e300;
  double best_a = 1.0, best_b = 2.7;
  for (double a = 0.60; a <= 1.40 + 1e-9; a += 0.05) {
    for (double b = 0.0; b <= 6.0 + 1e-9; b += 0.25) {
      double Z = 0.0;
      for (int i = 0; i < K; ++i) Z += std::pow(ranks[i] + b, -a);
      if (Z <= 0.0 || !std::isfinite(Z)) continue;
      double ll = 0.0;
      bool ok = true;
      for (int i = 0; i < K; ++i) {
        double p = std::pow(ranks[i] + b, -a) / Z;
        if (p <= 0.0) { ok = false; break; }
        ll += freqs[i] * std::log(p);
      }
      if (ok && ll > best_ll) {
        best_ll = ll;
        best_a = a;
        best_b = b;
      }
    }
  }
  fit.alpha = best_a;
  fit.beta  = best_b;
  fit.loglik = best_ll;
  fit.fit_method = "MLE";
  return fit;
}

Diversity compute_diversity(std::span<const std::string> tokens) {
  Diversity d;
  d.N = static_cast<int>(tokens.size());
  std::unordered_set<std::string> types(tokens.begin(), tokens.end());
  d.V = static_cast<int>(types.size());
  d.TTR = ttr(tokens);
  d.MATTR50 = mattr(tokens, 50);
  d.MTLD = mtld(tokens);
  d.Maas_a2 = maas_a2(tokens);
  d.Herdan_C = herdan_c(tokens);
  d.Yule_K = yule_k(tokens);
  d.hapax_ratio = hapax_ratio(tokens);
  d.zipf = zipf_mandelbrot_mle(tokens);
  return d;
}

}  // namespace lyrical_manager::metrics
