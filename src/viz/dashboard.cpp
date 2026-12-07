#include "lyrical_manager/viz/dashboard.hpp"
#include "lyrical_manager/config.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>

namespace lyrical_manager::viz {

namespace {

std::string esc(const std::string& s) {
  std::string o;
  for (char c : s) {
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

std::string panel_rect(int col, int row, const std::string& title,
                       const std::string& body, const std::string& accent) {
  const int x = 20 + col * 320;
  const int y = 80 + row * 220;
  std::ostringstream oss;
  oss << "<rect x=\"" << x << "\" y=\"" << y
      << "\" width=\"300\" height=\"200\" rx=\"8\" fill=\"#FFFFFF\" "
      << "stroke=\"" << accent << "\" stroke-width=\"2\"/>\n"
      << "<text x=\"" << (x + 12) << "\" y=\"" << (y + 24)
      << "\" font-family=\"sans-serif\" font-size=\"13\" font-weight=\"600\" fill=\"#000\">"
      << esc(title) << "</text>\n"
      << "<text x=\"" << (x + 12) << "\" y=\"" << (y + 60)
      << "\" font-family=\"sans-serif\" font-size=\"28\" font-weight=\"700\" fill=\""
      << accent << "\">" << body << "</text>\n";
  return oss.str();
}

}  // namespace

std::filesystem::path
render_dashboard(const Report& report, const std::filesystem::path& out_dir) {
  std::filesystem::create_directories(out_dir);
  auto path = out_dir / "dashboard.svg";

  std::ostringstream svg;
  svg << R"(<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="980" height="760" viewBox="0 0 980 760">
<rect width="980" height="760" fill="#FFFFFF"/>
)";

  // Header strip
  std::string status_color = std::string(Palette::header_ok);
  if (report.coverage.status == CoverageStatus::PROVISIONAL)
    status_color = std::string(Palette::header_prov);
  else if (report.coverage.status == CoverageStatus::UNRELIABLE)
    status_color = std::string(Palette::header_unrel);

  svg << "<rect x=\"0\" y=\"0\" width=\"980\" height=\"60\" fill=\"" << status_color << "\" opacity=\"0.15\"/>\n"
      << "<text x=\"20\" y=\"28\" font-family=\"sans-serif\" font-size=\"16\" font-weight=\"700\" fill=\"#000\">"
      << esc(report.meta.file) << "  ·  "
      << std::fixed << std::setprecision(1) << report.meta.duration_s << " s  ·  "
      << "status: " << nlohmann::json(report.coverage.status).get<std::string>()
      << "  ·  ASR coverage " << std::setprecision(0)
      << (report.coverage.asr_coverage * 100) << "%</text>\n";

  if (!report.warnings.empty()) {
    svg << "<text x=\"20\" y=\"50\" font-family=\"sans-serif\" font-size=\"11\" fill=\"#666\">"
        << esc(report.warnings.front()) << "</text>\n";
  }

  // Panel 1 — Unique words V
  {
    std::ostringstream body;
    body << report.diversity.V
         << "  <tspan font-size=\"14\" fill=\"#666\">["
         << report.counts.sung.ci95[0] + report.counts.rapped.ci95[0]
         << "–"
         << report.counts.sung.ci95[1] + report.counts.rapped.ci95[1]
         << "]</tspan>";
    svg << panel_rect(0, 0, "1 · Unique words V", body.str(),
                      std::string(Palette::diversity));
  }

  // Panel 2 — TTR
  {
    std::ostringstream body;
    body << std::fixed << std::setprecision(3) << report.diversity.TTR
         << "  <tspan font-size=\"12\" fill=\"#666\">gate ≥ 0.45</tspan>";
    svg << panel_rect(1, 0, "2 · TTR vs gate", body.str(),
                      std::string(Palette::diversity));
  }

  // Panel 3 — Delivery density
  {
    std::ostringstream body;
    body << std::fixed << std::setprecision(2)
         << report.delivery.words_per_sec.value << " w/s";
    svg << panel_rect(2, 0, "3 · Delivery density (words/s)", body.str(),
                      std::string(Palette::sung));
  }

  // Panel 4 — Vocab growth (N, V)
  {
    std::ostringstream body;
    body << "N=" << report.diversity.N << "  V=" << report.diversity.V;
    svg << panel_rect(0, 1, "4 · Vocabulary growth", body.str(),
                      std::string(Palette::diversity));
  }

  // Panel 5 — Zipf
  {
    std::ostringstream body;
    body << "α̂=" << std::fixed << std::setprecision(2)
         << report.diversity.zipf.alpha
         << "  β̂=" << report.diversity.zipf.beta;
    svg << panel_rect(1, 1, "5 · Frequency spectrum (Zipf–Mandelbrot)", body.str(),
                      std::string(Palette::diversity));
  }

  // Panel 6 — What is vocalized
  {
    std::ostringstream body;
    body << "S " << report.counts.sung.value
         << "  R " << report.counts.rapped.value
         << "  V " << report.counts.vocalized.value
         << "  A " << report.counts.ambiguous.value;
    svg << panel_rect(2, 1, "6 · What is vocalized", body.str(),
                      std::string(Palette::vocalized));
  }

  // Panel 7 — Repetition
  {
    std::ostringstream body;
    body << "chorus×" << report.repetition.chorus_count
         << "  peak " << std::fixed << std::setprecision(2)
         << report.repetition.self_similarity_peak;
    svg << panel_rect(0, 2, "7 · Repetition", body.str(),
                      std::string(Palette::repetition));
  }

  // Panel 8 — Keyness
  {
    std::string body = report.keyness ? "key words present" : "skipped (no corpus)";
    svg << panel_rect(1, 2, "8 · Characteristic words", body,
                      std::string(Palette::keyness_pos));
  }

  // Panel 9 — Scorecard
  {
    std::ostringstream body;
    body << std::fixed << std::setprecision(2) << report.lds.score
         << "  <tspan font-size=\"11\" fill=\"#666\">"
         << nlohmann::json(report.lds.band).get<std::string>()
         << "</tspan>";
    svg << panel_rect(2, 2, "9 · Scorecard (LDS)", body.str(),
                      std::string(Palette::score));
    // Disclaimer under panel
    svg << "<text x=\"672\" y=\"720\" font-family=\"sans-serif\" font-size=\"9\" fill=\"#666\">"
        << esc(report.lds.label) << "</text>\n";
  }

  svg << "</svg>\n";

  std::ofstream ofs(path);
  ofs << svg.str();
  return path;
}

}  // namespace lyrical_manager::viz
