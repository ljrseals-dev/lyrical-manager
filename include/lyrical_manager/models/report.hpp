#pragma once

#include "json.hpp"
#include <array>
#include <optional>
#include <string>
#include <vector>

namespace lyrical_manager {

// ---------------------------------------------------------------------------
// Appendix E — JSON report schema (C++ structs + nlohmann::json)
// Honesty validators live in the free functions below.
// ---------------------------------------------------------------------------

enum class CoverageStatus { OK, PROVISIONAL, UNRELIABLE };
enum class Provenance    { MEASURED, PROVIDED, INFERRED };
enum class KeyDirection  { POS, NEG };
enum class LdsBand       { SPARSE, TYPICAL, DENSE, VERY_DENSE };

NLOHMANN_JSON_SERIALIZE_ENUM(CoverageStatus, {
  {CoverageStatus::OK, "OK"},
  {CoverageStatus::PROVISIONAL, "PROVISIONAL"},
  {CoverageStatus::UNRELIABLE, "UNRELIABLE"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(Provenance, {
  {Provenance::MEASURED, "MEASURED"},
  {Provenance::PROVIDED, "PROVIDED"},
  {Provenance::INFERRED, "INFERRED"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(KeyDirection, {
  {KeyDirection::POS, "pos"},
  {KeyDirection::NEG, "neg"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(LdsBand, {
  {LdsBand::SPARSE, "sparse"},
  {LdsBand::TYPICAL, "typical"},
  {LdsBand::DENSE, "dense"},
  {LdsBand::VERY_DENSE, "very_dense"},
})

template <typename T>
struct ValueWithCI {
  T                 value{};
  std::array<T, 2>  ci95{};
  Provenance        provenance = Provenance::MEASURED;
};

struct Meta {
  std::string                     file;
  double                          duration_s = 0.0;
  std::optional<double>           lufs;
  nlohmann::json                  models = nlohmann::json::object();
  std::string                     generated_utc;
};

struct Coverage {
  double          asr_coverage        = 0.0;
  double          vocal_energy_ratio  = 0.0;
  double          ambiguous_share     = 0.0;
  CoverageStatus  status              = CoverageStatus::OK;
};

struct Delivery {
  ValueWithCI<double> words_per_sec;
  ValueWithCI<double> syllables_per_sec;
  ValueWithCI<double> onset_density_per_sec;
  double              longest_sustained_note_s = 0.0;
  std::string         syllables_estimator = "vowel-group";
};

struct ZipfFit {
  double      alpha = 1.0;
  double      beta  = 2.7;
  double      loglik = 0.0;
  std::string fit_method = "MLE";
};

struct Diversity {
  int     N = 0;
  int     V = 0;
  double  TTR = 0.0;
  double  MATTR50 = 0.0;
  double  MTLD = 0.0;
  double  Maas_a2 = 0.0;
  double  Herdan_C = 0.0;
  double  Yule_K = 0.0;
  double  hapax_ratio = 0.0;
  ZipfFit zipf;
};

struct Repetition {
  int    chorus_count = 0;
  double longest_repeat_run_s = 0.0;
  double self_similarity_peak = 0.0;
};

struct KeynessItem {
  std::string  word;
  double       LL = 0.0;
  double       p  = 0.0;
  KeyDirection direction = KeyDirection::POS;
};

struct LdsWeights {
  double MTLD  = 0.4;
  double TTR   = 0.3;
  double WPS   = 0.2;
  double rep   = -0.2;
  double ambig = -0.1;
};

struct LDS {
  double      score = 0.0;
  LdsBand     band  = LdsBand::TYPICAL;
  std::string label = "heuristic composite; not a chart prediction";
  LdsWeights  weights;
};

struct Counts {
  ValueWithCI<int> sung;
  ValueWithCI<int> rapped;
  ValueWithCI<int> vocalized;
  ValueWithCI<int> ambiguous;
};

struct Report {
  Meta                        meta;
  Coverage                    coverage;
  Counts                      counts;
  Delivery                    delivery;
  Diversity                   diversity;
  Repetition                  repetition;
  std::optional<std::vector<KeynessItem>> keyness;  // null → reason in warnings
  LDS                         lds;
  std::vector<std::string>    warnings;
};

// Serialization
void to_json(nlohmann::json& j, const Report& r);
void from_json(const nlohmann::json& j, Report& r);

// Honesty validators — return empty string on success, error message otherwise
[[nodiscard]] std::string validate_report(const Report& r);

// Pretty-print summary paragraph (plain-language, ≤8 consecutive words quoted)
[[nodiscard]] std::string plain_language_summary(const Report& r);

}  // namespace lyrical_manager
