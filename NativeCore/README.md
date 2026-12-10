# DRAGON Native Core (Phase 2)

This directory contains the portable C++17 translation of the processing core in `Dungeon/js/engine.js`.
It is deliberately separate from `CameraEmulation`: the existing CameraEmulation SDK/build scaffold is retained untouched for Phase 3 integration.

## Modules

- `src/engine.cpp`: image sampling/tone mapping, deterministic RNG, ordered and error-diffusion quantization, palette mapping, ASCII cell assignment and path generation, Dither, Shapes/Braille, Pixel Art/k-means++, and source displacement.
- `include/dragon/engine.hpp`: host-independent image/settings/glyph/result contracts. The AEX adapter will supply AE frames and consume the returned vector layers.
- `tests/engine_fixture.cpp`: deterministic fixture runner.
- `tests/reference_fixture.js`: differential harness that executes the original JavaScript engine as the reference and checks grid dimensions, object counts, path-point counts, layer counts, and FNV-1a hashes of the generated vector path data across 31 fixtures.

## Arabic text boundary

The engine accepts UTF-8 `Glyph::label` values and shaped outline commands. Text shaping must happen before `buildAscii`; the cell assignment, tone quantization, character offset, jitter, row glitch and ink-sorting semantics remain in the engine. The Windows host shaper will use Uniscribe (`ScriptItemize` / `ScriptShape` / `ScriptPlace`) with the selected bundled font registered privately through GDI. It emits one ramp item per shaped cluster in logical input order (a cluster can label multiple Unicode code points, e.g. a lam-alef ligature), with cell-fitted vector outlines. The AEX parameter/UI and final raster compositing work belong to Phase 3. Bloom and chromatic-aberration compositing are retained as Phase 3 render-pipeline work; they are not claimed as finished in this portable vector core.

## Build/test

```powershell
cmake -S NativeCore -B NativeCore/build -A x64
cmake --build NativeCore/build --config Release
ctest --test-dir NativeCore/build -C Release --output-on-failure
node NativeCore/tests/reference_fixture.js Dungeon/js/engine.js NativeCore/build/Release/dragon_engine_fixture.exe
```

The original JS remains in the repository as the reference implementation and UI/design source; it is not a runtime dependency of the native plug-in.
