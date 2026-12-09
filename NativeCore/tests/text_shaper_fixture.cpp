#include "dragon/text_shaper.hpp"
#include <iostream>
#include <string>

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) {
        std::cerr << "Pass category and one or more font paths.\n";
        return 2;
    }

    const std::wstring category = argv[1];
    int tested = 0;
    int unsupported = 0;

    for (int i = 2; i < argc; ++i) {
        const std::wstring text =
            category == L"arabic"
                ? L"\u0645\u0631\u062D\u0628\u0627 \u0628\u0627\u0644\u0639\u0627\u0644\u0645 \u0661\u0662\u0663"
                : category == L"mixed"
                    ? L"\u0645\u0631\u062D\u0628\u0627 DRAGON \u0628\u0627\u0644\u0639\u0627\u0644\u0645 123"
                    : L"DRAGON 123";

        auto separate = dragon::shapeTextWindows(
            text, argv[i], 6.0, 6.0, .96, "fill", "simple", 6, false, false);

        int outlined = 0;
        int missing = 0;
        for (const auto& glyph : separate) {
            if (!glyph.commands.empty()) ++outlined;
            if (glyph.ink < 0) ++missing;
        }

        if (separate.size() < 6 || outlined < 5 || missing > 0) {
            ++unsupported;
            std::wcerr << L"SKIP (font lacks full test-script coverage): "
                       << argv[i] << L" clusters=" << separate.size()
                       << L", outlines=" << outlined << L"\n";
            continue;
        }

        if (category == L"arabic") {
            std::cerr << "Arabic first label bytes:"; for (unsigned char byte : separate.front().label) std::cerr << " " << std::hex << int(byte); std::cerr << std::dec << "\\n";\n            if (separate.front().label != std::string("\\xD8\\xA7", 2)) {
                std::wcerr << L"FAIL: Arabic separate-letter order is not right-to-left for "
                           << argv[i] << L"\n";
                return 1;
            }
            auto joined = dragon::shapeTextWindows(
                text, argv[i], 6.0, 6.0, .96, "fill", "simple", 6, false, true);
            if (joined.empty() || joined.size() >= separate.size()) {
                std::wcerr << L"FAIL: Arabic connected-word mode did not group words for "
                           << argv[i] << L" joined=" << joined.size()
                           << L" separate=" << separate.size() << L"\n";
                return 1;
            }
        }

        auto wholeText = dragon::shapeTextWindows(
            text, argv[i], 6.0, 6.0, .96, "fill", "simple", 6, false, true, true);
        if (wholeText.size() != 1 || wholeText.front().commands.empty()) {
            std::wcerr << L"FAIL: whole-text ASCII mode did not produce one complete text glyph for "
                       << argv[i] << L"\n";
            return 1;
        }

        ++tested;
    }

    if (!tested) {
        std::wcerr << L"No fonts in this group passed shaping coverage.\n";
        return 1;
    }

    std::cout << "PASS: " << tested << " supported "
              << (category == L"arabic" ? "Arabic" : "English/Weird")
              << " fonts; skipped " << unsupported
              << " fonts without full script coverage.\n";
    return 0;
}
