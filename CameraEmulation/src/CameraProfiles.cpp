#include "CameraProfiles.h"
#include <cstddef>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static volatile LONG s_init_state = 0;
#else
#include <atomic>
static std::atomic<int> s_init_state{0};
#endif

static std::vector<CameraProfile> s_profiles;

static void InitProfilesInternal() {
    if (!s_profiles.empty()) {
        return;
    }
    s_profiles.reserve(23);

    // 1. Panasonic Lumix TZ7
    s_profiles.push_back(CameraProfile{
        1, "Panasonic Lumix TZ7", "Compact Digital CCD", "1/2.33\" CCD (10.1 MP) Venus Engine HD",
        {1.12f, -0.08f, -0.04f, -0.05f, 1.08f, -0.03f, -0.02f, -0.06f, 1.08f},
        1.02f, 1.0f, 0.98f,
        0.02f, 1.05f, 1.12f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.03f, 0.94f, 0.18f, 0.85f,
        0.0012f, 0.22f, 0.15f, false,
        0.035f, 0.025f, 1.0f,
        true, 0.35f, 1.2f, 1.05f, 1.0f, 0.95f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(3), "Natural", 0.9f}, {static_cast<CameraEffectType>(2), "Vivid", 1.3f}, {static_cast<CameraEffectType>(17), "Film Grain (Scene)", 1.2f}, {static_cast<CameraEffectType>(18), "Pin Hole (Scene)", 1.5f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}}
    });

    // 2. Sony Cyber-shot DSC-W180
    s_profiles.push_back(CameraProfile{
        2, "Sony Cyber-shot DSC-W180", "Compact Digital CCD", "1/2.33\" Super HAD CCD (12.1 MP)",
        {1.15f, -0.1f, -0.05f, -0.04f, 1.06f, -0.02f, -0.03f, -0.08f, 1.11f},
        1.04f, 0.98f, 1.02f,
        0.0f, 1.08f, 1.15f, 2.22f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.92f, 0.2f, 0.82f,
        0.0018f, 0.28f, 0.2f, false,
        0.045f, 0.038f, 1.1f,
        true, 0.42f, 1.3f, 1.08f, 1.02f, 0.9f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}}
    });

    // 3. Sony Cyber-shot H7 / H9
    s_profiles.push_back(CameraProfile{
        3, "Sony Cyber-shot H7 / H9", "Compact Digital CCD", "1/2.5\" Super HAD CCD (8.1 MP) BIONZ Engine",
        {1.14f, -0.09f, -0.05f, -0.06f, 1.1f, -0.04f, -0.04f, -0.12f, 1.16f},
        1.03f, 0.99f, 1.06f,
        -0.02f, 1.12f, 1.18f, 2.24f,
        static_cast<SensorResponseType>(2),
        0.05f, 0.9f, 0.25f, 0.8f,
        0.0035f, 0.35f, 0.38f, true,
        0.05f, 0.042f, 1.15f,
        true, 0.45f, 1.25f, 1.06f, 1.01f, 0.92f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}, {static_cast<CameraEffectType>(3), "Natural", 0.9f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}}
    });

    // 4. Sony Handycam Family
    s_profiles.push_back(CameraProfile{
        4, "Sony Handycam Family", "Video Camcorder CCD", "1/4\" Advanced HAD CCD Video Processor",
        {1.08f, -0.05f, -0.03f, -0.03f, 1.05f, -0.02f, -0.02f, -0.04f, 1.06f},
        1.01f, 1.02f, 0.97f,
        0.05f, 1.02f, 1.08f, 2.18f,
        static_cast<SensorResponseType>(1),
        0.02f, 0.95f, 0.22f, 0.78f,
        0.0015f, 0.18f, 0.22f, false,
        0.04f, 0.035f, 0.95f,
        false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(16), "NEG.ART", 1.0f}, {static_cast<CameraEffectType>(11), "SEPIA", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(13), "SOLARIZE", 1.0f}, {static_cast<CameraEffectType>(14), "PASTEL", 1.0f}, {static_cast<CameraEffectType>(15), "MOSAIC", 1.0f}}
    });

    // 5. Canon PowerShot A-Series
    s_profiles.push_back(CameraProfile{
        5, "Canon PowerShot A-Series", "Compact Digital CCD", "1/2.5\" CCD DIGIC II/III Image Processor",
        {1.16f, -0.11f, -0.05f, -0.06f, 1.12f, -0.06f, -0.03f, -0.08f, 1.11f},
        1.06f, 1.01f, 0.95f,
        0.03f, 1.06f, 1.14f, 2.2f,
        static_cast<SensorResponseType>(3),
        0.03f, 0.93f, 0.16f, 0.86f,
        0.0016f, 0.24f, 0.16f, false,
        0.038f, 0.028f, 1.0f,
        true, 0.38f, 1.2f, 1.05f, 1.0f, 0.95f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Off (Standard)", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}, {static_cast<CameraEffectType>(7), "Neutral", 0.9f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(37), "Positive Film", 1.2f}}
    });

    // 6. Canon AE-1 (Photochemical Film)
    s_profiles.push_back(CameraProfile{
        6, "Canon AE-1 (Photochemical Film)", "Photochemical 35mm Film", "35mm Photochemical Emulsion (FD 50mm f/1.8)",
        {1.1f, -0.06f, -0.04f, -0.04f, 1.08f, -0.04f, -0.02f, -0.07f, 1.09f},
        1.05f, 1.0f, 0.96f,
        0.04f, 1.1f, 1.08f, 2.15f,
        static_cast<SensorResponseType>(4),
        0.05f, 0.91f, 0.28f, 0.75f,
        0.0008f, 0.15f, 0.05f, false,
        0.055f, 0.02f, 1.2f,
        false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        true, false, false,
        {{static_cast<CameraEffectType>(29), "Kodak Portra 400", 1.0f}, {static_cast<CameraEffectType>(30), "Kodak Gold 200", 1.0f}, {static_cast<CameraEffectType>(31), "Fuji Superia 400", 1.0f}, {static_cast<CameraEffectType>(32), "Ilford HP5 Plus (B&W)", 1.0f}, {static_cast<CameraEffectType>(33), "Kodak Tri-X 400 (B&W)", 1.0f}}
    });

    // 7. Sony NEX-5
    s_profiles.push_back(CameraProfile{
        7, "Sony NEX-5", "Mirrorless APS-C CMOS", "APS-C Exmor CMOS (14.2 MP) BIONZ Engine",
        {1.08f, -0.05f, -0.03f, -0.04f, 1.06f, -0.02f, -0.02f, -0.05f, 1.07f},
        1.0f, 1.0f, 1.0f,
        0.0f, 1.04f, 1.06f, 2.2f,
        static_cast<SensorResponseType>(2),
        0.02f, 0.96f, 0.12f, 0.9f,
        0.001f, 0.22f, 0.12f, false,
        0.025f, 0.018f, 0.85f,
        true, 0.35f, 1.3f, 1.04f, 1.01f, 0.95f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(4), "Portrait", 1.0f}, {static_cast<CameraEffectType>(5), "Landscape", 1.15f}, {static_cast<CameraEffectType>(6), "Sunset", 1.2f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(24), "Toy Camera", 1.3f}, {static_cast<CameraEffectType>(25), "Pop Color", 1.4f}}
    });

    // 8. Canon EOS 400D / Rebel XTi
    s_profiles.push_back(CameraProfile{
        8, "Canon EOS 400D / Rebel XTi", "DSLR APS-C CMOS", "APS-C CMOS (10.1 MP) DIGIC II Processor",
        {1.12f, -0.07f, -0.05f, -0.04f, 1.09f, -0.05f, -0.02f, -0.06f, 1.08f},
        1.04f, 1.0f, 0.97f,
        0.02f, 1.05f, 1.1f, 2.2f,
        static_cast<SensorResponseType>(3),
        0.02f, 0.95f, 0.14f, 0.88f,
        0.0011f, 0.2f, 0.1f, false,
        0.028f, 0.02f, 0.9f,
        true, 0.38f, 1.25f, 1.05f, 1.0f, 0.95f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(4), "Portrait", 1.0f}, {static_cast<CameraEffectType>(5), "Landscape", 1.15f}, {static_cast<CameraEffectType>(7), "Neutral", 0.9f}, {static_cast<CameraEffectType>(8), "Faithful", 0.95f}, {static_cast<CameraEffectType>(9), "Monochrome", 1.0f}}
    });

    // 9. Sony a6000
    s_profiles.push_back(CameraProfile{
        9, "Sony a6000", "Mirrorless APS-C CMOS", "APS-C Exmor CMOS (24.3 MP) BIONZ X Processor",
        {1.07f, -0.04f, -0.03f, -0.03f, 1.05f, -0.02f, -0.02f, -0.04f, 1.06f},
        1.0f, 1.0f, 1.0f,
        0.0f, 1.04f, 1.05f, 2.2f,
        static_cast<SensorResponseType>(2),
        0.02f, 0.97f, 0.1f, 0.92f,
        0.0008f, 0.26f, 0.14f, false,
        0.02f, 0.015f, 0.75f,
        true, 0.35f, 1.3f, 1.03f, 1.01f, 0.96f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(4), "Portrait", 1.0f}, {static_cast<CameraEffectType>(5), "Landscape", 1.15f}, {static_cast<CameraEffectType>(6), "Sunset", 1.2f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}}
    });

    // 10. Sony DSC-T70
    s_profiles.push_back(CameraProfile{
        10, "Sony DSC-T70", "Compact Digital CCD", "1/2.5\" Super HAD CCD (8.1 MP) Folded Prism Vario-Tessar",
        {1.2f, -0.12f, -0.08f, -0.06f, 1.08f, -0.02f, -0.04f, -0.1f, 1.14f},
        1.06f, 0.97f, 1.04f,
        0.01f, 1.1f, 1.2f, 2.22f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.91f, 0.26f, 0.78f,
        0.0038f, 0.32f, 0.22f, false,
        0.052f, 0.046f, 1.25f,
        true, 0.44f, 1.2f, 1.08f, 1.01f, 0.91f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.3f}, {static_cast<CameraEffectType>(3), "Natural", 0.9f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}}
    });

    // 11. Kodak PIXPRO FZ55
    s_profiles.push_back(CameraProfile{
        11, "Kodak PIXPRO FZ55", "Compact Consumer CMOS", "1/2.3\" BSI CMOS (16.76 MP) Kodak Imaging",
        {1.18f, -0.1f, -0.08f, -0.05f, 1.14f, -0.09f, -0.02f, -0.06f, 1.08f},
        1.07f, 1.02f, 0.93f,
        0.02f, 1.07f, 1.16f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.03f, 0.93f, 0.22f, 0.82f,
        0.0019f, 0.2f, 0.18f, false,
        0.042f, 0.035f, 1.05f,
        true, 0.4f, 1.25f, 1.06f, 1.01f, 0.93f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.3f}, {static_cast<CameraEffectType>(10), "Black & White", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(20), "Dreamy", 1.2f}, {static_cast<CameraEffectType>(21), "Vignetting", 1.4f}, {static_cast<CameraEffectType>(22), "Salon", 1.1f}, {static_cast<CameraEffectType>(23), "Grainy", 1.3f}}
    });

    // 12. Olympus mju 5000
    s_profiles.push_back(CameraProfile{
        12, "Olympus mju 5000", "Compact Digital CCD", "1/2.33\" CCD (12.0 MP) TruePic III Processor",
        {1.1f, -0.06f, -0.04f, -0.05f, 1.08f, -0.03f, -0.06f, -0.08f, 1.18f},
        0.98f, 0.99f, 1.08f,
        0.01f, 1.08f, 1.14f, 2.22f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.92f, 0.2f, 0.82f,
        0.0022f, 0.25f, 0.22f, false,
        0.048f, 0.04f, 1.15f,
        true, 0.42f, 1.25f, 1.05f, 1.01f, 0.94f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Standard", 1.0f}, {static_cast<CameraEffectType>(19), "Beauty / Soft", 1.2f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}}
    });

    // 13. Wizen Excel-2 (Photochemical Film)
    s_profiles.push_back(CameraProfile{
        13, "Wizen Excel-2 (Photochemical Film)", "Photochemical 35mm Film", "35mm Point & Shoot Motorized Film Camera (34mm f/4.5)",
        {1.14f, -0.08f, -0.06f, -0.05f, 1.09f, -0.04f, -0.03f, -0.07f, 1.1f},
        1.04f, 0.99f, 0.98f,
        0.03f, 1.12f, 1.1f, 2.18f,
        static_cast<SensorResponseType>(4),
        0.05f, 0.9f, 0.3f, 0.72f,
        0.0016f, 0.18f, 0.08f, false,
        0.058f, 0.024f, 1.25f,
        true, 0.48f, 1.35f, 1.08f, 1.02f, 0.9f,
        true, false, true,
        {{static_cast<CameraEffectType>(1), "Standard Print (C-41)", 1.0f}, {static_cast<CameraEffectType>(34), "High Contrast Warm", 1.2f}, {static_cast<CameraEffectType>(35), "Cool Muted Matte", 1.1f}, {static_cast<CameraEffectType>(36), "B&W Darkroom", 1.0f}}
    });

    // 14. Nokia 7610
    s_profiles.push_back(CameraProfile{
        14, "Nokia 7610", "Mobile Phone CMOS", "1.0 MP CMOS Sensor (1152x864) Series 60 v2",
        {1.18f, -0.12f, -0.06f, -0.08f, 1.14f, -0.06f, -0.04f, -0.1f, 1.14f},
        1.02f, 1.04f, 0.94f,
        -0.04f, 1.18f, 1.05f, 2.25f,
        static_cast<SensorResponseType>(5),
        0.08f, 0.86f, 0.32f, 0.7f,
        0.004f, 0.35f, 0.28f, false,
        0.065f, 0.055f, 1.35f,
        false, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}}
    });

    // 15. Nokia N73
    s_profiles.push_back(CameraProfile{
        15, "Nokia N73", "Mobile Phone CMOS", "3.2 MP Carl Zeiss Tessar (2048x1536) S60 3rd Ed",
        {1.12f, -0.07f, -0.05f, -0.05f, 1.08f, -0.03f, -0.03f, -0.08f, 1.11f},
        1.01f, 1.0f, 0.99f,
        -0.02f, 1.1f, 0.96f, 2.22f,
        static_cast<SensorResponseType>(5),
        0.05f, 0.88f, 0.24f, 0.78f,
        0.003f, 0.3f, 0.4f, true,
        0.052f, 0.042f, 1.2f,
        true, 0.32f, 1.15f, 1.05f, 1.01f, 0.94f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}}
    });

    // 16. Nokia N82
    s_profiles.push_back(CameraProfile{
        16, "Nokia N82", "Mobile Phone CMOS", "5.0 MP Carl Zeiss Tessar with Xenon Flash",
        {1.14f, -0.08f, -0.06f, -0.04f, 1.1f, -0.06f, -0.02f, -0.08f, 1.1f},
        1.03f, 1.01f, 0.98f,
        0.0f, 1.08f, 1.12f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.92f, 0.2f, 0.82f,
        0.0022f, 0.26f, 0.18f, false,
        0.045f, 0.036f, 1.1f,
        true, 0.46f, 1.35f, 1.08f, 1.02f, 0.9f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}}
    });

    // 17. Nokia N95
    s_profiles.push_back(CameraProfile{
        17, "Nokia N95", "Mobile Phone CMOS", "5.0 MP Carl Zeiss Tessar (2592x1944)",
        {1.13f, -0.08f, -0.05f, -0.05f, 1.1f, -0.05f, -0.03f, -0.07f, 1.1f},
        1.04f, 1.02f, 0.96f,
        0.01f, 1.07f, 1.1f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.91f, 0.22f, 0.8f,
        0.0024f, 0.25f, 0.2f, false,
        0.048f, 0.038f, 1.12f,
        true, 0.36f, 1.15f, 1.08f, 1.03f, 0.9f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}}
    });

    // 18. Nokia N93
    s_profiles.push_back(CameraProfile{
        18, "Nokia N93", "Mobile Phone CMOS", "3.2 MP Carl Zeiss Vario-Tessar 3x Optical Zoom",
        {1.08f, -0.05f, -0.03f, -0.04f, 1.06f, -0.02f, -0.03f, -0.06f, 1.09f},
        0.98f, 1.0f, 1.04f,
        0.0f, 1.06f, 1.05f, 2.2f,
        static_cast<SensorResponseType>(5),
        0.04f, 0.9f, 0.24f, 0.78f,
        0.0028f, 0.22f, 0.24f, false,
        0.056f, 0.046f, 1.25f,
        true, 0.28f, 1.1f, 1.04f, 1.01f, 0.95f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}}
    });

    // 19. Nokia N86 8MP
    s_profiles.push_back(CameraProfile{
        19, "Nokia N86 8MP", "Mobile Phone CMOS", "8.0 MP Carl Zeiss Tessar Wide 28mm Variable Aperture",
        {1.22f, -0.14f, -0.08f, -0.06f, 1.08f, -0.02f, -0.04f, -0.08f, 1.12f},
        1.08f, 0.98f, 0.99f,
        0.0f, 1.09f, 1.18f, 2.22f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.9f, 0.2f, 0.82f,
        0.002f, 0.26f, 0.16f, false,
        0.046f, 0.038f, 1.12f,
        true, 0.4f, 1.25f, 1.06f, 1.01f, 0.94f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.3f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}}
    });

    // 20. Nokia N8
    s_profiles.push_back(CameraProfile{
        20, "Nokia N8", "Mobile Phone CMOS", "12.0 MP 1/1.83\" Large Sensor Carl Zeiss 28mm f/2.8",
        {1.1f, -0.06f, -0.04f, -0.04f, 1.08f, -0.04f, -0.02f, -0.06f, 1.08f},
        1.02f, 1.0f, 0.99f,
        -0.01f, 1.08f, 1.1f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.05f, 0.89f, 0.16f, 0.86f,
        0.0014f, 0.22f, 0.12f, false,
        0.032f, 0.025f, 0.95f,
        true, 0.48f, 1.35f, 1.08f, 1.02f, 0.9f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.25f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}}
    });

    // 21. Nokia 808 PureView
    s_profiles.push_back(CameraProfile{
        21, "Nokia 808 PureView", "Mobile Phone CMOS", "41 MP 1/1.2\" Giant Sensor with PureView Pixel Condensation",
        {1.05f, -0.03f, -0.02f, -0.02f, 1.04f, -0.02f, -0.01f, -0.03f, 1.04f},
        1.0f, 1.0f, 1.0f,
        0.0f, 1.03f, 1.04f, 2.2f,
        static_cast<SensorResponseType>(6),
        0.01f, 0.98f, 0.1f, 0.92f,
        0.0006f, 0.24f, 0.04f, false,
        0.012f, 0.008f, 0.6f,
        true, 0.5f, 1.4f, 1.08f, 1.02f, 0.9f,
        false, true, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(2), "Vivid", 1.2f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(10), "B&W", 1.0f}}
    });

    // 22. Sony Ericsson K750i
    s_profiles.push_back(CameraProfile{
        22, "Sony Ericsson K750i", "Mobile Phone CMOS", "2.0 MP Autofocus CMOS (1632x1224) Dual LED",
        {1.12f, -0.06f, -0.06f, -0.08f, 1.18f, -0.1f, -0.04f, -0.08f, 1.12f},
        1.0f, 1.05f, 0.98f,
        -0.01f, 1.1f, 1.14f, 2.2f,
        static_cast<SensorResponseType>(5),
        0.05f, 0.88f, 0.24f, 0.78f,
        0.0028f, 0.28f, 0.24f, false,
        0.055f, 0.048f, 1.25f,
        true, 0.3f, 1.15f, 1.04f, 1.02f, 0.94f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(10), "Black & White", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(13), "Solarize", 1.0f}}
    });

    // 23. Sony Ericsson K800i
    s_profiles.push_back(CameraProfile{
        23, "Sony Ericsson K800i", "Mobile Phone CMOS", "3.2 MP Cyber-shot Phone with Xenon Flash",
        {1.15f, -0.09f, -0.06f, -0.06f, 1.14f, -0.08f, -0.03f, -0.08f, 1.11f},
        1.03f, 1.02f, 0.98f,
        0.0f, 1.09f, 1.16f, 2.2f,
        static_cast<SensorResponseType>(1),
        0.04f, 0.91f, 0.22f, 0.8f,
        0.0022f, 0.27f, 0.2f, false,
        0.048f, 0.04f, 1.15f,
        true, 0.45f, 1.3f, 1.08f, 1.02f, 0.9f,
        false, false, false,
        {{static_cast<CameraEffectType>(1), "Normal", 1.0f}, {static_cast<CameraEffectType>(26), "Clear", 1.1f}, {static_cast<CameraEffectType>(27), "Deep", 1.2f}, {static_cast<CameraEffectType>(28), "Light", 0.9f}, {static_cast<CameraEffectType>(10), "Black & White", 1.0f}, {static_cast<CameraEffectType>(12), "Negative", 1.0f}, {static_cast<CameraEffectType>(11), "Sepia", 1.0f}, {static_cast<CameraEffectType>(13), "Solarize", 1.0f}}
    });
}

