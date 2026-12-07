#pragma once

#include "lyrical_manager/config.hpp"
#include "lyrical_manager/metrics/delivery.hpp"
#include "lyrical_manager/models/report.hpp"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace lyrical_manager::pipeline {

struct IngestResult {
  double duration_s   = 0.0;
  int    sample_rate  = 22050;
  double lufs         = -14.0;
  bool   ok           = true;
  std::string error;
};

struct SeparateResult {
  double      vocal_energy_ratio = 0.0;
  std::string model;
  std::string version;
  bool        low_quality = false;  // < 20 %
};

struct TranscribeResult {
  std::vector<metrics::TokenTiming> tokens;
  std::string model;
  std::string version;
  std::string language = "en";
  double      asr_coverage = 0.0;  // fraction of vocal duration covered
};

// S1
[[nodiscard]] IngestResult ingest(const std::filesystem::path& audio_path);

// S2
[[nodiscard]] SeparateResult separate(const std::filesystem::path& audio_path,
                                      const Config& cfg);

// S3
[[nodiscard]] TranscribeResult transcribe(const std::filesystem::path& vocal_stem,
                                          const Config& cfg);

// S4 — classify tokens in-place
void classify_tokens(std::vector<metrics::TokenTiming>& tokens,
                     const Config& cfg);

}  // namespace lyrical_manager::pipeline
