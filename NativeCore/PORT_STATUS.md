# DRAGON Phase 2 Port Status

## Implemented in C++17

- Image sampling with the source's centered cell grid, alpha compositing, tone curve, gamma, invert and deterministic grain.
- Deterministic xorshift RNG and source-compatible 32-bit hash/noise semantics.
- All source dithering algorithms: Bayer 2/4/8/16, clustered halftone, radial, horizontal/vertical/diagonal lines, white noise, blue noise, Floyd–Steinberg, Atkinson, Stucki and Sierra Lite.
- ASCII engine: image sampling, ink quantization, glyph level selection, offset, jitter, row glitch, color selection, text grid and vector path placement.
- Dither engine: luminance and nearest-color modes, palette mapping, threshold, effect strength and empty-color selection.
- Shapes engine: dot, square, diamond, cross, ring, horizontal/vertical/diagonal line and Braille.
- Pixel Art engine: deterministic k-means++ palette generation, nearest-color dithering, cleanup passes, empty-color removal, outline and run merging.
- Displacement: noise, wave and glitch blocks.
- Original palette and charset tables.
- All 23 original preset definitions copied to `data/presets.json` without renaming or changing their values.
- Windows Arabic/Unicode shaper based on Uniscribe and GDI private-font loading. It shapes complete Unicode text before converting shaped glyph clusters to vector outlines, preserving contextual Arabic forms, ligatures, marks and bidi/script itemization. It accepts the user's bundled font files by path.

## Differential verification

The portable core was built locally with CMake/GCC and compared with the original `Dungeon/js/engine.js` using 31 deterministic cases. The C++ output matches the JavaScript reference for:

- grid columns and rows;
- generated object count;
- path point count;
- color-layer count;
- FNV-1a hash of the vector path strings.

The fixtures cover every dithering algorithm, every non-Braille shape, Braille, Pixel Art auto palette, ASCII synthetic glyph placement, and noise/wave/glitch displacement.

## Still Phase 3 (not claimed as complete)

- Adobe PF entry point, parameter registration, PiPL metadata and AEX output.
- AE frame import/export and a CPU vector-path rasterizer/compositor.
- Native AE custom UI, including a keyboard-editable Unicode `Inject chars` field.
- Final bloom and chromatic-aberration compositing against the rendered artwork.
- Full Windows build verification of the Uniscribe text shaper and a visual comparison of all 45 bundled fonts inside AE 23.2.1.

The existing `CameraEmulation` folder and its CMake/SDK/Actions scaffold were not modified. `NativeCore` is a separate, host-independent C++ processing library ready for Phase 3 integration.
