#include "lyrical_manager/metrics/diversity.hpp"
#include "lyrical_manager/metrics/syllables.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

int main() {
  using namespace lyrical_manager::metrics;

  // Syllables
  assert(estimate_syllables("city") == 2);
  assert(estimate_syllables("a") == 1);
  assert(estimate_syllables("through") >= 1);

  // Diversity on a tiny corpus
  std::vector<std::string> toks = {
    "the", "neon", "lights", "the", "neon", "city", "yeah", "oh"
  };
  auto d = compute_diversity(toks);
  assert(d.N == 8);
  assert(d.V == 6);
  assert(d.TTR > 0.7 && d.TTR < 0.8);
  assert(d.zipf.fit_method == "MLE");
  assert(d.zipf.alpha > 0.0);

  // Yule K is zero when all unique
  std::vector<std::string> unique = {"a","b","c","d","e","f","g","h"};
  assert(yule_k(unique) == 0.0);

  std::cout << "test_metrics: OK  (N=" << d.N << " V=" << d.V
            << " TTR=" << d.TTR << " α̂=" << d.zipf.alpha << ")\n";
  return 0;
}
