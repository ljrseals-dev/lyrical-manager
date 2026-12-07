#pragma once

#include "lyrical_manager/models/report.hpp"
#include <filesystem>
#include <string>

namespace lyrical_manager::viz {

/// Render the nine-panel dashboard as an SVG file (colorfully simple,
/// Okabe-Ito palette, 3×3 grid). Reads numbers ONLY from the Report.
/// Returns path to the written file.
[[nodiscard]] std::filesystem::path
render_dashboard(const Report& report, const std::filesystem::path& out_dir);

}  // namespace lyrical_manager::viz
