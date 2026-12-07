#include "lyrical_manager/models/report.hpp"
#include <sstream>
#include <iomanip>

namespace lyrical_manager {

namespace {

template <typename T>
nlohmann::json value_ci_to_json(const ValueWithCI<T>& v) {
  return nlohmann::json{
    {"value", v.value},
    {"ci95", nlohmann::json::array({v.ci95[0], v.ci95[1]})},
    {"provenance", v.provenance}
  };
}

}  // namespace

void to_json(nlohmann::json& j, const Report& r) {
  j = nlohmann::json::object();

  j["meta"] = {
    {"file", r.meta.file},
    {"duration_s", r.meta.duration_s},
    {"lufs", r.meta.lufs ? nlohmann::json(*r.meta.lufs) : nlohmann::json(nullptr)},
    {"models", r.meta.models},
    {"generated_utc", r.meta.generated_utc}
  };

  j["coverage"] = {
    {"asr_coverage", r.coverage.asr_coverage},
    {"vocal_energy_ratio", r.coverage.vocal_energy_ratio},
    {"ambiguous_share", r.coverage.ambiguous_share},
    {"status", r.coverage.status}
  };

  j["counts"] = {
    {"sung", value_ci_to_json(r.counts.sung)},
    {"rapped", value_ci_to_json(r.counts.rapped)},
    {"vocalized", value_ci_to_json(r.counts.vocalized)},
    {"ambiguous", value_ci_to_json(r.counts.ambiguous)}
  };

  nlohmann::json syl = value_ci_to_json(r.delivery.syllables_per_sec);
  syl["estimator"] = r.delivery.syllables_estimator;

  j["delivery"] = {
    {"words_per_sec", value_ci_to_json(r.delivery.words_per_sec)},
    {"syllables_per_sec", syl},
    {"onset_density_per_sec", value_ci_to_json(r.delivery.onset_density_per_sec)},
    {"longest_sustained_note_s", r.delivery.longest_sustained_note_s}
  };

  j["diversity"] = {
    {"N", r.diversity.N},
    {"V", r.diversity.V},
    {"TTR", r.diversity.TTR},
    {"MATTR50", r.diversity.MATTR50},
    {"MTLD", r.diversity.MTLD},
    {"Maas_a2", r.diversity.Maas_a2},
    {"Herdan_C", r.diversity.Herdan_C},
    {"Yule_K", r.diversity.Yule_K},
    {"hapax_ratio", r.diversity.hapax_ratio},
    {"zipf", {
      {"alpha", r.diversity.zipf.alpha},
      {"beta", r.diversity.zipf.beta},
      {"loglik", r.diversity.zipf.loglik},
      {"fit_method", r.diversity.zipf.fit_method}
    }}
  };

  j["repetition"] = {
    {"chorus_count", r.repetition.chorus_count},
    {"longest_repeat_run_s", r.repetition.longest_repeat_run_s},
    {"self_similarity_peak", r.repetition.self_similarity_peak}
  };

  j["lds"] = {
    {"score", r.lds.score},
    {"band", r.lds.band},
    {"label", r.lds.label},
    {"weights", {
      {"MTLD", r.lds.weights.MTLD},
      {"TTR", r.lds.weights.TTR},
      {"WPS", r.lds.weights.WPS},
      {"rep", r.lds.weights.rep},
      {"ambig", r.lds.weights.ambig}
    }}
  };

  j["warnings"] = r.warnings;

  if (r.keyness) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& k : *r.keyness) {
      arr.push_back({
        {"word", k.word},
        {"LL", k.LL},
        {"p", k.p},
        {"direction", k.direction}
      });
    }
    j["keyness"] = arr;
  } else {
    j["keyness"] = nullptr;
  }
}

void from_json(const nlohmann::json& /*j*/, Report& /*r*/) {
  // Full from_json omitted for skeleton; write path is primary.
}

std::string validate_report(const Report& r) {
  if (r.lds.label != "heuristic composite; not a chart prediction")
    return "lds.label must be exactly the required disclaimer string";
  if (r.counts.sung.ci95[0] > r.counts.sung.ci95[1])
    return "sung ci95 inverted";
  if (r.coverage.asr_coverage < 0.0 || r.coverage.asr_coverage > 1.0)
    return "asr_coverage out of [0,1]";
  return {};
}

std::string plain_language_summary(const Report& r) {
  std::ostringstream oss;
  oss << "Track \"" << r.meta.file << "\" (" << std::fixed << std::setprecision(1)
      << r.meta.duration_s << " s) was measured with ASR coverage "
      << std::setprecision(0) << (r.coverage.asr_coverage * 100) << "%. "
      << "Sung tokens: " << r.counts.sung.value
      << " [" << r.counts.sung.ci95[0] << ", " << r.counts.sung.ci95[1] << "], "
      << "rapped: " << r.counts.rapped.value
      << ", non-lexical vocalizations: " << r.counts.vocalized.value
      << ". Vocabulary size V = " << r.diversity.V
      << " (TTR = " << std::setprecision(3) << r.diversity.TTR
      << ", MTLD = " << std::setprecision(1) << r.diversity.MTLD << "). "
      << "Lexical Delivery Score = " << std::setprecision(2) << r.lds.score
      << " (" << nlohmann::json(r.lds.band).get<std::string>()
      << "); " << r.lds.label << ".";
  return oss.str();
}

}  // namespace lyrical_manager