void CameraProfileManager::EnsureInitialized() {
#ifdef _WIN32
    if (s_init_state == 2) {
        return;
    }
    if (InterlockedCompareExchange(&s_init_state, 1, 0) == 0) {
        InitProfilesInternal();
        InterlockedExchange(&s_init_state, 2);
    } else {
        while (s_init_state != 2) {
            Sleep(1);
        }
    }
#else
    if (s_init_state.load(std::memory_order_acquire) == 2) {
        return;
    }
    int expected = 0;
    if (s_init_state.compare_exchange_strong(expected, 1, std::memory_order_acq_rel)) {
        InitProfilesInternal();
        s_init_state.store(2, std::memory_order_release);
    } else {
        while (s_init_state.load(std::memory_order_acquire) != 2) {
        }
    }
#endif
}

const std::vector<CameraProfile>& CameraProfileManager::GetAllProfiles() {
    EnsureInitialized();
    return s_profiles;
}

int CameraProfileManager::GetProfileCount() {
    EnsureInitialized();
    return static_cast<int>(s_profiles.size());
}

const CameraProfile& CameraProfileManager::GetProfile(int index) {
    EnsureInitialized();
    if (index >= 0 && index < static_cast<int>(s_profiles.size())) {
        return s_profiles[static_cast<size_t>(index)];
    }
    return s_profiles[0];
}
