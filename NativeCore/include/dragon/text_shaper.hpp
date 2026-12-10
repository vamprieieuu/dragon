#pragma once
#include "dragon/engine.hpp"
#include <string>
#include <vector>

namespace dragon {
#ifdef _WIN32
// Shapes the complete Unicode string first (including Arabic joining, bidi/script itemization,
// ligatures and combining marks), then returns one ramp item per shaped cluster.
std::vector<Glyph> shapeTextWindows(const std::wstring& text,
                                    const std::wstring& fontFile,
                                    double cellW, double cellH, double glyphScale,
                                    const std::string& fit, const std::string& detail,
                                    int pixelResolution, bool sortByInk, bool connectArabicWords = true, bool combineWholeText = false);
#endif
}
