#include "lyrical_manager/metrics/syllables.hpp"
#include <cctype>

namespace lyrical_manager::metrics {

int estimate_syllables(std::string_view token) {
  if (token.empty()) return 0;
  int count = 0;
  bool in_vowel = false;
  for (char c : token) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const bool is_vowel = (c == 'a' || c == 'e' || c == 'i' ||
                           c == 'o' || c == 'u' || c == 'y');
    if (is_vowel && !in_vowel) {
      ++count;
      in_vowel = true;
    } else if (!is_vowel) {
      in_vowel = false;
    }
  }
  // Silent-e heuristic: if ends with 'e' and count > 1, subtract one
  if (count > 1 && !token.empty()) {
    char last = static_cast<char>(std::tolower(static_cast<unsigned char>(token.back())));
    if (last == 'e') --count;
  }
  return count > 0 ? count : 1;
}

}  // namespace lyrical_manager::metrics
