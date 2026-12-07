#pragma once

#include <array>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace lyrical_manager {

// ---------------------------------------------------------------------------
// Appendix B — default configuration
// ---------------------------------------------------------------------------
struct PipelineConfig {
  std::string asr_model        = "whisper-large-v3";
  std::string separator        = "demucs-htdemucs";
  double      confidence_floor = 0.0;
  std::string ambiguous_policy = "exclude_from_sung_and_rap";
};

struct GateConfig {
  double min_ttr       = 0.45;
  int    min_ndw100    = 60;
  double max_maas_a2   = 0.15;
  double ll_threshold  = 10.83;  // chi-square df=1, p<0.001
};

struct ZipfConfig {
  double      alpha = 1.0;
  double      beta  = 2.7;
  std::string fit   = "MLE";
};

struct BootstrapConfig {
  int    n_resamples = 2000;
  double ci          = 0.95;
};

struct Config {
  PipelineConfig  pipeline;
  GateConfig      gates;
  ZipfConfig      zipf;
  BootstrapConfig bootstrap;
};

inline Config default_config() { return Config{}; }

// ---------------------------------------------------------------------------
// Appendix D.1 — Okabe-Ito palette (fixed semantic roles)
// ---------------------------------------------------------------------------
struct Palette {
  static constexpr std::string_view sung         = "#56B4E9";  // sky blue
  static constexpr std::string_view rapped       = "#E69F00";  // orange
  static constexpr std::string_view vocalized    = "#009E73";  // green
  static constexpr std::string_view ambiguous    = "#CC79A7";  // pink
  static constexpr std::string_view diversity    = "#0072B2";  // blue
  static constexpr std::string_view repetition   = "#D55E00";  // vermillion
  static constexpr std::string_view keyness_pos  = "#0072B2";
  static constexpr std::string_view keyness_neg  = "#D55E00";
  static constexpr std::string_view score        = "#F0E442";  // yellow
  static constexpr std::string_view background   = "#FFFFFF";
  static constexpr std::string_view text         = "#000000";
  static constexpr std::string_view muted        = "#666666";
  static constexpr std::string_view header_ok    = "#009E73";
  static constexpr std::string_view header_prov  = "#E69F00";
  static constexpr std::string_view header_unrel = "#D55E00";
};

// Panel titles (Appendix D.2)
inline const std::array<std::string_view, 9> PANEL_TITLES = {
  "Unique words V",
  "TTR vs gate",
  "Delivery density (words/s)",
  "Vocabulary growth (cumulative types)",
  "Frequency spectrum (Zipf–Mandelbrot)",
  "What is vocalized",
  "Repetition heatmap",
  "Characteristic words",
  "Scorecard (LDS)"
};

// ---------------------------------------------------------------------------
// Appendix A — non-lexical whitelist
// ---------------------------------------------------------------------------
inline const std::unordered_set<std::string> NON_LEXICAL_WHITELIST = {
  "oh", "ooh", "ohh", "ah", "ahh", "yeah", "yea", "yeh",
  "la", "na", "nah", "hey", "whoa", "woah", "mmm", "hmm",
  "uh", "uh-huh", "ay", "ayy", "eh", "eh-eh", "da", "dum",
  "doo", "sha", "shh"
};

}  // namespace lyrical_manager
