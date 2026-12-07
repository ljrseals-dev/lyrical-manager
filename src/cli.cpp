#include "lyrical_manager/pipeline/runner.hpp"
#include "lyrical_manager/viz/dashboard.hpp"
#include "lyrical_manager/models/report.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void usage(const char* prog) {
  std::cerr
    << "Usage: " << prog << " analyze <audio> [--out DIR] [--lyrics PATH] [--ref PATH]\n"
    << "\n"
    << "  analyze   Run the full S1–S7 pipeline (stubs produce synthetic data)\n"
    << "  --out     Output directory (default: results/)\n"
    << "  --lyrics  Optional lyric sheet for forced alignment (not used to overwrite ASR)\n"
    << "  --ref     Optional reference frequency table for keyness\n"
    << "\n"
    << "Deliverables written to the output directory:\n"
    << "  report.json   structured measurements (source of truth)\n"
    << "  dashboard.svg nine-panel color-coded view of the report\n"
    << "  summary.txt   one-paragraph plain-language summary\n";
}

int main(int argc, char** argv) {
  if (argc < 3 || std::string(argv[1]) != "analyze") {
    usage(argv[0]);
    return 1;
  }

  lyrical_manager::pipeline::RunOptions opts;
  opts.audio_path = argv[2];

  for (int i = 3; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--out" && i + 1 < argc) opts.out_dir = argv[++i];
    else if (a == "--lyrics" && i + 1 < argc) opts.lyrics_path = argv[++i];
    else if (a == "--ref" && i + 1 < argc) opts.reference_corpus = argv[++i];
    else {
      std::cerr << "Unknown argument: " << a << "\n";
      usage(argv[0]);
      return 1;
    }
  }

  std::cout << "LYRICAL MANAGER (C++23) — measuring instrument, not a critic.\n"
            << "Audio: " << opts.audio_path << "\n";

  auto report = lyrical_manager::pipeline::run(opts);

  auto err = lyrical_manager::validate_report(report);
  if (!err.empty()) {
    std::cerr << "Validation error: " << err << "\n";
    return 2;
  }

  fs::create_directories(opts.out_dir);

  // report.json
  {
    nlohmann::json j;
    lyrical_manager::to_json(j, report);
    auto p = opts.out_dir / "report.json";
    std::ofstream(p) << j.dump(2) << "\n";
    std::cout << "Wrote " << p << "\n";
  }

  // dashboard.svg
  {
    auto p = lyrical_manager::viz::render_dashboard(report, opts.out_dir);
    std::cout << "Wrote " << p << "\n";
  }

  // summary.txt
  {
    auto p = opts.out_dir / "summary.txt";
    std::ofstream(p) << lyrical_manager::plain_language_summary(report) << "\n";
    std::cout << "Wrote " << p << "\n";
  }

  std::cout << "\nStatus: "
            << nlohmann::json(report.coverage.status).get<std::string>()
            << "  |  V=" << report.diversity.V
            << "  |  LDS=" << report.lds.score
            << " (" << nlohmann::json(report.lds.band).get<std::string>() << ")\n"
            << report.lds.label << "\n";
  return 0;
}
