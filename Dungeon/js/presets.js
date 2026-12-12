// Built-in presets: partial settings applied over DEFAULTS. Font "file:<name>" resolves to an installed font by file name.
window.ASP = {
  'Golden Grimoire': {
    engine: 'ascii', charset: 'fraktur', font: 'bundled:UnifrakturMaguntia.ttf', fit: 'fill', cell: 5, aspect: 0.8, glyphScale: 0.96,
    dither: 'bayer4', ditherStrength: 0.8, invert: true, emptyBelow: 0.06,
    colorMode: 'palette', palette: 'custom', customPalette: '#3a1d0c #8c5a26 #e9c27a #fff4d6', bg: 'color', bgColor: '#050304'
  },
  'Pixel Crypt': {
    engine: 'ascii', charset: 'custom', customChars: ' .:+xX#', font: 'bundled:Silkscreen-Regular.ttf', fit: 'grid', cell: 7, aspect: 0.8, glyphScale: 1,
    dither: 'bayer4', ditherStrength: 1, invert: true, emptyBelow: 0.04,
    colorMode: 'palette', palette: 'custom', customPalette: '#2a0b3d #8c3cdd #ff3355 #ffd1dc', bg: 'color', bgColor: '#020103'
  },
  'Arcade Tomb': {
    engine: 'ascii', charset: 'caps', font: 'bundled:PressStart2P-Regular.ttf', fit: 'fill', cell: 6, aspect: 1, glyphScale: 0.9,
    dither: 'bayer8', ditherStrength: 1, invert: true, emptyBelow: 0.05, glitch: 0.2,
    colorMode: 'palette', palette: 'pico8', bg: 'color', bgColor: '#000000'
  },
  'CRT Ghost': {
    engine: 'ascii', charset: 'dense', font: 'bundled:VT323-Regular.ttf', fit: 'grid', cell: 7, aspect: 0.5, glyphScale: 1.05,
    dither: 'blue', ditherStrength: 0.8, invert: true, emptyBelow: 0.03, jitter: 0.1,
    colorMode: 'single', fg: '#ffb000', bg: 'color', bgColor: '#0a0500',
    bloom: true, bloomRadius: 3, bloomIntensity: 1, bloomBlend: 'screen'
  },
  'Blood Fraktur': {
    engine: 'ascii', charset: 'fraktur', font: 'bundled:UnifrakturMaguntia.ttf', fit: 'fill', cell: 6, aspect: 0.8,
    dither: 'bayer8', ditherStrength: 1, invert: true, emptyBelow: 0.05, depth: 1.2,
    colorMode: 'single', fg: '#ff2a45', bg: 'color', bgColor: '#07050b',
    bloom: true, bloomRadius: 4, bloomIntensity: 1, bloomBlend: 'screen'
  },
  'Paper Fraktur': {
    engine: 'ascii', charset: 'fraktur', font: 'bundled:UnifrakturMaguntia.ttf', fit: 'fill', cell: 5, aspect: 0.8,
    dither: 'bayer4', ditherStrength: 0.8, invert: false, emptyBelow: 0.05, colorMode: 'single', fg: '#1d1712', bg: 'none'
  },
  'Green Terminal': {
    engine: 'ascii', charset: 'standard', font: 'file:consola.ttf', fit: 'grid', cell: 7, aspect: 0.55, glyphScale: 1,
    dither: 'bayer4', ditherStrength: 0.7, invert: true, emptyBelow: 0.04, glitch: 0.15,
    colorMode: 'single', fg: '#39ff6a', bg: 'color', bgColor: '#020a04',
    bloom: true, bloomRadius: 3, bloomIntensity: 0.9, bloomBlend: 'screen'
  },
  'Matrix Hex': {
    engine: 'ascii', charset: 'hex', font: 'file:consolab.ttf', fit: 'grid', cell: 6, aspect: 0.6, glyphScale: 1,
    dither: 'blue', ditherStrength: 1, invert: true, emptyBelow: 0.03, jitter: 0.2, glitch: 0.3,
    colorMode: 'palette', palette: 'custom', customPalette: '#003b12 #00a83a #6dff9a #e6ffe9', bg: 'color', bgColor: '#000000'
  },
  'VHS Blocks': {
    engine: 'ascii', charset: 'blocks', font: 'file:consola.ttf', fit: 'grid', cell: 6, aspect: 0.6, glyphScale: 1.02,
    dither: 'bayer8', ditherStrength: 1, invert: true, emptyBelow: 0.03,
    colorMode: 'palette', palette: 'cyber', bg: 'color', bgColor: '#0d0221'
  },
  'Game Boy': {
    engine: 'dither', pixel: 3, algo: 'bayer4', palette: 'gameboy', chroma: 'luma', strength: 1, dropColor: 'none', bg: 'none'
  },
  'Macintosh 1-bit': {
    engine: 'dither', pixel: 1.5, algo: 'atkinson', palette: 'mono', chroma: 'luma', strength: 1, dropColor: 'lightest', bg: 'none'
  },
  'Synthwave': {
    engine: 'dither', pixel: 2.5, algo: 'bayer8', palette: 'cyber', chroma: 'nearest', strength: 1, contrast: 1.2, dropColor: 'none', bg: 'none'
  },
  'Riso Print': {
    engine: 'dither', pixel: 2, algo: 'floyd', palette: 'riso', chroma: 'nearest', strength: 0.9, dropColor: 'lightest', bg: 'none'
  },
  '8-bit Hero': {
    engine: 'pixel', pxSize: 10, pxPalette: 'auto', colors: 12, pxAlgo: 'none', cleanup: 1, outline: 'dark', dropColor: 'none', contrast: 1.15, bg: 'none'
  },
  'Game Boy Sprite': {
    engine: 'pixel', pxSize: 8, pxPalette: 'gameboy', pxAlgo: 'bayer4', strength: 0.7, cleanup: 1, outline: 'none', dropColor: 'none', bg: 'none'
  },
  'Pico Dungeon': {
    engine: 'pixel', pxSize: 6, pxPalette: 'pico8', pxAlgo: 'bayer2', strength: 0.6, cleanup: 0, outline: 'none', dropColor: 'none', bg: 'none'
  },
  'Glitch Terminal': {
    engine: 'ascii', charset: 'standard', font: 'file:consola.ttf', fit: 'grid', cell: 7, aspect: 0.55, glyphScale: 1,
    dither: 'bayer4', ditherStrength: 0.8, invert: true, emptyBelow: 0.04, glitch: 0.3,
    colorMode: 'single', fg: '#e6e6ff', bg: 'color', bgColor: '#05040a',
    dispType: 'glitch', dispAmount: 18, dispScale: 40, aberration: 2, aberrationOpacity: 0.9, aberrationBlend: 'screen'
  },
  'VHS Static': {
    engine: 'dither', pixel: 2.5, algo: 'blue', palette: 'cyber', chroma: 'nearest', strength: 1, dropColor: 'none', bg: 'none',
    grain: 0.3, dispType: 'wave', dispAmount: 6, dispScale: 90, aberration: 1.5, aberrationOpacity: 0.7, aberrationBlend: 'screen'
  },
  'Newsprint': {
    engine: 'shapes', shape: 'dot', cell: 6, minSize: 0, maxSize: 1.35, depth: 1, colorMode: 'single', fg: '#151515', bg: 'none'
  },
  'Braille Ghost': {
    engine: 'shapes', shape: 'braille', cell: 6, maxSize: 0.85, dither: 'bayer4', ditherStrength: 1, invert: true,
    colorMode: 'single', fg: '#d9d0ff', bg: 'color', bgColor: '#07050b'
  },
  'Crosshatch Crypt': {
    engine: 'shapes', shape: 'cross', cell: 7, stroke: 0.16, minSize: 0, maxSize: 1.1, levels: 4, dither: 'bayer4', ditherStrength: 1, invert: true,
    colorMode: 'single', fg: '#c3243f', bg: 'color', bgColor: '#0b0710'
  },
  'Neon Rings': {
    engine: 'shapes', shape: 'ring', cell: 8, stroke: 0.14, minSize: 0.15, maxSize: 1, invert: true,
    colorMode: 'palette', palette: 'cyber', bg: 'color', bgColor: '#0d0221',
    bloom: true, bloomRadius: 5, bloomIntensity: 0.9, bloomBlend: 'screen'
  },
  'Engraving': {
    engine: 'shapes', shape: 'lineH', cell: 4, minSize: 0, maxSize: 1, depth: 1.1, colorMode: 'single', fg: '#1b1b1b', bg: 'none'
  },
  'Alien Signal': {
    engine: 'ascii', charset: 'alien', font: 'file:fam-code.ttf', fit: 'grid', cell: 60, aspect: 0.8, glyphScale: 1.02,
    dither: 'blue', ditherStrength: 0.72, invert: false, emptyBelow: 0.08, colorMode: 'palette', palette: 'gameBoyDMG',
    bg: 'color', bgColor: '#050b12', reverseOrder: false, randomShuffle: 0.12, animationSpeed: 2.5, jitter: 0.06, glitch: 0.12
  },
  'Crossword': {
    engine: 'ascii', charset: 'typewriter', font: 'file:matrix code nfi.ttf', fit: 'grid', cell: 55, aspect: 0.82, glyphScale: 0.94,
    dither: 'bayer4', ditherStrength: 0.9, invert: true, emptyBelow: 0.02, colorMode: 'source', fg: '#fdfdfd',
    bg: 'color', bgColor: '#000000', reverseOrder: false, randomShuffle: 0, animationSpeed: 2, jitter: 0.02
  },
  'Matrix 2': {
    engine: 'ascii', charset: 'binary', font: 'file:matrix code nfi.ttf', fit: 'grid', cell: 50, aspect: 0.62, glyphScale: 1,
    dither: 'blue', ditherStrength: 0.95, invert: false, emptyBelow: 0.02, colorMode: 'single', fg: '#00ff72',
    bg: 'color', bgColor: '#000000', reverseOrder: false, randomShuffle: 0.22, animationSpeed: 8, jitter: 0.04, glitch: 0.1
  },
  'Motherboard': {
    engine: 'ascii', charset: 'circuits1', font: 'file:fam-code.ttf', fit: 'grid', cell: 60, aspect: 0.78, glyphScale: 1.04,
    dither: 'blue', ditherStrength: 0.65, invert: false, emptyBelow: 0.025, colorMode: 'palette', palette: 'custom',
    customPalette: '#06131b #0b5d63 #16b6a4 #b3f7d8', bg: 'color', bgColor: '#02080d',
    reverseOrder: false, randomShuffle: 0.18, animationSpeed: 4, jitter: 0.04, glitch: 0.06
  },
  'Mosaic': {
    engine: 'mosaic', mosaic: true, mosaicCell: 60, mosaicTone: 0.6, mosaicGrid: true, mosaicGridColor: '#000000',
    charset: 'custom', customChars: '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ', font: 'file:matrix code nfi.ttf',
    fit: 'grid', cell: 60, aspect: 1, glyphScale: 0.58, dither: 'bayer4', ditherStrength: 0.6,
    invert: true, emptyBelow: 0, alphaCut: 0.02, depth: 1.1, autoSort: true,
    colorMode: 'palette', palette: 'custom', customPalette: '#0a1424 #1c2d44 #3c536b #6d8298 #b8c7d6 #edf4fa',
    fg: '#eaf2ff', bg: 'color', bgColor: '#0b1424', reverseOrder: false, randomShuffle: 0.25,
    animationSpeed: 1.5, jitter: 0.12, glitch: 0, mosaicGap: 0.035, mosaicStrength: 200
  },
  "Thermal Blueprint": {
    engine: "ascii",
    charset: "circuits2",
    font: "file:fam-code.ttf",
    fit: "grid",
    cell: 7,
    aspect: 0.72,
    glyphScale: 1.02,
    dither: "blue",
    ditherStrength: 0.82,
    invert: false,
    emptyBelow: 0.025,
    depth: 1.2,
    colorMode: "palette",
    palette: "custom",
    customPalette: "#06111c #12536a #19b7a5 #d8f4d8",
    bg: "color",
    bgColor: "#030b12",
    randomShuffle: 0.08,
    animationSpeed: 2,
    jitter: 0.025,
    glitch: 0.035,
    grain: 0.025,
    seed: 41
  },
  "Moonlit Etching": {
    engine: "shapes",
    shape: "lineD",
    cell: 5.5,
    shapeCell: 5.5,
    minSize: 0.08,
    maxSize: 1.15,
    stroke: 0.14,
    levels: 5,
    shapeDither: "halftone",
    shapeDitherStrength: 0.78,
    invert: true,
    depth: 1.15,
    colorMode: "palette",
    palette: "gothicBit",
    bg: "color",
    bgColor: "#10111d",
    bloom: true,
    bloomRadius: 4.5,
    bloomIntensity: 0.55,
    bloomBlend: "screen",
    grain: 0.018,
    seed: 73
  },
  "Prism Mosaic": {
    engine: "mosaic",
    mosaic: true,
    mosaicCell: 42,
    mosaicTone: 0.92,
    cell: 42,
    aspect: 1,
    fit: "grid",
    dither: "bayer4",
    ditherStrength: 0.8,
    invert: false,
    emptyBelow: 0,
    alphaCut: 0.02,
    depth: 1.15,
    autoSort: true,
    colorMode: "palette",
    palette: "custom",
    customPalette: "#090b2a #34206d #8054c7 #ef4f9b #ffb86b #f8f4df",
    bg: "color",
    bgColor: "#08091a",
    mosaicGrid: true,
    mosaicGridColor: "#120d2c",
    mosaicGap: 0.018,
    mosaicStrength: 245,
    grain: 0.025,
    seed: 97
  }
};
