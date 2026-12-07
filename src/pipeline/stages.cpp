#include "lyrical_manager/pipeline/stages.hpp"
#include "lyrical_manager/config.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <random>

namespace lyrical_manager::pipeline {

IngestResult ingest(const std::filesystem::path& audio_path) {
  IngestResult r;
  if (!std::filesystem::exists(audio_path)) {
    r.ok = false;
    r.error = "file not found: " + audio_path.string();
    return r;
  }
  // Stub: pretend we decoded mono 22.05 kHz float32
  // Real implementation would use libsndfile / ffmpeg / etc.
  r.duration_s  = 210.0;   // synthetic 3:30
  r.sample_rate = 22050;
  r.lufs        = -11.5;
  r.ok          = true;
  return r;
}

SeparateResult separate(const std::filesystem::path& /*audio_path*/,
                        const Config& cfg) {
  SeparateResult r;
  r.model   = cfg.pipeline.separator;
  r.version = "stub-0.1";
  r.vocal_energy_ratio = 0.42;  // healthy
  r.low_quality = r.vocal_energy_ratio < 0.20;
  return r;
}

TranscribeResult transcribe(const std::filesystem::path& /*vocal_stem*/,
                            const Config& cfg) {
  TranscribeResult r;
  r.model    = cfg.pipeline.asr_model;
  r.version  = "stub-0.1";
  r.language = "en";

  // Synthetic tokens (realistic mix of sung / rapped / vocalized)
  // In production replace with Whisper-class word-level output.
  struct Seed { const char* tok; double start; double dur; double conf; };
  static const Seed seeds[] = {
    {"neon", 0.5, 0.4, 0.92}, {"lights", 1.0, 0.5, 0.88},
    {"yeah", 1.6, 0.3, 0.95}, {"in", 2.0, 0.2, 0.90},
    {"the", 2.3, 0.2, 0.97}, {"city", 2.6, 0.5, 0.85},
    {"oh", 3.2, 0.6, 0.99}, {"gravity", 4.0, 0.6, 0.80},
    {"pulls", 4.7, 0.4, 0.87}, {"me", 5.2, 0.3, 0.93},
    {"down", 5.6, 0.5, 0.91}, {"la", 6.5, 0.4, 0.98},
    {"la", 7.0, 0.4, 0.98}, {"midnight", 8.0, 0.6, 0.84},
    {"chrome", 8.8, 0.5, 0.79}, {"echo", 9.5, 0.5, 0.86},
    {"yeah", 10.2, 0.3, 0.96}, {"runaway", 11.0, 0.7, 0.82},
    {"heartbeat", 12.0, 0.6, 0.88}, {"thunder", 12.8, 0.5, 0.90},
    {"oh", 13.5, 0.5, 0.99}, {"whoa", 14.2, 0.6, 0.97},
    {"velvet", 15.0, 0.5, 0.81}, {"static", 15.7, 0.5, 0.83},
    {"wildfire", 16.5, 0.7, 0.78}, {"marigold", 17.4, 0.6, 0.85},
  };

  // Repeat pattern a few times to fill ~3:30
  for (int rep = 0; rep < 12; ++rep) {
    double offset = rep * 17.5;
    for (const auto& s : seeds) {
      metrics::TokenTiming t;
      t.token = s.tok;
      t.start_s = offset + s.start;
      t.end_s   = t.start_s + s.dur;
      t.confidence = s.conf;
      // provisional class; S4 will refine
      t.cls = metrics::TokenTiming::Class::SUNG;
      r.tokens.push_back(t);
    }
  }
  r.asr_coverage = 0.88;
  return r;
}

void classify_tokens(std::vector<metrics::TokenTiming>& tokens,
                     const Config& /*cfg*/) {
  for (auto& t : tokens) {
    std::string lower = t.token;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (NON_LEXICAL_WHITELIST.count(lower)) {
      t.cls = metrics::TokenTiming::Class::VOCALIZED;
      continue;
    }
    // Heuristic: short duration + high onset density proxy → rapped
    double dur = t.end_s - t.start_s;
    if (dur < 0.35 && t.confidence > 0.85) {
      t.cls = metrics::TokenTiming::Class::RAPPED;
    } else if (dur > 0.8) {
      // elongated → possible vocalized or ambiguous
      t.cls = metrics::TokenTiming::Class::AMBIGUOUS;
    } else {
      t.cls = metrics::TokenTiming::Class::SUNG;
    }
  }
}

}  // namespace lyrical_manager::pipeline
