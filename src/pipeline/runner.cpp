#include "lyrical_manager/pipeline/runner.hpp"
#include "lyrical_manager/pipeline/stages.hpp"
#include "lyrical_manager/metrics/diversity.hpp"
#include "lyrical_manager/metrics/delivery.hpp"
#include "lyrical_manager/metrics/repetition.hpp"
#include "lyrical_manager/metrics/keyness.hpp"
#include "lyrical_manager/metrics/lds.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace lyrical_manager::pipeline {

namespace {
std::string utc_now() {
  using clock = std::chrono::system_clock;
  auto t = clock::to_time_t(clock::now());
  std::tm tm{};
#if defined(_WIN32)
  gmtime_s(&tm, &t);
#else
  gmtime_r(&t, &tm);
#endif
  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
  return oss.str();
}

ValueWithCI<int> count_class(const std::vector<metrics::TokenTiming>& tokens,
                             metrics::TokenTiming::Class cls) {
  int v = 0;
  for (const auto& t : tokens) if (t.cls == cls) ++v;
  ValueWithCI<int> out;
  out.value = v;
  // Bootstrap-style interval from confidence (simplified)
  double mean_conf = 0.0;
  int n = 0;
  for (const auto& t : tokens) if (t.cls == cls) { mean_conf += t.confidence; ++n; }
  mean_conf = n ? mean_conf / n : 0.9;
  int half = static_cast<int>(std::round(v * (1.0 - mean_conf) * 0.5));
  out.ci95 = {std::max(0, v - half), v + half};
  out.provenance = Provenance::MEASURED;
  return out;
}
}  // namespace

Report run(const RunOptions& opts) {
  Report report;
  report.meta.file = opts.audio_path.filename().string();
  report.meta.generated_utc = utc_now();
  report.meta.models = nlohmann::json::object();

  // S1
  auto ing = ingest(opts.audio_path);
  if (!ing.ok) {
    report.warnings.push_back("S1 ingest failed: " + ing.error);
    report.coverage.status = CoverageStatus::UNRELIABLE;
    return report;
  }
  report.meta.duration_s = ing.duration_s;
  report.meta.lufs = ing.lufs;

  // S2
  auto sep = separate(opts.audio_path, opts.config);
  report.meta.models["separator"] = sep.model + "@" + sep.version;
  report.coverage.vocal_energy_ratio = sep.vocal_energy_ratio;
  if (sep.low_quality) {
    report.coverage.status = CoverageStatus::UNRELIABLE;
    report.warnings.push_back("ASR_UNRELIABLE: vocal energy < 20%");
  }

  // S3
  auto tr = transcribe(opts.audio_path, opts.config);  // stem path ignored in stub
  report.meta.models["asr"] = tr.model + "@" + tr.version;
  report.coverage.asr_coverage = tr.asr_coverage;

  // S4
  classify_tokens(tr.tokens, opts.config);

  // Counts
  report.counts.sung      = count_class(tr.tokens, metrics::TokenTiming::Class::SUNG);
  report.counts.rapped    = count_class(tr.tokens, metrics::TokenTiming::Class::RAPPED);
  report.counts.vocalized = count_class(tr.tokens, metrics::TokenTiming::Class::VOCALIZED);
  report.counts.ambiguous = count_class(tr.tokens, metrics::TokenTiming::Class::AMBIGUOUS);

  const int total = report.counts.sung.value + report.counts.rapped.value
                  + report.counts.vocalized.value + report.counts.ambiguous.value;
  report.coverage.ambiguous_share =
      total > 0 ? static_cast<double>(report.counts.ambiguous.value) / total : 0.0;

  if (report.coverage.status != CoverageStatus::UNRELIABLE) {
    if (tr.asr_coverage < 0.7)
      report.coverage.status = CoverageStatus::PROVISIONAL;
    else
      report.coverage.status = CoverageStatus::OK;
  }

  // Token list for lexical metrics (sung + rapped only for diversity)
  std::vector<std::string> lexical_tokens;
  for (const auto& t : tr.tokens) {
    if (t.cls == metrics::TokenTiming::Class::SUNG ||
        t.cls == metrics::TokenTiming::Class::RAPPED)
      lexical_tokens.push_back(t.token);
  }

  // S5
  report.diversity = metrics::compute_diversity(lexical_tokens);
  report.delivery  = metrics::compute_delivery(tr.tokens, ing.duration_s * 0.6);
  report.repetition = metrics::compute_repetition(tr.tokens, ing.duration_s);

  // Keyness
  if (opts.reference_corpus) {
    // Stub: load would parse a frequency table; here we leave null
    report.warnings.push_back("reference corpus path supplied but loader is stub; keyness skipped");
    report.keyness = std::nullopt;
  } else {
    report.keyness = std::nullopt;
    report.warnings.push_back("no reference corpus; keyness panel skipped");
  }

  // S6
  report.lds = metrics::compute_lds(report.diversity, report.delivery,
                                    report.repetition,
                                    report.coverage.ambiguous_share);

  return report;
}

}  // namespace lyrical_manager::pipeline
