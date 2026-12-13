#include "dragon/gradient.hpp"
#include <algorithm>
#include <cmath>

namespace dragon {
namespace {
bool finite01(double v) { return std::isfinite(v) && v >= 0.0 && v <= 1.0; }
double midpointMap(double t, double midpoint) {
    const double m = std::clamp(midpoint, 1.0e-6, 1.0 - 1.0e-6);
    return t <= m ? 0.5 * (t / m) : 0.5 + 0.5 * ((t - m) / (1.0 - m));
}
template<class Stop>
double segmentT(const Stop& left, const Stop& right, double p) {
    const double span = right.position - left.position;
    if (span <= 1.0e-12) return 1.0;
    return midpointMap(std::clamp((p - left.position) / span, 0.0, 1.0), left.midpoint);
}
template<class Stop>
std::size_t leftStop(const std::vector<Stop>& stops, double p) {
    auto it = std::upper_bound(stops.begin(), stops.end(), p,
        [](double value, const Stop& stop) { return value < stop.position; });
    if (it == stops.begin()) return 0;
    return static_cast<std::size_t>((it - stops.begin()) - 1);
}
}
bool validateGradient(const GradientDefinition& g, std::string* reason) {
    auto fail = [&](const char* message) { if (reason) *reason = message; return false; };
    if (g.colors.size() < 2 || g.colors.size() > kMaxGradientStops) return fail("gradient must contain 2..32 color stops");
    if (g.opacity.size() > kMaxGradientStops) return fail("gradient exceeds 32 opacity stops");
    if (!std::isfinite(g.smoothness) || g.smoothness < 0.0 || g.smoothness > 100.0) return fail("smoothness must be in [0,100]");
    double previous = -1.0;
    for (const auto& s : g.colors) {
        if (!finite01(s.position) || s.position < previous) return fail("color stops must be sorted in [0,1]");
        if (!finite01(s.midpoint) || s.midpoint <= 0.0 || s.midpoint >= 1.0) return fail("color stop midpoint must be in (0,1)");
        if (!finite01(s.color.r) || !finite01(s.color.g) || !finite01(s.color.b) || !finite01(s.color.a)) return fail("color channels must be in [0,1]");
        previous = s.position;
    }
    previous = -1.0;
    for (const auto& s : g.opacity) {
        if (!finite01(s.position) || s.position < previous) return fail("opacity stops must be sorted in [0,1]");
        if (!finite01(s.midpoint) || s.midpoint <= 0.0 || s.midpoint >= 1.0 || !finite01(s.opacity)) return fail("invalid opacity stop");
        previous = s.position;
    }
    return true;
}
GradientColor sampleGradient(const GradientDefinition& g, double position) {
    if (g.colors.empty()) return {};
    const double p = std::clamp(std::isfinite(position) ? position : 0.0, 0.0, 1.0);
    const auto& cs = g.colors;
    GradientColor out{};
    if (p <= cs.front().position) out = cs.front().color;
    else if (p >= cs.back().position) out = cs.back().color;
    else {
        const auto i = leftStop(cs, p);
        const auto& a = cs[i]; const auto& b = cs[i + 1];
        double t = segmentT(a, b, p); const double smooth=std::clamp(g.smoothness/100.0,0.0,1.0); const double eased=t*t*(3.0-2.0*t); t += (eased-t)*smooth;
        out = {a.color.r + (b.color.r-a.color.r)*t,
               a.color.g + (b.color.g-a.color.g)*t,
               a.color.b + (b.color.b-a.color.b)*t,
               a.color.a + (b.color.a-a.color.a)*t};
    }
    if (!g.opacity.empty()) {
        const auto& os = g.opacity;
        double alpha = os.front().opacity;
        if (p >= os.back().position) alpha = os.back().opacity;
        else if (p > os.front().position) {
            const auto i = leftStop(os, p);
            if (i + 1 < os.size()) {
                const auto& a = os[i]; const auto& b = os[i + 1];
                double t = segmentT(a, b, p); const double smooth=std::clamp(g.smoothness/100.0,0.0,1.0); const double eased=t*t*(3.0-2.0*t); t += (eased-t)*smooth;
                alpha = a.opacity + (b.opacity-a.opacity)*t;
            }
        }
        out.a *= alpha;
    }
    return out;
}
} // namespace dragon
