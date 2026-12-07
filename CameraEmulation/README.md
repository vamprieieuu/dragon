# Digital Cam

**Digital Cam** is a real native Adobe After Effects C++ plugin (.aex) for Windows x64 (After Effects 2023+ SDK) providing full profile-driven camera and phone emulation.

- **Plugin Display Name**: `Digital Cam`
- **Match Name**: `ADBE Digital Cam`
- **Category**: `Digital Cam`
- **Output Artifacts**: `Digital Cam.aex`

## Architecture & Real Procedural Pipeline
This is an authentic procedural camera emulation plugin—not a JSX script, not a LUT collection, and not an AE preset wrapper. All processing occurs in native C++ using Adobe's SmartFX architecture:

`Profile -> Exposure/ISO -> White Balance -> Color Science Matrix -> Flash Illumination -> Tone Response & Knees -> Lens Optics & CA -> Denoise/ISP -> Procedural Grain/Noise -> JPEG/DCT Compression -> Native Camera Effects -> Blend`

- **SmartFX Support**: Native 8-bit, 16-bit, and 32-bit floating-point color awareness (`ARGB32`, `ARGB64`, `ARGB128`).
- **Threaded Rendering**: Thread-safe render pipeline supporting multi-core AE rendering (`PF_OutFlag2_SUPPORTS_THREADED_RENDERING`).
- **Procedural Temporal Noise**: Mathematical SplitMix/PCG lattice noise engine. Grain dynamically updates across time frames when animated or playing back, while remaining 100% deterministic per frame and random seed. No external textures or image files are used.
- **Canon AE-1 Film Simulation**: Uses a true photochemical film pipeline (Kodak Portra / Gold dye coupling, soft toe/shoulder, halation red glow, and silver halide crystal distribution) instead of a digital CCD/CMOS sensor pipeline.
- **Nokia 808 PureView Pipeline**: Implements the authentic 41MP oversampling model where high-resolution pixel condensation eliminates random chroma blotches and boosts dynamic range.

## All 23 Camera & Phone Profiles
Every profile has its own unique **Camera DNA** (sensor sensitivity, color matrix, white balance tints, dynamic range, optical distortion, vignette falloff, flash spectrum, and native effects):

### Cameras (13 Targets):
1. **Panasonic Lumix TZ7 / ZS3** (Venus Engine HD, Leica DC Vario-Elmar)
2. **Sony Cyber-shot DSC-W180** (Super HAD CCD, Xenon flash)
3. **Sony Cyber-shot H7 / H9** (Carl Zeiss superzoom, BIONZ watercolor smearing, DRO shadow recovery)
4. **Sony Handycam family** (Video CCD, TV safe-area falloff, broadcast art modes)
5. **Canon PowerShot A-series CCD** (DIGIC II/III warm memory colors)
6. **Canon AE-1** (35mm SLR photochemical film simulation with halation)
7. **Sony NEX-5** (APS-C CMOS, wide DR mirrorless)
8. **Canon EOS 400D / Rebel XTi** (DIGIC II Picture Styles & monochrome filters)
9. **Sony a6000** (BIONZ X area-divided noise reduction)
10. **Sony DSC-T70** (Carl Zeiss folded prism optics, high-ISO speckled noise)
11. **Kodak PIXPRO FZ55** (Consumer CMOS, retro color science, scene modes)
12. **Olympus mju 5000** (TruePic III, iconic "Olympus Blue", beauty skin smoothing)
13. **Wezein Excel 2** (Direct user reference calibration: warm amber flash, cyan shadow bias)

### Mobile Phones (10 Targets):
14. **Nokia 7610** (Early 1MP Symbian, severe highlight/shadow clipping, DCT compression)
15. **Nokia N73** (3.2MP Carl Zeiss Tessar, aggressive watercolor noise reduction)
16. **Nokia N82** (5MP Carl Zeiss, crisp high-voltage Xenon flash)
17. **Nokia N95** (5MP Carl Zeiss, warm LED illumination, classic N-series tuning)
18. **Nokia N93** (3.2MP 3x optical camcorder phone, cooler color balance)
19. **Nokia N86** (8MP wide-angle Zeiss, saturated pink/red bias)
20. **Nokia N8** (12MP large 1/1.83" sensor, Xenon flash, crushed blacks)
21. **Nokia 808 PureView** (41MP 1/1.2" sensor with dedicated computational oversampling)
22. **Sony Ericsson K750i** (2MP autofocus Cyber-shot predecessor, punchy greens/blues)
23. **Sony Ericsson K800i** (3.2MP Cyber-shot phone, Xenon flash, warm vibrant tuning)

## Build Instructions

### Windows (Visual Studio 2022)
Open Developer Command Prompt for VS 2022:
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DAFTEREFFECTS_SDK="$PWD/extern/AfterEffectsSDK"
cmake --build build --config Release --parallel
```
The resulting `DIGITAL_CAM.aex` is ready to be copied into Adobe After Effects `Plug-ins` directory:
`C:\Program Files\Adobe\Adobe After Effects <Version>\Support Files\Plug-ins\MAJEED\`

### Linux Cross-Compilation (MinGW-w64)
```bash
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=mingw-w64-x86_64.cmake
cmake --build build
```

### Automated Verification Suite
Run the built-in verification suite:
```bash
g++ -std=c++17 -I src tests/test_cam_emulation.cpp src/CameraProfiles.cpp -o /tmp/test_cam_emulation
/tmp/test_cam_emulation
```
