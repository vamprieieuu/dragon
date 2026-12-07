# DRAGON Phase 2 — Native C++ Core

This patch adds `NativeCore/`, a host-independent C++17 port of the Dungeon image-processing engine, plus Windows CI.

Apply this patch at the root of `vamprieieuu/dragon` (preserving the existing `Dungeon/` and `CameraEmulation/` folders). It does not replace or edit `CameraEmulation`.

Build on Windows:
```powershell
cmake -S NativeCore -B build/NativeCore -A x64
cmake --build build/NativeCore --config Release --parallel
ctest --test-dir build/NativeCore -C Release --output-on-failure
node NativeCore/tests/reference_fixture.js Dungeon/js/engine.js build/NativeCore/Release/dragon_engine_fixture.exe
node NativeCore/tools/validate_presets.js NativeCore/data/presets.json
```

The Arabic shaping implementation uses Windows Uniscribe (`usp10`) and private GDI font registration to shape full Unicode strings before the ASCII ramp is built. The Windows test exercises every bundled Arabic font plus the English/Weird font groups.

This is Phase 2 only. It is not an AEX binary. Adobe PF integration, AE frame rasterization/compositing, native effect UI and final bloom/chromatic-aberration render stages remain Phase 3.
