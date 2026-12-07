#include "lyrical_manager/metrics/lds.hpp"
#include <cmath>

namespace lyrical_manager::metrics {

namespace {
// Default standardization anchors (documented synthetic defaults when no corpus)
constexpr double MTLD_MU = 80.0,  MTLD_SIG = 40.0;
constexpr double TTR_MU  = 0.50,  TTR_SIG  = 0.12;
constexpr double WPS_MU  = 2.5,   WPS_SIG  = 1.0;
constexpr double REP_MU  = 0.4,   REP_SIG  = 0.25;
constexpr double AMB_MU  = 0.10,  AMB_SIG  = 0.10;

double z(double x, double mu, double sig) {
  return (x - mu) / (sig > 1e-9 ? sig : 1.0);
}

double logistic(double x) {
  return 1.0 / (1.0 + std::exp(-x));
}
}  // namespace

LDS compute_lds(const Diversity& div,
                const Delivery& del,
                const Repetition& rep,
                double ambiguous_share) {
  LDS out;
  out.label = "heuristic composite; not a chart prediction";
  out.weights = {};

  const double mtld_z = z(div.MTLD, MTLD_MU, MTLD_SIG);
  const double ttr_z  = z(div.TTR,  TTR_MU,  TTR_SIG);
  const double wps_z  = z(del.words_per_sec.value, WPS_MU, WPS_SIG);
  const double rep_z  = z(rep.self_similarity_peak, REP_MU, REP_SIG);
  const double amb_z  = z(ambiguous_share, AMB_MU, AMB_SIG);

  const double linear =
      0.4 * mtld_z + 0.3 * ttr_z + 0.2 * wps_z
    - 0.2 * rep_z  - 0.1 * amb_z;

  out.score = logistic(linear);

  if      (out.score < 0.35) out.band = LdsBand::SPARSE;
  else if (out.score < 0.55) out.band = LdsBand::TYPICAL;
  else if (out.score < 0.75) out.band = LdsBand::DENSE;
  else                       out.band = LdsBand::VERY_DENSE;

  return out;
}

}  // namespace lyrical_manager::metrics
