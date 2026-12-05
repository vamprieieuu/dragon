# ASCII Dungeon changelog

Each version has up to three parts: **New**, **Fixed**, **Changed**. `tools/release.ps1` copies the section of the version it releases into the GitHub release, and the app shows it in the update window.

## 1.3.1

### New
- Before / After: a button in the toolbar (or the C key) shows the original left of a divider and the art right of it. Drag the divider, double-click it to centre it. Zoom and pan move both sides together, and it works on video frames too.

### Fixed
- The Preview button on the video timeline had smaller lettering than the buttons next to it.

## 1.3.0

### New
- Video in ASCII Dungeon App: open or drop a video (MP4, MOV, MKV, WebM, AVI and more), scrub it frame by frame and see every setting on the current frame.
- Play renders the video live while you change settings. Preview renders it once at the window's size and then plays it in real time with sound, looped. Frames already previewed show green on the timeline.
- Frame rate on the timeline: Source, or 60 down to 8 fps. The preview and the export use it.
- Export video: MP4 in H.264 or H.265 with the source audio, or a PNG or EXR sequence with alpha for compositing. EXR frames are linear half float, ready for After Effects.
- Quality: Low (720p), Medium (1080p), High (the video's own size) and Source (its own size and bitrate).
- Pick the folder and the name in the export window. An export never replaces a file: it adds -2, -3 to the name.
- Rendering uses every processor core. The settings are locked while it runs, the timeline shows the progress, and Cancel or Esc stops it.
- Frame SVG and Frame PNG save the current frame.
- The app deletes its preview frames and browser caches when it closes.
- The font list shows only the fonts that can draw the chosen character set. A font that cannot (Blocks in VT323, say) is swapped for one that can, and Randomize no longer rolls such pairs. Custom characters a font lacks get a message instead of an empty picture.
- Feedback, next to the version in the header: Report a bug and Suggest a feature open a ready GitHub issue. A bug report adds the version, Windows, your settings and the recent errors. Add a screenshot of the window or any image: it goes to the clipboard, paste it into the issue with Ctrl+V.
- ffmpeg comes with the app (the setup is about 75 MB). Updates leave it in place. Updating from 1.2 with Update now? The app downloads ffmpeg the first time you open a video (about 90 MB, once).

### Changed
- One red button at a time: Open image while the window is empty, then Save SVG, or Export video for a video. Save stays off until there is something to save.
- Sections fold: click a heading. The app remembers which ones are folded; Updates starts folded.
- Timeline: pixel icons for previous frame, play and next frame, play stands out, frame rates read "30 fps", and the shortcuts sit in the status bar.
- Labels and buttons use the terminal font, a size up, and dim text is brighter, so both read better on the dark panels. The small pixel lettering sits on its own 8 px grid and stays sharp at any Windows scaling.
- Alt + drag moves any slider ten times finer.
- Sliders have a bigger handle. Long font names show in full on hover. The bloom warning shows only with bloom on.
- The empty preview says that the wheel zooms and dragging pans.

### Fixed
- Very heavy art (millions of points) could leave the preview blank until a setting changed: one huge path was too much for the graphics card. It is drawn in parts now.
- In the window, a single Alt press no longer arms the window menu, so Space after Alt plays the video instead of opening the menu.

## 1.2.2

### Fixed
- Copy TXT in Illustrator left the clipboard empty. It now copies through Windows and says so only when the text is really there.
- Copy TXT is greyed out outside the ASCII engine, which is the only one that makes text.

## 1.2.1

### New
- Updates check for a new version every time the app or plugin starts and offer it right away.
- Update now downloads, installs and restarts by itself, with a progress bar in the update window: no setup window. The Illustrator panel reloads itself.
- After an update, the first start shows what is new.

## 1.2.0

### New
- ASCII Dungeon App, a standalone program: open an image from disk, drop it on the preview or paste it (PNG, JPG, WebP, GIF, BMP, SVG), then save the result as SVG or PNG. No Illustrator or VectorCraft needed. Install it with ASCII-Dungeon-App-Setup.exe.
- Saved SVGs carry the baked bloom as an embedded image.
- Beta section with Live text (Illustrator, ASCII engine): characters come in as editable text, one line per row, each character in its own colour and on its cell even with proportional fonts. The font has to be installed in Windows. No aberration on live text.

### Changed
- New names: ASCII Dungeon Plugin (Illustrator, Window > Extensions > ASCII Dungeon Plugin), ASCII Dungeon Plugin for VectorCraft, and ASCII Dungeon App.
- VectorCraft edition: the app has its own window now instead of a browser page, with no browser menus or pop-ups. SVG and PNG exports ask where to save. Closing the window closes the app. On a PC without the WebView2 runtime it still opens in Edge or Chrome as before.
- Randomize is now a pixel d20 with a caption. It tumbles when you roll, and the torches in the header burn frame by frame.
- Randomize rolls everything, the engine included, not only the current engine's settings.
- Rolls stay readable: the grid is sized to the selection, ink goes on the subject and always stands out from the background, at most one strong FX, scaled to the cell. Rolls that come out nearly empty or solid are rolled again. Bloom and Live text are left as they are.

### Fixed
- The VectorCraft window no longer offers to translate the page.
- Grab failed on very large art in Illustrator ("Specified value less than minimum allowed value"). Big selections are now captured at 72 ppi and scaled down in the panel.
- After an update the Illustrator panel could keep running old code until Illustrator was restarted. It now reloads its script every time it opens.

## 1.1.0 - 2026-10-12

### New
- Pixel art engine: pixel grid with an auto palette taken from the image (or any preset palette), stray pixel cleanup, outline, optional dither. Pixels merge into few rectangles, so files stay light.
- FX section: noise grain, displacement (noise warp, wave, glitch blocks) and chromatic aberration.
- Randomize button: shuffles the settings of the current engine.
- New presets: 8-bit Hero, Game Boy Sprite, Pico Dungeon, Glitch Terminal, VHS Static.
- Glyph detail option: Simplified (default, about 4 times fewer points), Pixel blocks, Full curves.
- Setup window in the ASCII Dungeon style, with a step-by-step guide on first use.
- Version badge, "What's new" and Check for updates: new versions download from GitHub and install from the app.
- Pixel skull icons for the panel, the app and the installers.

### Fixed
- Grab selection in Illustrator works inside the current document; it no longer opens a temporary file.
- Zooming the preview no longer freezes the window: only the visible area is drawn.
- Heavy output in Illustrator and VectorCraft: art is split into bands, so the host only redraws what is on screen.
- Hairline seams between neighbouring blocks in pixel and dither output.
- The VectorCraft bridge no longer quits while its window is minimised.

### Changed
- Bloom is opt-in and marked as heavy; by default it is baked into one image instead of live blurred copies. Only a few presets turn it on.
- Preview: mouse wheel zooms at the cursor, drag pans, double-click fits.

## 1.0.0 - 2026-10-12

### New
- First release: ASCII, dither and shapes engines, presets, bloom, Illustrator extension and VectorCraft bridge, Windows installers.
