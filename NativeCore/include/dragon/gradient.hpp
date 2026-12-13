#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace dragon {

enum class GradientGeometry { Linear = 0, Radial = 1, Angle = 2, Reflected = 3, Diamond = 4 };

struct GradientColor {
    double r = 0.0, g = 0.0, b = 0.0, a = 1.0;
};

struct GradientColorStop {
    double position = 0.0;
    double midpoint = 0.5;
    GradientColor color{};
};

struct GradientOpacityStop {
    double position = 0.0;
    double midpoint = 0.5;
    double opacity = 1.0;
};

struct GradientDefinition {
    std::string name;
    GradientGeometry geometry = GradientGeometry::Linear;
    double smoothness = 100.0;
    std::vector<GradientColorStop> colors;
    std::vector<GradientOpacityStop> opacity;
};

constexpr std::size_t kMaxGradientStops = 32;

// Validates finite normalized stop data, stable ordering and editor stop limits.
bool validateGradient(const GradientDefinition& gradient, std::string* reason = nullptr);

// Samples stop colors in straight-alpha RGBA. RGB values are retained as doubles
// so imported GRD color precision is not prematurely rounded to 8-bit channels.
GradientColor sampleGradient(const GradientDefinition& gradient, double position);

} // namespace dragon
