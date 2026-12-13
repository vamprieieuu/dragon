# Gradient Studio — Native After Effects Effect

A standalone Windows x64 After Effects AEX effect named **Gradient Studio**. It contains the Gradient Studio editor and gradient controls extracted from the DRAGON implementation, with its own effect entry point and independent imported-gradient library.

## Build

1. Create a new GitHub repository.
2. Extract the complete contents of this ZIP into the repository root (do not leave the files inside an extra wrapper folder).
3. Commit and push to main.
4. Open Actions. The included workflow builds GradientStudio.aex with Visual Studio 2022 and the bundled After Effects SDK.
5. Download the Gradient-Studio-AEX workflow artifact.

Target host: Adobe After Effects 2023, Windows x64.

## Included

- Native AE effect source and PiPL resource.
- Gradient Studio custom editor UI.
- Gradient stops, midpoint and opacity-stop editing.
- Built-in gradient families / Main Colors.
- Photoshop GRD import, append, remove and persistent imported library.
- Map channel, interpolation, hardness, nonlinearity, symmetry, cycling, offsets and blending controls.
- Adobe After Effects SDK required by the GitHub Actions build.

The standalone effect maps the selected gradient onto the input layer. The ASCII/Source target selector is retained from the shared editor UI for parameter continuity; in this standalone effect both selections map the source layer because no ASCII generator is included.
