#include "lyrical_manager/models/report.hpp"
#include "lyrical_manager/pipeline/runner.hpp"
#include <cassert>
#include <iostream>
#include <filesystem>
#include <fstream>

int main() {
  using namespace lyrical_manager;

  // Create a dummy audio path (ingest stub doesn't need a real file if we
  // force a temporary path that we create empty)
  auto tmp = std::filesystem::temp_directory_path() / "lyrical_manager_test.wav";
  { std::ofstream(tmp) << "fake"; }

  pipeline::RunOptions opts;
  opts.audio_path = tmp;
  opts.out_dir = std::filesystem::temp_directory_path() / "lyrical_manager_out";

  auto report = pipeline::run(opts);
  auto err = validate_report(report);
  assert(err.empty() && "report must pass honesty validators");

  assert(report.lds.label == "heuristic composite; not a chart prediction");
  assert(report.counts.sung.ci95[0] <= report.counts.sung.ci95[1]);
  assert(report.diversity.N >= report.diversity.V);
  assert(report.coverage.asr_coverage >= 0.0 && report.coverage.asr_coverage <= 1.0);

  nlohmann::json j;
  to_json(j, report);
  assert(j.contains("lds"));
  assert(j["lds"]["label"] == "heuristic composite; not a chart prediction");
  assert(j.contains("counts"));
  assert(j["counts"]["sung"].contains("ci95"));

  std::cout << "test_schema: OK\n";
  std::filesystem::remove(tmp);
  return 0;
}
