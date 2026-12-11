#include "dragon/gradient.hpp"
#include <cassert>
#include <cmath>
#include <string>
int main() {
    dragon::GradientDefinition g;
    g.name = "Test";
    g.colors = {{0.0,0.5,{1,0,0,1}}, {1.0,0.5,{0,0,1,1}}};
    g.opacity = {{0.0,0.5,1.0}, {1.0,0.5,0.0}};
    std::string reason;
    assert(dragon::validateGradient(g, &reason));
    auto a = dragon::sampleGradient(g, 0.0);
    auto m = dragon::sampleGradient(g, 0.5);
    auto b = dragon::sampleGradient(g, 1.0);
    g.smoothness = 0.0;
    auto linearQuarter = dragon::sampleGradient(g, 0.25);
    g.smoothness = 100.0;
    auto smoothQuarter = dragon::sampleGradient(g, 0.25);
    assert(smoothQuarter.r > linearQuarter.r && smoothQuarter.b < linearQuarter.b);
    assert(std::abs(a.r-1.0)<1e-9 && std::abs(a.a-1.0)<1e-9);
    assert(std::abs(m.r-0.5)<1e-9 && std::abs(m.b-0.5)<1e-9 && std::abs(m.a-0.5)<1e-9);
    assert(std::abs(b.b-1.0)<1e-9 && std::abs(b.a)<1e-9);
    g.colors.resize(33);
    assert(!dragon::validateGradient(g, &reason));
    return 0;
}
