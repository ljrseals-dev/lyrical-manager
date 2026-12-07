#pragma once

#include "lyrical_manager/config.hpp"
#include "lyrical_manager/models/report.hpp"
#include <filesystem>
#include <optional>
#include <string>

namespace lyrical_manager::pipeline {

struct RunOptions {
  std::filesystem::path audio_path;
  std::optional<std::filesystem::path> lyrics_path;
  std::optional<std::filesystem::path> reference_corpus;  // frequency table
  Config config = default_config();
  std::filesystem::path out_dir = "results";
};

/// Execute S1–S7. Returns the complete Report.
/// Stubs produce realistic synthetic data when real models are unavailable.
[[nodiscard]] Report run(const RunOptions& opts);

}  // namespace lyrical_manager::pipeline
