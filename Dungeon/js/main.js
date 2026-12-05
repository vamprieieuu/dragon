/* ASCII Dungeon UI: settings, preview, presets. The host adapter (window.HOST) talks to the app. */
(function () {
  'use strict';
  var H = window.HOST, opentype = H.opentype || window.opentype;
  var E = window.ASE, $ = function (id) { return document.getElementById(id); };

  // ---------- defaults & schema ----------
  var DEFAULTS = {
    engine: 'ascii',
    brightness: 0, contrast: 1, gamma: 1, invert: false, emptyBelow: 0.05, alphaCut: 0.02, seed: 7,
    charset: 'fraktur', customChars: ' .:-=+*#%@', autoSort: true, font: 'bundled:UnifrakturMaguntia.ttf', fit: 'fill',
    cell: 6, aspect: 0.8, glyphScale: 0.96, depth: 1, offset: 0, dither: 'bayer4', ditherStrength: 0.8, jitter: 0, glitch: 0,
    pixel: 3, algo: 'bayer8', palette: 'grey4', customPalette: '#02031e #ed1438 #f6eddb', chroma: 'luma', threshold: 0, strength: 1, dropColor: 'lightest',
    shape: 'dot', minSize: 0, maxSize: 1, stroke: 0.18, levels: 0,
    colorMode: 'single', fg: '#ee3745', bg: 'none', bgColor: '#ffffff', zoom: '1',
    bloom: false, bloomRadius: 4, bloomIntensity: 0.8, bloomBlend: 'screen', bloomMode: 'baked', detail: 'simple', pixelRes: 6,
    pxSize: 10, pxPalette: 'auto', colors: 8, pxAlgo: 'none', cleanup: 1, outline: 'none', outlineColor: '#000000',
    grain: 0, dispType: 'none', dispAmount: 12, dispScale: 60, aberration: 0, aberrationOpacity: 0.8, aberrationBlend: 'screen', liveText: false
  };
  var DITHERS = [['none', 'None'], ['bayer2', 'Bayer 2×2'], ['bayer4', 'Bayer 4×4'], ['bayer8', 'Bayer 8×8'], ['bayer16', 'Bayer 16×16'],
    ['halftone', 'Halftone (cluster)'], ['radial', 'Radial'], ['linesH', 'Horizontal lines'], ['linesV', 'Vertical lines'], ['linesD', 'Diagonal lines'],
    ['white', 'White noise'], ['blue', 'Blue noise'], ['floyd', 'Floyd–Steinberg'], ['atkinson', 'Atkinson'], ['stucki', 'Stucki'], ['sierraLite', 'Sierra Lite']];
  var PALS = [['mono', 'Mono 1-bit'], ['grey4', 'Grey 2-bit (4)'], ['grey8', 'Grey 3-bit (8)'], ['gameboy', 'Game Boy'], ['cga0', 'CGA 0'], ['cga1', 'CGA 1'],
    ['pico8', 'Pico-8 (16)'], ['rgb3', '3-bit RGB (8)'], ['sepia', 'Sepia'], ['riso', 'Risograph'], ['cyber', 'Cyberpunk'], ['custom', 'Custom…']];
  var CHARSETS = [['fraktur', 'Fraktur letters'], ['caps', 'Capitals'], ['standard', 'Classic  .:-=+*#%@'], ['dense', 'Dense (70)'], ['blocks', 'Blocks ░▒▓█'],
    ['binary', 'Binary 01'], ['hex', 'Hex'], ['symbols', 'Symbols'], ['slashes', 'Slashes'], ['custom', 'Custom…']];
  var isA = function (s) { return s.engine === 'ascii'; }, isD = function (s) { return s.engine === 'dither'; }, isS = function (s) { return s.engine === 'shapes'; }, isP = function (s) { return s.engine === 'pixel'; };

  var SECTIONS = [
    { title: 'Engine', rows: [
      { id: 'engine', label: 'Engine', type: 'select', options: [['ascii', 'ASCII / characters'], ['dither', 'Dither'], ['shapes', 'Dots · blocks · braille'], ['pixel', 'Pixel art']] }] },
    { title: 'Characters', show: isA, rows: [
      { id: 'charset', label: 'Character set', type: 'select', options: CHARSETS },
      { id: 'customChars', label: 'Inject chars', type: 'text', show: function (s) { return s.charset === 'custom'; } },
      { id: 'autoSort', label: 'Sort by ink', type: 'check' },
      { id: 'font', label: 'Font', type: 'select', options: [] },
      { id: 'fit', label: 'Glyph fit', type: 'select', options: [['fill', 'Fill cell'], ['grid', 'Font size (mono grid)']], show: function () { return !live(); } },
      { id: 'detail', label: 'Glyph detail', type: 'select', options: [['simple', 'Simplified (light)'], ['pixel', 'Pixel blocks (lightest)'], ['full', 'Full curves (heavy)']], show: function () { return !live(); } },
      { id: 'pixelRes', label: 'Pixel grid', type: 'range', min: 3, max: 14, step: 1, show: function (s) { return s.detail === 'pixel' && !live(); } },
      { id: 'cell', label: 'Cell size', type: 'range', min: 1, max: 40, step: 0.25, unit: 'pt' },
      { id: 'aspect', label: 'Cell width', type: 'range', min: 0.3, max: 1.5, step: 0.01, unit: '×' },
      { id: 'glyphScale', label: 'Glyph scale', type: 'range', min: 0.4, max: 1.6, step: 0.01 },
      { id: 'depth', label: 'Depth', type: 'range', min: 0.3, max: 3, step: 0.01 },
      { id: 'offset', label: 'Char offset', type: 'range', min: -12, max: 12, step: 1 },
      { id: 'dither', label: 'Dither', type: 'select', options: DITHERS },
      { id: 'ditherStrength', label: 'Dither amount', type: 'range', min: 0, max: 1.5, step: 0.01 },
      { id: 'jitter', label: 'Jitter', type: 'range', min: 0, max: 0.6, step: 0.01 },
      { id: 'glitch', label: 'Glitch rows', type: 'range', min: 0, max: 1, step: 0.01 }] },
    { title: 'Dither', show: isD, rows: [
      { id: 'pixel', label: 'Pixel size', type: 'range', min: 0.25, max: 30, step: 0.25, unit: 'pt' },
      { id: 'algo', label: 'Algorithm', type: 'select', options: DITHERS.slice(1) },
      { id: 'palette', label: 'Palette', type: 'select', options: PALS },
      { id: 'customPalette', label: 'Colours', type: 'text', show: function (s) { return s.palette === 'custom'; } },
      { id: 'chroma', label: 'Chroma', type: 'select', options: [['luma', 'Luminance'], ['nearest', 'Nearest colour']] },
      { id: 'threshold', label: 'Threshold', type: 'range', min: -0.5, max: 0.5, step: 0.01 },
      { id: 'strength', label: 'Effect strength', type: 'range', min: 0, max: 1.5, step: 0.01 },
      { id: 'dropColor', label: 'Empty colour', type: 'select', options: [['lightest', 'Lightest'], ['darkest', 'Darkest'], ['none', 'None']] }] },
    { title: 'Shapes', show: isS, rows: [
      { id: 'shape', label: 'Shape', type: 'select', options: [['dot', 'Dots'], ['square', 'Blocks'], ['diamond', 'Diamonds'], ['cross', 'Crosses'], ['ring', 'Rings'],
        ['lineH', 'Lines horizontal'], ['lineV', 'Lines vertical'], ['lineD', 'Lines diagonal'], ['braille', 'Braille ⣿']] },
      { id: 'cell', label: 'Cell size', type: 'range', min: 1, max: 40, step: 0.25, unit: 'pt' },
      { id: 'minSize', label: 'Min size', type: 'range', min: 0, max: 1, step: 0.01, show: function (s) { return s.shape !== 'braille'; } },
      { id: 'maxSize', label: 'Max size', type: 'range', min: 0.1, max: 1.6, step: 0.01 },
      { id: 'stroke', label: 'Stroke', type: 'range', min: 0.05, max: 0.5, step: 0.01, show: function (s) { return s.shape === 'cross' || s.shape === 'ring'; } },
      { id: 'depth', label: 'Depth', type: 'range', min: 0.3, max: 3, step: 0.01, show: function (s) { return s.shape !== 'braille'; } },
      { id: 'levels', label: 'Size steps', type: 'range', min: 0, max: 8, step: 1, show: function (s) { return s.shape !== 'braille'; } },
      { id: 'dither', label: 'Dither', type: 'select', options: DITHERS, show: function (s) { return s.shape === 'braille' || s.levels > 1; } },
      { id: 'ditherStrength', label: 'Dither amount', type: 'range', min: 0, max: 1.5, step: 0.01, show: function (s) { return s.shape === 'braille' || s.levels > 1; } }] },
    { title: 'Pixel art', show: isP, rows: [
      { id: 'pxSize', label: 'Pixel size', type: 'range', min: 2, max: 40, step: 0.5, unit: 'pt' },
      { id: 'pxPalette', label: 'Palette', type: 'select', options: [['auto', 'Auto from image']].concat(PALS) },
      { id: 'colors', label: 'Colours', type: 'range', min: 2, max: 32, step: 1, show: function (s) { return s.pxPalette === 'auto'; } },
      { id: 'customPalette', label: 'Custom', type: 'text', show: function (s) { return s.pxPalette === 'custom'; } },
      { id: 'pxAlgo', label: 'Dither', type: 'select', options: [['none', 'None (clean)']].concat(DITHERS.slice(1)) },
      { id: 'strength', label: 'Dither amount', type: 'range', min: 0, max: 1.5, step: 0.01, show: function (s) { return s.pxAlgo !== 'none'; } },
      { id: 'cleanup', label: 'Clean stray px', type: 'range', min: 0, max: 3, step: 1 },
      { id: 'outline', label: 'Outline', type: 'select', options: [['none', 'None'], ['dark', 'Darkest colour'], ['color', 'Custom colour']] },
      { id: 'outlineColor', label: 'Outline colour', type: 'color', show: function (s) { return s.outline === 'color'; } },
      { id: 'dropColor', label: 'Empty colour', type: 'select', options: [['none', 'None'], ['lightest', 'Lightest'], ['darkest', 'Darkest']] }] },
    { title: 'FX', rows: [
      { id: 'grain', label: 'Noise grain', type: 'range', min: 0, max: 1, step: 0.01 },
      { id: 'dispType', label: 'Displace', type: 'select', options: [['none', 'None'], ['noise', 'Noise warp'], ['wave', 'Wave'], ['glitch', 'Glitch blocks']] },
      { id: 'dispAmount', label: 'Amount', type: 'range', min: 0, max: 80, step: 0.5, unit: 'pt', show: function (s) { return s.dispType !== 'none'; } },
      { id: 'dispScale', label: 'Scale', type: 'range', min: 4, max: 300, step: 1, unit: 'pt', show: function (s) { return s.dispType !== 'none'; } },
      { id: 'aberration', label: 'Chromatic ab.', type: 'range', min: 0, max: 12, step: 0.25, unit: 'pt' },
      { id: 'aberrationOpacity', label: 'Ab. opacity', type: 'range', min: 0, max: 1, step: 0.01, show: function (s) { return s.aberration > 0; } },
      { id: 'aberrationBlend', label: 'Ab. blend', type: 'select', options: [['screen', 'Screen (on dark)'], ['multiply', 'Multiply (on light)'], ['normal', 'Normal']], show: function (s) { return s.aberration > 0; } },
      { id: 'abNote', type: 'note', text: '⚠ Aberration adds two full copies of the art: three times the objects.', show: function (s) { return s.aberration > 0; } }] },
    { title: 'Tone', rows: [
      { id: 'brightness', label: 'Brightness', type: 'range', min: -0.6, max: 0.6, step: 0.01 },
      { id: 'contrast', label: 'Contrast', type: 'range', min: 0.2, max: 4, step: 0.01 },
      { id: 'gamma', label: 'Gamma', type: 'range', min: 0.3, max: 3, step: 0.01 },
      { id: 'emptyBelow', label: 'Empty below', type: 'range', min: 0, max: 0.95, step: 0.01 },
      { id: 'invert', label: 'Invert', type: 'check' },
      { id: 'seed', label: 'Seed', type: 'range', min: 1, max: 99, step: 1 }] },
    { title: 'Colour', rows: [
      { id: 'colorMode', label: 'Colour mode', type: 'select', options: [['single', 'Single colour'], ['original', 'Original colours'], ['palette', 'Palette by tone']], show: function (s) { return !isD(s) && !isP(s); } },
      { id: 'fg', label: 'Ink colour', type: 'color', show: function (s) { return !isD(s) && !isP(s) && s.colorMode === 'single'; } },
      { id: 'palette', label: 'Palette', type: 'select', options: PALS, show: function (s) { return !isD(s) && !isP(s) && s.colorMode === 'palette'; } },
      { id: 'customPalette', label: 'Colours', type: 'text', show: function (s) { return !isD(s) && !isP(s) && s.colorMode === 'palette' && s.palette === 'custom'; } },
      { id: 'bg', label: 'Background', type: 'select', options: [['none', 'None (transparent)'], ['color', 'Colour']] },
      { id: 'bgColor', label: 'Bg colour', type: 'color', show: function (s) { return s.bg === 'color'; } }] },
    { title: 'Bloom', rows: [
      { id: 'bloom', label: 'Bloom', type: 'check' },
      { id: 'bloomNote', type: 'note', text: H.standalone ? '⚠ Heavy: blur slows the preview. Saved SVGs carry the glow as an embedded image.' : '⚠ Heavy: blur slows the preview and the file in ' + H.name + '. Keep Output on Baked image.', show: function (s) { return s.bloom; } },
      { id: 'bloomRadius', label: 'Radius', type: 'range', min: 0.5, max: 30, step: 0.5, unit: 'pt', show: function (s) { return s.bloom; } },
      { id: 'bloomIntensity', label: 'Intensity', type: 'range', min: 0, max: 2, step: 0.01, show: function (s) { return s.bloom; } },
      { id: 'bloomBlend', label: 'Blend', type: 'select', options: [['screen', 'Screen (on dark)'], ['lighten', 'Lighten'], ['normal', 'Normal, under art (on light)']], show: function (s) { return s.bloom; } },
      { id: 'bloomMode', label: 'Output', type: 'select', options: [['baked', 'Baked image (fast)'], ['live', 'Live blur (editable, heavy)']], show: function (s) { return s.bloom; } }] },
    { title: 'Beta', show: function (s) { return isA(s) && H.edition === 'illustrator'; }, rows: [
      { id: 'liveText', label: 'Live text', type: 'check' },
      { id: 'liveNote', type: 'note', text: 'Characters come in as editable text, one line per row. The font has to be installed in Windows. Glyphs keep the font\'s own shapes, so Glyph fit and Glyph detail are off. No aberration. Big grids take a while.', show: function (s) { return s.liveText; } }] }
  ];
  // live text uses the font as it is: glyphs at font size, full curves
  function live() { return S.liveText && S.engine === 'ascii' && H.edition === 'illustrator'; }

  // ---------- state ----------
  var S = load('asciiDungeon.settings', null) || clone(DEFAULTS);
  Object.keys(DEFAULTS).forEach(function (k) { if (!(k in S)) S[k] = DEFAULTS[k]; });
  var SRC = null;          // {img ImageData, bounds, w, h}
  var RESULT = null, glyphCache = { key: '', glyphs: null }, fontCache = {}, FONTS = [];

  function clone(o) { return JSON.parse(JSON.stringify(o)); }
  function load(k, d) { try { var v = localStorage.getItem(k); return v ? JSON.parse(v) : d; } catch (e) { return d; } }
  function save(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch (e) {} }
  function status(msg, cls) {
    var el = $('status'); el.textContent = msg || ''; el.className = cls || '';
    if (msg && cls === 'err' && !/^Heavy output/.test(msg) && window.ADERRORS) window.ADERRORS.add('status', msg); // for bug reports
  }

  // ---------- fonts ----------
  function scanFonts() {
    var once = false;
    H.listFonts(function (list) {
      FONTS = list; S.font = resolveFont(S.font); fillFontSelect();
      // load Randomize's fonts ahead, so a roll can be measured before it is shown
      if (!once) { once = true; ROLL_FONTS.forEach(function (id) { getFont(resolveFont(id)); }); }
    });
  }
  function resolveFont(id) {
    if (FONTS.some(function (f) { return f.id === id; })) return id;
    var base = String(id).replace(/^(file|bundled):/, '').split(/[\\/]/).pop().toLowerCase();
    var m = FONTS.filter(function (f) { return f.base === base; })[0];
    return m ? m.id : DEFAULTS.font;
  }
  // A font fits a character set when it has a glyph for every character of it. f.cover comes from the host's
  // font scan; until a font is scanned (or for Custom chars) it counts as fitting.
  function fontFits(f, charset) { return !f.cover || charset === 'custom' || f.cover.indexOf(charset) >= 0; }
  function fontById(id) { return FONTS.filter(function (f) { return f.id === id; })[0]; }
  // the font to switch to when the current one cannot draw the set: the Fraktur default for letters,
  // then Consolas, then a bundled font, then any font that fits
  function bestFont(charset) {
    var ok = FONTS.filter(function (f) { return !f.bad && f.cover && fontFits(f, charset); });
    var def = fontById(resolveFont(DEFAULTS.font));
    if ((charset === 'fraktur' || charset === 'caps') && def && fontFits(def, charset)) return def.id;
    var cons = FONTS.filter(function (f) { return /^consola\.ttf$/i.test(f.base) && !f.bad; })[0];
    var pick = ok.filter(function (f) { return f === cons; })[0] || ok.filter(function (f) { return /^bundled:/.test(f.id); })[0] || ok[0] ||
      (cons && !cons.cover ? cons : null); // while the scan runs: Consolas draws every built-in set
    return pick ? pick.id : S.font;
  }
  // rebuilt only when the set or the scanned fonts change (syncUI runs on every slider move)
  var fontSelKey = '';
  function fillFontSelect() {
    var sel = document.querySelector('[data-id="font"]'); if (!sel) return;
    var cur = fontById(S.font);
    if (cur && !fontFits(cur, S.charset)) { S.font = bestFont(S.charset); schedule(); }
    var key = S.charset + '|' + FONTS.length + '|' + FONTS.filter(function (f) { return f.cover || f.bad; }).length;
    if (key === fontSelKey) { sel.value = S.font; return; }
    fontSelKey = key;
    sel.innerHTML = '';
    FONTS.filter(function (f) { return !f.bad && fontFits(f, S.charset); }).forEach(function (f) { var o = document.createElement('option'); o.value = f.id; o.textContent = f.name; sel.appendChild(o); });
    sel.value = S.font;
  }
  // fonts load asynchronously: null until ready, then a re-render
  var fontLoading = {};
  function getFont(id) {
    if (fontCache[id]) return fontCache[id];
    var f = FONTS.filter(function (x) { return x.id === id; })[0] || FONTS[0];
    if (!f) return null;
    if (!fontLoading[f.id]) {
      fontLoading[f.id] = 1;
      H.readFont(f).then(function (ab) { fontCache[id] = opentype.parse(ab); schedule(); })
        .catch(function (e) { delete fontLoading[f.id]; status('Font: ' + e.message, 'err'); });
    }
    return null;
  }

  // ---------- glyphs ----------
  function charList() {
    var src = S.charset === 'custom' ? S.customChars : E.CHARSETS[S.charset] || ' ';
    var seen = {}, out = [];
    Array.from(src).forEach(function (c) { if (!seen[c]) { seen[c] = 1; out.push(c); } });
    return out;
  }
  function prepareGlyphs() {
    var cw = S.cell * S.aspect, ch = S.cell, fit = live() ? 'grid' : S.fit, detail = live() ? 'full' : S.detail;
    var key = [S.font, S.charset, S.customChars, fit, S.cell, S.aspect, S.glyphScale, S.autoSort, detail, S.pixelRes].join('|');
    if (glyphCache.key === key) return glyphCache.glyphs;
    var font = getFont(S.font);
    if (!font) return null;
    var upm = font.unitsPerEm, asc = font.ascender, desc = font.descender;
    var cv = document.createElement('canvas'), R = 48; cv.width = cv.height = R;
    var ctx = cv.getContext('2d');
    var glyphs = [];
    charList().forEach(function (c) {
      if (c === ' ') { glyphs.push({ ch: ' ', cmds: [], ink: 0 }); return; }
      var gl = font.charToGlyph(c);
      if (!gl || gl.index === 0) return;
      var cmds;
      if (fit === 'grid') {
        var fsz = ch * S.glyphScale, adv = (gl.advanceWidth || upm) * fsz / upm;
        var p = gl.getPath(-adv / 2, (asc + desc) / 2 * fsz / upm, fsz);
        cmds = p.commands;
      } else {
        var p0 = gl.getPath(0, 0, 100), b = p0.getBoundingBox(), w = b.x2 - b.x1, h = b.y2 - b.y1;
        if (!(w > 0 && h > 0)) { glyphs.push({ ch: c, cmds: [], ink: 0 }); return; }
        var k = Math.min(cw * S.glyphScale / w, ch * S.glyphScale / h) * 100;
        var p1 = gl.getPath(0, 0, k), b1 = p1.getBoundingBox();
        cmds = shift(p1.commands, -(b1.x1 + b1.x2) / 2, -(b1.y1 + b1.y2) / 2);
      }
      if (detail === 'simple') cmds = E.simplifyCmds(cmds, Math.max(cw, ch) * 0.02);
      else if (detail === 'pixel') cmds = pixelize(cmds, cw, ch, S.pixelRes);
      // ink coverage inside the cell
      var sc = R / Math.max(cw, ch);
      ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.clearRect(0, 0, R, R);
      ctx.setTransform(sc, 0, 0, sc, R / 2, R / 2);
      ctx.fill(new Path2D(E_d(cmds)));
      var data = ctx.getImageData(0, 0, R, R).data, sum = 0;
      for (var i = 3; i < data.length; i += 4) sum += data[i];
      glyphs.push({ ch: c, cmds: cmds, ink: sum / 255 / (cw * sc * ch * sc) });
    });
    if (S.autoSort) glyphs.sort(function (a, b) { return a.ink - b.ink; });
    if (!glyphs.length) glyphs.push({ ch: ' ', cmds: [], ink: 0 });
    // what live text needs: the font's PostScript name and each character's advance at the font size
    var fsz = ch * S.glyphScale, adv = {};
    charList().forEach(function (c) { var g2 = font.charToGlyph(c); adv[c] = (g2 && g2.advanceWidth != null ? g2.advanceWidth : upm) * fsz / upm; });
    var nm = font.names.postScriptName || {};
    glyphs.font = { ps: nm.en || Object.keys(nm).map(function (k) { return nm[k]; })[0] || '', size: fsz, base: (asc + desc) / 2 * fsz / upm, adv: adv };
    glyphCache = { key: key, glyphs: glyphs };
    return glyphs;
  }
  // glyph -> blocks on a small grid (gx across), merged into as few rectangles as possible
  function pixelize(cmds, cw, ch, gx) {
    var gy = Math.max(2, Math.round(gx * ch / cw)), sub = 4, cv = document.createElement('canvas');
    cv.width = gx * sub; cv.height = gy * sub;
    var c = cv.getContext('2d');
    c.setTransform(gx * sub / cw, 0, 0, gy * sub / ch, gx * sub / 2, gy * sub / 2);
    c.fill(new Path2D(E_d(cmds)));
    var d = c.getImageData(0, 0, cv.width, cv.height).data, on = [];
    for (var y = 0; y < gy; y++) for (var x = 0; x < gx; x++) {
      var sum = 0;
      for (var yy = 0; yy < sub; yy++) for (var xx = 0; xx < sub; xx++) sum += d[((y * sub + yy) * cv.width + x * sub + xx) * 4 + 3];
      on[y * gx + x] = sum / (sub * sub * 255) > 0.45;
    }
    // horizontal runs, then stack identical runs vertically
    var rects = [], open = {};
    for (var r = 0; r <= gy; r++) {
      var runs = {};
      if (r < gy) for (var x0 = 0; x0 < gx;) { if (!on[r * gx + x0]) { x0++; continue; } var x1 = x0; while (x1 < gx && on[r * gx + x1]) x1++; runs[x0 + ':' + x1] = 1; x0 = x1; }
      Object.keys(open).forEach(function (key) { if (!runs[key]) { rects.push(open[key]); delete open[key]; } else { open[key].h++; delete runs[key]; } });
      Object.keys(runs).forEach(function (key) { var p = key.split(':'); open[key] = { x: +p[0], y: r, w: p[1] - p[0], h: 1 }; });
    }
    var sx = cw / gx, sy = ch / gy, out = [];
    rects.forEach(function (q) {
      var X = -cw / 2 + q.x * sx, Y = -ch / 2 + q.y * sy;
      out.push({ type: 'M', x: X, y: Y }, { type: 'L', x: X + q.w * sx, y: Y }, { type: 'L', x: X + q.w * sx, y: Y + q.h * sy }, { type: 'L', x: X, y: Y + q.h * sy }, { type: 'Z' });
    });
    return out;
  }
  function shift(cmds, dx, dy) {
    return cmds.map(function (c) {
      var o = { type: c.type };
      ['x', 'x1', 'x2'].forEach(function (k) { if (c[k] != null) o[k] = c[k] + dx; });
      ['y', 'y1', 'y2'].forEach(function (k) { if (c[k] != null) o[k] = c[k] + dy; });
      return o;
    });
  }
  function E_d(cmds) {
    return cmds.map(function (c) {
      switch (c.type) { case 'M': return 'M' + c.x + ' ' + c.y; case 'L': return 'L' + c.x + ' ' + c.y; case 'Q': return 'Q' + c.x1 + ' ' + c.y1 + ' ' + c.x + ' ' + c.y;
        case 'C': return 'C' + c.x1 + ' ' + c.y1 + ' ' + c.x2 + ' ' + c.y2 + ' ' + c.x + ' ' + c.y; default: return 'Z'; }
    }).join('');
  }

  // ---------- UI ----------
  function buildUI() {
    var root = $('controls'); root.innerHTML = '';
    SECTIONS.forEach(function (sec) {
      var el = document.createElement('section'); el.dataset.sec = sec.title;
      el.innerHTML = '<h2>' + sec.title + '</h2>';
      sec.rows.forEach(function (r) {
        var row = document.createElement('div'); row.className = 'row'; row._def = r;
        if (r.type === 'note') { row.className = 'row note'; row.textContent = r.text; el.appendChild(row); return; }
        var lab = document.createElement('label');
        lab.innerHTML = '<span class="bl">' + r.label[0] + '</span>' + r.label.slice(1);
        row.appendChild(lab);
        var inp;
        if (r.type === 'select') {
          inp = document.createElement('select'); inp.className = 'pill';
          r.options.forEach(function (o) { var op = document.createElement('option'); op.value = o[0]; op.textContent = o[1]; inp.appendChild(op); });
        } else {
          inp = document.createElement('input');
          inp.type = r.type === 'check' ? 'checkbox' : r.type === 'range' ? 'range' : r.type === 'color' ? 'color' : 'text';
          if (r.type === 'range') { inp.min = r.min; inp.max = r.max; inp.step = r.step; }
        }
        inp.dataset.id = r.id;
        row.appendChild(inp);
        if (r.type === 'range') { var v = document.createElement('span'); v.className = 'val'; row.appendChild(v); row._val = v; }
        inp.addEventListener(r.type === 'range' || r.type === 'text' ? 'input' : 'change', function () { onInput(r, inp); });
        if (r.type === 'range') inp.addEventListener('dblclick', function () { S[r.id] = DEFAULTS[r.id]; syncUI(); schedule(); });
        el.appendChild(row);
      });
      root.appendChild(el);
    });
    fillFontSelect();
    foldInit();
  }

  // ---------- collapsible sections: a click on the heading folds it; remembered per section ----------
  var FOLD_KEY = 'asciiDungeon.folded', FOLDED = load(FOLD_KEY, null) || ['Updates'];
  function foldKey(h) { return (h.firstChild && h.firstChild.textContent || '').trim(); }
  function foldInit() {
    document.querySelectorAll('#side section > h2').forEach(function (h) {
      if (!h.querySelector('.chev')) { var c = document.createElement('span'); c.className = 'chev'; c.textContent = '▾'; h.appendChild(c); }
      h.title = 'Fold or unfold';
      h.parentNode.classList.toggle('collapsed', FOLDED.indexOf(foldKey(h)) >= 0);
    });
  }
  document.addEventListener('click', function (e) {
    var h = e.target.closest && e.target.closest('#side section > h2'); if (!h) return;
    var sec = h.parentNode, key = foldKey(h);
    sec.classList.toggle('collapsed');
    FOLDED = FOLDED.filter(function (k) { return k !== key; });
    if (sec.classList.contains('collapsed')) FOLDED.push(key);
    save(FOLD_KEY, FOLDED);
  });
  function onInput(r, inp) {
    var v = r.type === 'check' ? inp.checked : r.type === 'range' ? parseFloat(inp.value) : inp.value;
    S[r.id] = v;
    // pick a sensible font when switching charsets
    if (r.id === 'charset') {
      if (v === 'fraktur' || v === 'caps') S.font = DEFAULTS.font;
      else if (S.font === DEFAULTS.font) { var c = FONTS.filter(function (f) { return /^consola\.ttf$/i.test(f.base); })[0]; if (c) S.font = c.id; }
    }
    syncUI(); schedule();
  }
  function syncUI() {
    if (S.engine === 'ascii') fillFontSelect(); // only the fonts that can draw the character set
    document.querySelectorAll('#controls select').forEach(function (s) { var o = s.selectedOptions[0]; s.title = o ? o.textContent : ''; });
    document.querySelectorAll('#controls section').forEach(function (sec) {
      var def = SECTIONS.filter(function (x) { return x.title === sec.dataset.sec; })[0];
      sec.classList.toggle('hidden', !!(def.show && !def.show(S)));
      Array.prototype.forEach.call(sec.querySelectorAll('.row'), function (row) {
        var r = row._def, inp = row.querySelector('[data-id]');
        if (r.type === 'note') { row.classList.toggle('hidden', !!(r.show && !r.show(S))); return; }
        row.classList.toggle('hidden', !!(r.show && !r.show(S)));
        if (r.type === 'check') inp.checked = !!S[r.id]; else if (document.activeElement !== inp || r.type !== 'text') inp.value = S[r.id];
        if (row._val) row._val.textContent = fmt(S[r.id]) + (r.unit || '');
      });
    });
    save('asciiDungeon.settings', S);
  }
  function fmt(v) { return Math.abs(v) >= 10 || v === Math.round(v) ? String(Math.round(v * 100) / 100) : v.toFixed(2); }

  // ---------- render ----------
  var timer = 0, VIEW = { z: 1, cx: 0, cy: 0 }, BLOOM = null, raf = 0;
  function schedule() { clearTimeout(timer); timer = setTimeout(render, 120); }
  var warpCache = { key: '', img: null };
  function source() {
    var key = [S.dispType, S.dispAmount, S.dispScale, S.seed].join('|');
    if (S.dispType === 'none' || !(S.dispAmount > 0)) return SRC.img;
    if (warpCache.key !== key || warpCache.src !== SRC) warpCache = { key: key, src: SRC, img: E.displace(SRC.img, SRC.w, S) };
    return warpCache.img;
  }
  function compute() {
    if (!SRC) return null;
    var s = clone(S), img = source();
    if (s.engine === 'ascii') { var gl = prepareGlyphs(); return gl ? E.buildAscii(img, SRC.w, SRC.h, s, gl) : null; }
    if (s.engine === 'dither') { s.colorMode = 'palette'; return E.buildDither(img, SRC.w, SRC.h, s); }
    if (s.engine === 'pixel') { s.pixel = s.pxSize; s.palette = s.pxPalette; s.algo = s.pxAlgo; return E.buildPixel(img, SRC.w, SRC.h, s); }
    return E.buildShapes(img, SRC.w, SRC.h, s);
  }

  // drawing lives in js/scene.js (shared with the video workers)
  var SC = window.ADSCENE;
  function bakeBloom() { BLOOM = SC.bakeBloom(RESULT, S); }
  // background, bloom and art. k = device px per pt; (ox, oy) = the pt at the canvas's top-left
  function drawScene(ctx, k, ox, oy, wpx, hpx, preview) { SC.drawScene(ctx, RESULT, S, BLOOM, k, ox, oy, wpx, hpx, preview); }

  function fitK() { var wrap = $('previewWrap'); return Math.max(1e-6, Math.min((wrap.clientWidth - 24) / SRC.w, (wrap.clientHeight - 24) / SRC.h)); }
  function paint() {
    raf = 0;
    var cv = $('preview'), wrap = $('previewWrap'), dpr = window.devicePixelRatio || 1;
    var cw = wrap.clientWidth, chh = wrap.clientHeight, W = Math.round(cw * dpr), Hh = Math.round(chh * dpr);
    if (cv.width !== W || cv.height !== Hh) { cv.width = W; cv.height = Hh; cv.style.width = cw + 'px'; cv.style.height = chh + 'px'; }
    if (!RESULT || !SRC) { cv.getContext('2d').clearRect(0, 0, W, Hh); return; }
    var k = fitK() * VIEW.z;
    drawScene(cv.getContext('2d'), k * dpr, VIEW.cx - cw / 2 / k, VIEW.cy - chh / 2 / k, W, Hh, true);
    if (CMP.on) drawCompare(cv.getContext('2d'), k * dpr, VIEW.cx - cw / 2 / k, VIEW.cy - chh / 2 / k, W, Hh, dpr);
    $('zoomCur').textContent = Math.round(k * 100) + '%';
  }
  function repaint() { if (!raf) raf = requestAnimationFrame(paint); }

  // ---------- before / after: the original left of a divider, the art right of it ----------
  // x is the divider's place across the preview (0..1); the original is drawn with the art's own zoom and pan
  var CMP = { on: false, x: 0.5, drag: false, img: null, of: null };
  function cmpImage() {
    if (CMP.of !== SRC) {
      var c = document.createElement('canvas'); c.width = SRC.img.width; c.height = SRC.img.height;
      c.getContext('2d').putImageData(SRC.img, 0, 0); CMP.img = c; CMP.of = SRC;
    }
    return CMP.img;
  }
  function drawCompare(ctx, k, ox, oy, W, Hh, dpr) {
    var sx = Math.round(CMP.x * W);
    ctx.save(); ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.beginPath(); ctx.rect(0, 0, sx, Hh); ctx.clip();
    ctx.fillStyle = '#000'; ctx.fillRect(0, 0, sx, Hh);
    ctx.imageSmoothingQuality = 'high';
    ctx.drawImage(cmpImage(), -ox * k, -oy * k, SRC.w * k, SRC.h * k);
    ctx.restore();
    ctx.save(); ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.shadowColor = '#8c3cdd'; ctx.shadowBlur = 10 * dpr; ctx.fillStyle = '#8c3cdd'; ctx.fillRect(sx - dpr, 0, 2 * dpr, Hh);
    var cy = Hh / 2, s = 8 * dpr;
    ctx.shadowColor = '#ff3355'; ctx.fillStyle = '#ff3355';
    ctx.beginPath(); ctx.moveTo(sx, cy - s); ctx.lineTo(sx + s, cy); ctx.lineTo(sx, cy + s); ctx.lineTo(sx - s, cy); ctx.closePath(); ctx.fill();
    ctx.shadowBlur = 0; ctx.font = 16 * dpr + 'px Term, monospace'; ctx.textBaseline = 'middle';
    var tag = function (text, right) {
      var w = ctx.measureText(text).width + 12 * dpr, h = 20 * dpr, x = right ? sx + 8 * dpr : sx - 8 * dpr - w, y = 10 * dpr;
      if (x < 4 * dpr || x + w > W - 4 * dpr) return;
      ctx.fillStyle = 'rgba(2,1,3,.78)'; ctx.fillRect(x, y, w, h);
      ctx.fillStyle = right ? '#ff3355' : '#d9cfc0'; ctx.fillText(text, x + 6 * dpr, y + h / 2 + dpr);
    };
    tag('BEFORE', false); tag('AFTER', true);
    ctx.restore();
  }
  function setCompare(on) {
    CMP.on = on; $('compare').classList.toggle('on', on);
    $('compare').title = (on ? 'Hide' : 'Show') + ' the original next to the art (C)';
    repaint();
  }
  function fitView() { if (!SRC) return; VIEW.z = 1; VIEW.cx = SRC.w / 2; VIEW.cy = SRC.h / 2; $('zoom').value = 'fit'; repaint(); }
  // zoom about a point of the preview (css px), keeping that point still
  function setZoom(z, px, py) {
    if (!SRC) return;
    var wrap = $('previewWrap'), hw = wrap.clientWidth / 2, hh = wrap.clientHeight / 2;
    if (px == null) { px = hw; py = hh; }
    z = Math.max(0.2, Math.min(80, z));
    var k0 = fitK() * VIEW.z, k1 = fitK() * z, tx = VIEW.cx + (px - hw) / k0, ty = VIEW.cy + (py - hh) / k0;
    VIEW.z = z; VIEW.cx = tx - (px - hw) / k1; VIEW.cy = ty - (py - hh) / k1;
    $('zoom').value = 'cur';
    repaint();
  }

  // the next useful action is the red one; saving needs something to save
  function toolbar() {
    var vid = !!(SRC && SRC.video), png = H.standalone ? $('apply').nextElementSibling : null;
    $('grab').classList.toggle('hot', !SRC);
    $('apply').disabled = !SRC; $('apply').classList.toggle('hot', !!SRC && !vid);
    if (png) { png.disabled = !SRC; png.classList.remove('hot'); }
  }
  function render() {
    toolbar();
    $('empty').classList.toggle('hidden', !!SRC);
    if (!SRC) { RESULT = null; repaint(); return; }
    var t0 = Date.now(), res;
    try { res = compute(); } catch (e) { status('Error: ' + e.message, 'err'); console.error(e); return; }
    if (!res) { status('Loading font…'); return; }
    RESULT = res;
    if (window.ADVIDEO) window.ADVIDEO.changed();
    $('copyTxt').disabled = !res.txt; $('copyTxt').title = res.txt ? '' : 'Only the ASCII engine makes text';
    var t1 = Date.now();
    bakeBloom();
    if (!SRC.viewed) { SRC.viewed = true; fitView(); }
    paint();
    $('stats').textContent = RESULT.cols + '×' + RESULT.rows + ' cells · ' + RESULT.count.toLocaleString('en') + ' objects · ' +
      Math.round(RESULT.points / 1000).toLocaleString('en') + 'k points · ' + RESULT.layers.length + ' colour' + (RESULT.layers.length === 1 ? '' : 's') +
      ' · ' + (t1 - t0) + '+' + (Date.now() - t1) + ' ms';
    var blank = S.engine === 'ascii' && glyphCache.glyphs && !glyphCache.glyphs.some(function (g) { return g.cmds.length; });
    status(blank ? 'This font has none of these characters. Pick another font.' :
      RESULT.points > 1500000 ? 'Heavy output: ' + (H.standalone ? 'the SVG will be big' : H.name + ' will slow down') + '. Try a bigger cell or Pixel glyphs.' : '', 'err');
  }

  (function previewInput() {
    var wrap = $('previewWrap'), drag = null;
    wrap.addEventListener('wheel', function (e) {
      if (!SRC) return;
      e.preventDefault();
      var r = wrap.getBoundingClientRect();
      setZoom(VIEW.z * Math.pow(1.0018, -e.deltaY * (e.deltaMode === 1 ? 33 : 1)), e.clientX - r.left, e.clientY - r.top);
    }, { passive: false });
    // near the before / after divider (css px)
    var onDivider = function (e) { if (!CMP.on || !SRC) return false; var r = wrap.getBoundingClientRect(); return Math.abs(e.clientX - r.left - CMP.x * r.width) < 10; };
    wrap.addEventListener('mousedown', function (e) {
      if (!SRC || e.button > 1) return;
      e.preventDefault();
      if (e.button === 0 && onDivider(e)) { CMP.drag = true; wrap.classList.add('splitting'); return; }
      drag = { x: e.clientX, y: e.clientY }; wrap.classList.add('panning');
    });
    wrap.addEventListener('mousemove', function (e) { if (!drag && !CMP.drag) wrap.classList.toggle('on-split', onDivider(e)); });
    window.addEventListener('mousemove', function (e) {
      if (CMP.drag) { var r = wrap.getBoundingClientRect(); CMP.x = Math.max(0, Math.min(1, (e.clientX - r.left) / r.width)); repaint(); return; }
      if (!drag) return;
      var k = fitK() * VIEW.z;
      VIEW.cx -= (e.clientX - drag.x) / k; VIEW.cy -= (e.clientY - drag.y) / k;
      drag = { x: e.clientX, y: e.clientY }; repaint();
    });
    window.addEventListener('mouseup', function () { drag = null; CMP.drag = false; wrap.classList.remove('panning', 'splitting'); });
    wrap.addEventListener('dblclick', function (e) { if (onDivider(e)) { CMP.x = 0.5; repaint(); } else fitView(); });
    $('compare').onclick = function () { setCompare(!CMP.on); };
    document.addEventListener('keydown', function (e) {
      if ((e.key !== 'c' && e.key !== 'C') || e.ctrlKey || e.metaKey || e.altKey) return;
      var t = (document.activeElement || {}).tagName;
      if (/^(INPUT|SELECT|TEXTAREA)$/.test(t) && document.activeElement.type !== 'range' && document.activeElement.type !== 'checkbox') return;
      if (!$('modal').classList.contains('hidden')) return;
      setCompare(!CMP.on);
    });
  })();

  // ---------- host actions ----------
  // pic: anything drawImage takes (ImageBitmap, Image); o: {w, h (pt), bounds, doc}
  function setSource(pic, pw, ph, o) {
    // huge art comes in at the 72 ppi floor; keep the working image at 1600 px max
    var k = Math.min(1, 1600 / Math.max(pw, ph)), cw = Math.max(1, Math.round(pw * k)), ch = Math.max(1, Math.round(ph * k));
    var c = document.createElement('canvas'); c.width = cw; c.height = ch;
    var cx = c.getContext('2d'); cx.imageSmoothingQuality = 'high'; cx.drawImage(pic, 0, 0, cw, ch);
    SRC = { img: cx.getImageData(0, 0, cw, ch), bounds: o.bounds || [0, 0, o.w, o.h], w: o.w, h: o.h, doc: o.doc };
    SRC.luma = meanLuma(SRC.img);
    $('srcinfo').textContent = o.doc + ' · ' + (o.px ? o.px + ' px' : Math.round(o.w) + ' × ' + Math.round(o.h) + ' pt · ' + cw + ' × ' + ch + ' px');
    status(''); render();
  }
  // a video frame, already at the working size; o.keep leaves the view where it is (the next frame of the same video)
  function setFrame(img, o) {
    var keep = o.keep && SRC && SRC.w === o.w && SRC.h === o.h;
    SRC = { img: img, bounds: [0, 0, o.w, o.h], w: o.w, h: o.h, doc: o.doc, viewed: keep, video: true };
    if (!keep) SRC.luma = meanLuma(img);
  }
  function grab() {
    if (H.standalone) return pickFile();
    status('Capturing selection…');
    H.grab().then(function (o) {
      return createImageBitmap(o.blob).then(function (bmp) { setSource(bmp, bmp.width, bmp.height, o); });
    }).catch(function (e) { status(e.message, 'err'); });
  }

  // ---------- images from files (standalone): picker, drag and drop, paste ----------
  // Raster sizes are taken 1 px = 1 pt; an SVG uses its own width and height (or viewBox).
  function svgSize(text) {
    var m = text.match(/<svg\b[^>]*>/i), tag = m ? m[0] : '', num = function (a) {
      var v = tag.match(new RegExp('\\s' + a + '\\s*=\\s*["\']\\s*([\\d.]+)\\s*(px|pt|mm|cm|in)?', 'i'));
      if (!v) return 0; var u = (v[2] || 'px').toLowerCase();
      return parseFloat(v[1]) * ({ px: 1, pt: 4 / 3, mm: 96 / 25.4, cm: 96 / 2.54, in: 96 })[u];
    };
    var w = num('width'), h = num('height'), vb = tag.match(/viewBox\s*=\s*["']\s*[-\d.]+[\s,]+[-\d.]+[\s,]+([\d.]+)[\s,]+([\d.]+)/i);
    if ((!w || !h) && vb) { var vw = +vb[1], vh = +vb[2]; if (w) h = w * vh / vw; else if (h) w = h * vw / vh; else { w = vw; h = vh; } }
    if (!w || !h) { w = 1024; h = 1024; }
    // small icons are drawn bigger so the grid has something to sample
    var up = Math.max(1, 1200 / Math.max(w, h));
    return { w: w, h: h, dw: Math.round(w * up), dh: Math.round(h * up) };
  }
  // The artwork size in pt: the longest side between 400 and 800, so the default cells give a readable,
  // light grid for an icon and for a 4K photo alike (PNG export is 300 dpi of this, up to 3333 px).
  function docSize(w, h) { var L = Math.max(w, h), k = Math.min(800, Math.max(400, L)) / L; return { w: Math.round(w * k * 100) / 100, h: Math.round(h * k * 100) / 100, px: Math.round(w) + ' × ' + Math.round(h) }; }
  function openFile(file) {
    if (!file) return;
    var name = file.name || 'pasted image', isSvg = /svg/i.test(file.type) || /\.svg$/i.test(name);
    if (window.ADVIDEO && window.ADVIDEO.busy()) return status('Rendering: cancel it first to open another file', 'err');
    if (window.ADVIDEO && window.ADVIDEO.isVideo(file)) return window.ADVIDEO.open(file);
    if (window.ADVIDEO) window.ADVIDEO.close();
    status('Opening ' + name + '…');
    var p = isSvg ? file.text().then(function (text) {
      var sz = svgSize(text), url = URL.createObjectURL(new Blob([text], { type: 'image/svg+xml' }));
      return new Promise(function (res, rej) {
        var im = new Image(); im.width = sz.dw; im.height = sz.dh;
        im.onload = function () { URL.revokeObjectURL(url); var d = docSize(sz.w, sz.h); setSource(im, sz.dw, sz.dh, { w: d.w, h: d.h, px: d.px, doc: name }); res(); };
        im.onerror = function () { URL.revokeObjectURL(url); rej(new Error('this SVG could not be drawn')); };
        im.src = url;
      });
    }) : createImageBitmap(file).then(function (bmp) { var d = docSize(bmp.width, bmp.height); setSource(bmp, bmp.width, bmp.height, { w: d.w, h: d.h, px: d.px, doc: name }); });
    p.catch(function (e) { status('Cannot open ' + name + ': ' + (e.message || 'unknown format'), 'err'); });
  }
  var picker = null;
  function pickFile() {
    if (!picker) {
      picker = document.createElement('input'); picker.type = 'file'; picker.accept = 'image/*,.svg,video/*,.mov,.mkv,.avi,.mxf,.m4v,.webm'; picker.style.display = 'none';
      picker.onchange = function () { openFile(picker.files[0]); picker.value = ''; };
      document.body.appendChild(picker);
    }
    picker.click();
  }

  function apply() {
    if (!RESULT || !SRC) return status('Grab a selection first', 'err');
    status('Summoning ' + RESULT.count.toLocaleString('en') + ' objects into ' + H.name + '…');
    var bloom = S.bloom && S.bloomIntensity > 0 ? { radius: S.bloomRadius, intensity: S.bloomIntensity, blend: S.bloomBlend } : null;
    if (bloom && S.bloomMode !== 'live' && BLOOM) bloom.png = BLOOM.canvas.toDataURL('image/png').split(',')[1];
    var text = live() ? liveRows() : null;
    if (live() && !text) return status('Live text: the font is still loading', 'err');
    setTimeout(function () {
      H.apply({
        // live text: the SVG carries only the anchor and background, the characters come as text
        svg: text ? E.toSVG({ W: RESULT.W, H: RESULT.H, layers: [] }, Object.assign({}, S, { aberration: 0 }), { anchors: H.anchors, background: true })
          : E.toSVG(RESULT, S, { anchors: H.anchors, background: H.anchors === 'rect' }),
        text: text,
        bg: S.bg === 'color' ? S.bgColor : null, W: RESULT.W, H: RESULT.H,
        src: SRC, layerName: $('layerName').value || 'ASCII Dungeon', hideSource: $('hideSource').checked, bloom: bloom
      }).then(function (o) { status('Done: layer "' + o.layer + '"', 'ok'); })
        .catch(function (e) { status(e.message, 'err'); });
    }, 30);
  }

  // One entry per row: baseline and left edge in pt from the art's top-left, colour runs, and tracking
  // runs (1/1000 em) that put every character on its cell, whatever the font's own widths.
  function liveRows() {
    var gl = glyphCache.glyphs, F = gl && gl.font;
    if (!F || !RESULT.cells) return null;
    var cw = RESULT.cw, adv = function (c) { return F.adv[c] != null ? F.adv[c] : cw; }, rows = [];
    RESULT.cells.forEach(function (row, r) {
      var a = 0, b = row.length - 1;
      while (a <= b && row[a][0] === ' ') a++;
      while (b >= a && row[b][0] === ' ') b--;
      if (a > b) return;
      var runs = [], track = [], col = null;
      for (var i = a; i <= b; i++) {
        var c = row[i][0], k = row[i][1] || col || S.fg;
        if (!runs.length || k !== col) { runs.push([c, k]); col = k; } else runs[runs.length - 1][0] += c;
        if (i < b) {
          var t = Math.round(((cw - adv(c)) / 2 + (cw - adv(row[i + 1][0])) / 2) / F.size * 1000);
          var last = track[track.length - 1];
          if (last && last[2] === t) last[1]++; else track.push([i - a, 1, t]);
        }
      }
      rows.push({ x: RESULT.ox + a * cw + (cw - adv(row[a][0])) / 2, y: RESULT.oy + (r + 0.5) * RESULT.ch + F.base, runs: runs, track: track });
    });
    return { font: F.ps, size: F.size, rows: rows };
  }

  // photo.jpg -> photo-ascii.svg; host documents keep the old default name
  function saveName(ext) {
    var base = H.standalone && SRC && SRC.doc && SRC.doc !== 'pasted image' ? SRC.doc.replace(/\.[^.]+$/, '') + '-' + S.engine : 'ascii-dungeon';
    return base.replace(/[\\/:*?"<>|]/g, '_') + '.' + ext;
  }
  function exportSvg() {
    if (!RESULT) return status('Grab a selection first', 'err');
    var glow = S.bloom && S.bloomIntensity > 0 && BLOOM ? { png: BLOOM.canvas.toDataURL('image/png').split(',')[1], blend: S.bloomBlend } : null;
    H.saveFile('Export SVG', saveName('svg'), 'svg', E.toSVG(RESULT, S, { anchors: 'none', background: true, bloom: glow }))
      .then(function (f) { if (f) status('Saved: ' + f, 'ok'); }).catch(function (e) { status(e.message, 'err'); });
  }
  function exportPng() {
    if (!RESULT) return status('Grab a selection first', 'err');
    var k = 300 / 72, w = Math.round(SRC.w * k), h = Math.round(SRC.h * k), lim = 12000;
    if (Math.max(w, h) > lim) { k *= lim / Math.max(w, h); w = Math.round(SRC.w * k); h = Math.round(SRC.h * k); }
    var c = document.createElement('canvas'); c.width = w; c.height = h;
    drawScene(c.getContext('2d'), k, 0, 0, w, h, false);
    var bin = atob(c.toDataURL('image/png').split(',')[1]), bytes = new Uint8Array(bin.length);
    for (var i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
    H.saveFile('Export PNG (300 dpi)', saveName('png'), 'png', bytes)
      .then(function (f) { if (f) status('PNG saved: ' + f + ' (' + w + '×' + h + ')', 'ok'); }).catch(function (e) { status(e.message, 'err'); });
  }
  // The host copies when it can (Illustrator: through Windows, the panel's own clipboard is unreliable);
  // otherwise the page's clipboard API, then the old execCommand. Only a confirmed copy says "copied".
  function copyTxt() {
    if (!RESULT || !RESULT.txt) return status('TXT is only available in ASCII mode', 'err');
    var text = RESULT.txt.replace(/\r?\n/g, '\r\n'), rows = RESULT.rows;
    (H.copyText ? H.copyText(text) : copyInPage(text)).then(function () {
      status('Character grid copied (' + rows + ' lines). Paste it with a monospace font.', 'ok');
    }, function (e) { status('Copy failed: ' + ((e && e.message) || 'the clipboard is not available'), 'err'); });
  }
  function copyInPage(text) {
    var exec = function () {
      var ta = document.createElement('textarea'); ta.value = text; ta.style.position = 'fixed'; ta.style.opacity = '0';
      document.body.appendChild(ta); ta.focus(); ta.select();
      var ok = false; try { ok = document.execCommand('copy'); } catch (e) {}
      ta.remove();
      return ok ? Promise.resolve() : Promise.reject(new Error('the clipboard refused the text'));
    };
    if (navigator.clipboard && navigator.clipboard.writeText) return navigator.clipboard.writeText(text).catch(exec);
    return exec();
  }

  // ---------- presets ----------
  function presets() { return load('asciiDungeon.presets', {}); }
  function fillPresets(selected) {
    var mine = presets(), sel = $('presetList'), B = window.ASP || {};
    sel.innerHTML = '<option value="">— choose a spell —</option>';
    var g1 = document.createElement('optgroup'); g1.label = 'Built-in';
    Object.keys(B).forEach(function (n) { var o = document.createElement('option'); o.value = 'b:' + n; o.textContent = '⸸ ' + n; g1.appendChild(o); });
    sel.appendChild(g1);
    var names = Object.keys(mine).sort();
    if (names.length) {
      var g2 = document.createElement('optgroup'); g2.label = 'Mine';
      names.forEach(function (n) { var o = document.createElement('option'); o.value = 'u:' + n; o.textContent = n; g2.appendChild(o); });
      sel.appendChild(g2);
    }
    sel.value = selected || '';
  }
  function applyPreset(v) {
    var p = v.slice(0, 2) === 'b:' ? (window.ASP || {})[v.slice(2)] : presets()[v.slice(2)];
    if (!p) return;
    var keep = { zoom: S.zoom, bloomMode: S.bloomMode };
    S = Object.assign(clone(DEFAULTS), clone(p), keep);
    S.font = resolveFont(S.font);
    fillFontSelect(); syncUI(); render();
  }
  $('presetList').onchange = function () { if (this.value) applyPreset(this.value); };
  $('presetSave').onclick = function () { $('presetNameRow').classList.remove('hidden'); $('presetName').focus(); };
  $('presetOk').onclick = function () {
    var n = $('presetName').value.trim(); if (!n) return;
    var p = presets(), c = clone(S); delete c.zoom; p[n] = c; save('asciiDungeon.presets', p); fillPresets('u:' + n);
    $('presetNameRow').classList.add('hidden'); $('presetName').value = ''; status('Preset saved', 'ok');
  };
  $('presetDelete').onclick = function () {
    var v = $('presetList').value; if (v.slice(0, 2) !== 'u:') return status('Built-in presets cannot be deleted', 'err');
    var p = presets(); delete p[v.slice(2)]; save('asciiDungeon.presets', p); fillPresets();
  };
  // average brightness of the visible pixels, 0..1 (Randomize reads it to put ink on the subject)
  function meanLuma(img) {
    var d = img.data, sum = 0, n = 0;
    for (var i = 0; i < d.length; i += 64) { var a = d[i + 3] / 255; if (a < 0.1) continue; sum += (0.2126 * d[i] + 0.7152 * d[i + 1] + 0.0722 * d[i + 2]) / 255 * a; n += a; }
    return n ? sum / n : 0.5;
  }
  var lum = function (h) { var c = E.hexToRgb(h); return (0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]) / 255; };
  var ROLL_FONTS = ['bundled:UnifrakturMaguntia.ttf', 'bundled:PressStart2P-Regular.ttf', 'bundled:Silkscreen-Regular.ttf', 'bundled:VT323-Regular.ttf', 'file:consola.ttf'];
  // Roll everything: engine, look, sizes, FX. Bloom and Live text stay as they are (heavy and opt-in).
  // The ranges are tuned for results that still read as the picture: the grid is sized from the
  // selection (a column count, not a fixed pt size), ink always contrasts with the background,
  // and at most one strong FX is used, scaled to the cell.
  function roll() {
    var R = Math.random, pick = function (a) { return a[Math.floor(R() * a.length)]; }, chance = function (p) { return R() < p; };
    var rnd = function (a, b, st) { var v = a + R() * (b - a); return st ? Math.round(v / st) * st : v; };
    var clamp = function (v, a, b) { return Math.max(a, Math.min(b, v)); };
    var pal = PALS.map(function (p) { return p[0]; }).filter(function (p) { return p !== 'custom' && p !== 'mono'; });
    var calm = ['none', 'bayer4', 'bayer8', 'halftone', 'blue', 'floyd', 'atkinson'];
    var W = SRC ? SRC.w : 300;
    var keep = { zoom: S.zoom, bloom: S.bloom, bloomRadius: S.bloomRadius, bloomIntensity: S.bloomIntensity, bloomBlend: S.bloomBlend, bloomMode: S.bloomMode, liveText: S.liveText };
    var s = Object.assign(clone(DEFAULTS), keep);
    s.seed = Math.floor(rnd(1, 99));
    s.engine = pick(['ascii', 'ascii', 'ascii', 'ascii', 'pixel', 'pixel', 'dither', 'dither', 'shapes', 'shapes']);
    // ink goes on the subject: on a mostly dark picture the bright parts are the subject (invert), on a light one the dark parts
    var dark = SRC && SRC.luma != null ? SRC.luma < 0.5 : chance(0.5);
    s.invert = chance(0.85) ? dark : !dark;
    // ground: dark, paper, or none (the artboard, usually white); the ink is chosen to stand out from it
    var look = pick(['dark', 'dark', 'paper', 'paper', 'colour']);
    s.bg = look === 'dark' ? 'color' : chance(0.5) ? 'color' : 'none';
    s.bgColor = look === 'dark' ? pick(['#07050b', '#000000', '#0d0221', '#020a04', '#0a0500', '#110c17']) : pick(['#ffffff', '#f2efe6', '#ece2cb', '#e8e4f0']);
    var ground = s.bg === 'color' ? lum(s.bgColor) : 1, onDark = ground < 0.5;
    s.fg = onDark ? pick(['#ff2a45', '#39ff6a', '#ffb000', '#2fbfc5', '#d9d0ff', '#ffffff', '#ff77a8', '#b14dff'])
      : pick(['#111111', '#b8142f', '#1d2b53', '#2b1d0e', '#0d0221', '#3a0ca3']);
    s.colorMode = look === 'colour' ? 'original' : pick(['single', 'single', 'palette']);
    // a palette keeps only the colours that read on the ground; if fewer than two do, take another
    for (var tp = 0; tp < 12; tp++) {
      var pn = pick(pal), cols = E.PALETTES[pn].filter(function (c) { return Math.abs(lum(c) - ground) > 0.22; });
      if (cols.length < 2) continue;
      // dither and pixel art need the whole palette (its ground-like colour is the empty tone)
      if (s.engine === 'dither' || s.engine === 'pixel') s.palette = pn;
      else { s.palette = 'custom'; s.customPalette = cols.join(' '); }
      break;
    }
    s.contrast = rnd(1, 1.45, 0.05); s.gamma = rnd(0.85, 1.2, 0.05); s.brightness = rnd(-0.05, 0.05, 0.01); s.emptyBelow = rnd(0.03, 0.12, 0.01);
    var cellPt; // the size the FX are scaled to
    if (s.engine === 'ascii') {
      s.charset = pick(['fraktur', 'fraktur', 'caps', 'standard', 'standard', 'dense', 'blocks', 'binary', 'hex', 'symbols', 'slashes']);
      s.font = resolveFont(s.charset === 'fraktur' || s.charset === 'caps' ? pick([ROLL_FONTS[0], ROLL_FONTS[0], ROLL_FONTS[1], ROLL_FONTS[2]])
        : pick([ROLL_FONTS[3], ROLL_FONTS[2], ROLL_FONTS[4]]));
      if (fontById(s.font) && !fontFits(fontById(s.font), s.charset)) s.font = bestFont(s.charset);
      s.fit = chance(0.75) ? 'fill' : 'grid'; s.detail = chance(0.75) ? 'simple' : 'pixel'; s.pixelRes = Math.round(rnd(5, 8));
      s.aspect = rnd(0.6, 0.9, 0.05);
      s.cell = clamp(Math.round(W / rnd(55, 110) / s.aspect * 4) / 4, 1, 40);
      s.depth = rnd(0.9, 1.3, 0.05); s.glyphScale = rnd(0.9, 1.05, 0.01);
      s.dither = pick(calm); s.ditherStrength = rnd(0.5, 1, 0.05);
      s.jitter = chance(0.15) ? rnd(0.03, 0.1, 0.01) : 0; s.glitch = chance(0.15) ? rnd(0.1, 0.3, 0.05) : 0;
      cellPt = s.cell * s.aspect;
    } else if (s.engine === 'dither') {
      s.pixel = clamp(Math.round(W / rnd(90, 200) * 4) / 4, 0.25, 30); s.algo = pick(DITHERS.slice(1))[0];
      s.chroma = chance(0.6) ? 'luma' : 'nearest'; s.strength = rnd(0.7, 1.1, 0.05); s.threshold = rnd(-0.08, 0.08, 0.01);
      s.dropColor = s.bg === 'none' ? 'lightest' : 'none';
      cellPt = s.pixel * 3;
    } else if (s.engine === 'pixel') {
      s.pxSize = clamp(Math.round(W / rnd(32, 80) * 2) / 2, 2, 40); s.pxPalette = chance(0.6) ? 'auto' : s.palette; s.colors = Math.round(rnd(5, 14));
      s.pxAlgo = chance(0.65) ? 'none' : pick(['bayer2', 'bayer4', 'floyd', 'atkinson']); s.strength = rnd(0.5, 0.9, 0.05);
      s.cleanup = Math.round(rnd(1, 2)); s.outline = chance(0.3) ? 'dark' : 'none'; s.dropColor = s.bg === 'none' && chance(0.5) ? 'lightest' : 'none';
      cellPt = s.pxSize;
    } else {
      s.shape = pick(['dot', 'dot', 'square', 'diamond', 'cross', 'ring', 'lineH', 'lineV', 'lineD', 'braille']);
      s.cell = clamp(Math.round(W / rnd(45, 100) * 4) / 4, 1, 40);
      s.minSize = rnd(0, 0.2, 0.05); s.maxSize = rnd(0.85, 1.2, 0.05); s.stroke = rnd(0.15, 0.3, 0.01);
      s.levels = chance(0.4) ? Math.round(rnd(3, 6)) : 0; s.dither = pick(calm.slice(1)); s.ditherStrength = rnd(0.6, 1, 0.05);
      if (s.colorMode === 'original' && chance(0.5)) s.colorMode = 'palette';
      cellPt = s.cell;
    }
    // FX: grain sometimes, plus at most one strong effect, sized in cells
    s.grain = chance(0.25) ? rnd(0.04, 0.18, 0.01) : 0;
    var fx = pick(['none', 'none', 'none', 'none', 'noise', 'wave', 'glitch', 'aberration']);
    if (fx === 'noise' || fx === 'wave' || fx === 'glitch') {
      s.dispType = fx; s.dispAmount = clamp(Math.round(cellPt * rnd(1, 2.5) * 2) / 2, 0.5, 80); s.dispScale = clamp(Math.round(cellPt * rnd(10, 30)), 4, 300);
    }
    if (fx === 'aberration') { s.aberration = clamp(Math.round(cellPt * rnd(0.3, 0.7) * 4) / 4, 0.25, 4); s.aberrationOpacity = rnd(0.6, 0.85, 0.05); }
    s.aberrationBlend = look === 'dark' ? 'screen' : 'multiply';
    return s;
  }
  // Too few objects reads as noise, too many is mush and slow: roll again a few times
  function randomize() {
    rollDice(function () {
      var prev = S, best = null;
      for (var t = 0; t < 5; t++) {
        S = roll();
        var r = null; try { r = SRC ? compute() : null; } catch (e) { r = null; }
        if (!r) { best = S; break; } // nothing to measure yet (no selection or font still loading)
        var cells = r.cols * r.rows, k = r.count / Math.max(1, cells);
        // dither and pixel merge runs into one object, so only ASCII and shapes have a per-cell fill to check
        var perCell = S.engine === 'ascii' || S.engine === 'shapes';
        if (r.points < 1500000 && r.count > 200 && (!perCell || (k > 0.12 && k < 0.92))) { best = S; break; }
        if (!best) best = S;
      }
      S = best || prev;
      fillFontSelect(); $('presetList').value = '';
      syncUI(); render();
      setTimeout(function () { status('Rolled: ' + S.engine + ' · seed ' + S.seed, 'ok'); }, 300);
    });
  }
  $('randomize').onclick = randomize;
  $('reset').onclick = function () { var z = S.zoom; S = clone(DEFAULTS); S.zoom = z; S.font = resolveFont(S.font); fillFontSelect(); syncUI(); render(); };

  $('grab').onclick = grab;
  $('apply').onclick = apply;
  $('exportSvg').onclick = exportSvg;
  $('copyTxt').onclick = copyTxt;
  $('exportPng').onclick = exportPng;
  $('zoom').onchange = function () { var v = $('zoom').value; if (v === 'fit') fitView(); else if (v !== 'cur' && SRC) setZoom(parseFloat(v) / fitK()); };
  window.addEventListener('resize', repaint);
  new ResizeObserver(repaint).observe($('previewWrap'));

  // Alt + drag on any slider: ten times finer. The value still snaps to the slider's step.
  document.addEventListener('pointerdown', function (e) {
    var el = e.target;
    if (!e.altKey || e.button !== 0 || !el || el.type !== 'range' || el.disabled) return;
    e.preventDefault(); e.stopPropagation(); el.focus();
    var min = parseFloat(el.min), max = parseFloat(el.max), st = parseFloat(el.step) || 1;
    var x0 = e.clientX, v0 = parseFloat(el.value), per = (max - min) / Math.max(40, el.clientWidth) / 10;
    el.classList.add('fine');
    var move = function (ev) {
      var v = min + Math.round((v0 + (ev.clientX - x0) * per - min) / st) * st;
      v = Math.min(max, Math.max(min, +v.toFixed(6)));
      if (v !== parseFloat(el.value)) { el.value = v; el.dispatchEvent(new Event('input', { bubbles: true })); }
    };
    var up = function () { window.removeEventListener('pointermove', move); window.removeEventListener('pointerup', up); el.classList.remove('fine'); };
    window.addEventListener('pointermove', move); window.addEventListener('pointerup', up);
  }, true);

  // the pixel fonts are drawn 8 px to the em: keep them on whole device pixels at any Windows scaling
  function pixelGrid() {
    var d = window.devicePixelRatio || 1, p = 8 * Math.max(1, Math.round(d)) / d;
    document.documentElement.style.setProperty('--p8', p + 'px'); document.documentElement.style.setProperty('--p16', 2 * p + 'px');
  }
  pixelGrid();
  window.addEventListener('resize', pixelGrid);

  // Mouse wheel steps through a focused dropdown or slider while the pointer is over it
  document.addEventListener('wheel', function (e) {
    var el = document.activeElement;
    if (!el || (e.target !== el && !el.contains(e.target))) return;
    var dir = e.deltaY > 0 ? 1 : -1;
    if (el.tagName === 'SELECT') {
      e.preventDefault();
      var i = el.selectedIndex;
      do { i += dir; } while (i >= 0 && i < el.options.length && (el.options[i].disabled || el.options[i].value === ''));
      if (i < 0 || i >= el.options.length || i === el.selectedIndex) return;
      el.selectedIndex = i;
      el.dispatchEvent(new Event('change', { bubbles: true }));
    } else if (el.type === 'range') {
      e.preventDefault();
      var st = parseFloat(el.step) || 1, v = Math.min(parseFloat(el.max), Math.max(parseFloat(el.min), parseFloat(el.value) - dir * st));
      el.value = v;
      el.dispatchEvent(new Event('input', { bubbles: true }));
    }
  }, { passive: false });

  // pixel sprites for the chrome
  var SPRITES = {
    skull: ['..XXXXXXXX..', '.XXXXXXXXXX.', 'XXXXXXXXXXXX', 'XXXXXXXXXXXX', 'XX...XX...XX', 'XX...XX...XX', 'XXXXX..XXXXX',
      '.XXXXXXXXXX.', '..XXX..XXX..', '..X.X.X.X.X.', '..XXXXXXXX..', '...X.X.X.X..'],
    torch: ['...O....', '..OYO...', '..OYYO..', '.OYWYO..', '..OYYO..', '...OO...', '..XXXX..', '...XX...', '...XX...', '...XX...', '...XX...', '..XXXX..']
  };
  var SPRITE_COLORS = { X: 'var(--bone)', O: '#ff5a1f', Y: '#ffb52e', W: '#fff3c4' };
  function sprite(name, px) {
    var rows = SPRITES[name], h = rows.length, w = rows[0].length, rects = '';
    rows.forEach(function (r, y) { for (var x = 0; x < w; x++) { var c = r[x]; if (c !== '.') rects += '<rect x="' + x + '" y="' + y + '" width="1" height="1" fill="' + SPRITE_COLORS[c] + '"/>'; } });
    return '<svg class="sprite ' + name + '" viewBox="0 0 ' + w + ' ' + h + '" width="' + w * px + '" height="' + h * px + '" shape-rendering="crispEdges">' + rects + '</svg>';
  }
  document.querySelectorAll('[data-sprite]').forEach(function (el) { el.innerHTML = sprite(el.dataset.sprite, parseFloat(el.dataset.px) || 3); });
  var STILL = window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches;

  // Torches: the flame is redrawn from a few hand-made frames at 7 fps (stepped, like posterize time)
  var FLAMES = [
    ['...O....', '..OYO...', '..OYYO..', '.OYWYO..', '..OYYO..', '...OO...'],
    ['....O...', '...OYO..', '..OYYO..', '.OYWYO..', '.OYYYO..', '..OOO...'],
    ['..O.....', '..OO....', '.OYYO...', '.OYWYO..', '..OYWO..', '...OO...'],
    ['........', '...O.O..', '..OYYO..', '..OYWYO.', '..OYYO..', '...OO...'],
    ['....O...', '...OO...', '..OYYO..', '.OYWWYO.', '..OYYO..', '...OO...']];
  var STICK = SPRITES.torch.slice(6);
  if (!STILL) document.querySelectorAll('.torch').forEach(function (el, n) {
    var px = parseFloat(el.dataset.px) || 3, f = n;
    setInterval(function () {
      var nx; do { nx = Math.floor(Math.random() * FLAMES.length); } while (nx === f);
      f = nx; SPRITES.torch = FLAMES[f].concat(STICK);
      el.innerHTML = sprite('torch', px);
      el.classList.toggle('dim', f === 3);
    }, 140 + n * 9);
  });

  // ---------- d20 ----------
  // A real icosahedron, flat-shaded in 4 tones and rasterized to a 19 px canvas on every frame.
  var D20 = (function () {
    var p = (1 + Math.sqrt(5)) / 2, V = [], F = [];
    [-1, 1].forEach(function (a) { [-1, 1].forEach(function (b) { V.push([0, a, b * p], [a, b * p, 0], [b * p, 0, a]); }); });
    var d = function (i, j) { var x = V[i][0] - V[j][0], y = V[i][1] - V[j][1], z = V[i][2] - V[j][2]; return Math.abs(x * x + y * y + z * z - 4) < 1e-6; };
    for (var i = 0; i < 12; i++) for (var j = i + 1; j < 12; j++) for (var k = j + 1; k < 12; k++) if (d(i, j) && d(j, k) && d(i, k)) F.push([i, j, k]);
    return { V: V, F: F };
  })();
  // face tones dark to light; an inner edge takes the tone two steps darker than its face
  var TONES = ['#3a040e', '#6a0a1c', '#a3122d', '#d81d3f', '#ff6680'], LIGHT = norm([-0.45, 0.7, 1]);
  function norm(v) { var l = Math.hypot(v[0], v[1], v[2]); return [v[0] / l, v[1] / l, v[2] / l]; }
  function mul(A, B) { var C = []; for (var i = 0; i < 3; i++) { C.push([]); for (var j = 0; j < 3; j++) C[i].push(A[i][0] * B[0][j] + A[i][1] * B[1][j] + A[i][2] * B[2][j]); } return C; }
  function ap(M, v) { return [M[0][0] * v[0] + M[0][1] * v[1] + M[0][2] * v[2], M[1][0] * v[0] + M[1][1] * v[1] + M[1][2] * v[2], M[2][0] * v[0] + M[2][1] * v[1] + M[2][2] * v[2]]; }
  function rot(ax, a) {
    var c = Math.cos(a), s = Math.sin(a);
    return ax === 0 ? [[1, 0, 0], [0, c, -s], [0, s, c]] : ax === 1 ? [[c, 0, s], [0, 1, 0], [-s, 0, c]] : [[c, -s, 0], [s, c, 0], [0, 0, 1]];
  }
  // rotation that turns face f towards the viewer, plus a twist so the landing is not always the same
  function restOn(f, twist) {
    var c = [0, 0, 0]; D20.F[f].forEach(function (i) { for (var k = 0; k < 3; k++) c[k] += D20.V[i][k] / 3; });
    var n = norm(c), ax = norm([n[1], -n[0], 0.0000001]), a = Math.acos(Math.max(-1, Math.min(1, n[2])));
    var x = ax[0], y = ax[1], z = ax[2], C = Math.cos(a), S2 = Math.sin(a), t = 1 - C;
    var M = [[t * x * x + C, t * x * y - S2 * z, t * x * z + S2 * y], [t * x * y + S2 * z, t * y * y + C, t * y * z - S2 * x], [t * x * z - S2 * y, t * y * z + S2 * x, t * z * z + C]];
    return mul(rot(2, twist), M);
  }
  function drawDice(M) {
    var cv = $('dice'); if (!cv) return;
    var N = cv.width, ctx = cv.getContext('2d'), img = ctx.createImageData(N, N), sc = (N / 2 - 1.2) / 1.902, cx = N / 2, id = new Int8Array(N * N).fill(-1), col = [];
    var P = D20.V.map(function (v) { var r = ap(M, v); return [cx + r[0] * sc, cx - r[1] * sc]; });
    D20.F.forEach(function (f, fi) {
      var a = ap(M, D20.V[f[0]]), b = ap(M, D20.V[f[1]]), c = ap(M, D20.V[f[2]]);
      var n = norm([(b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]), (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]), (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])]);
      var m = [(a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3];
      if (n[0] * m[0] + n[1] * m[1] + n[2] * m[2] < 0) n = [-n[0], -n[1], -n[2]];
      if (n[2] <= 0) return;
      var l = Math.max(0, n[0] * LIGHT[0] + n[1] * LIGHT[1] + n[2] * LIGHT[2]);
      col[fi] = Math.min(TONES.length - 1, Math.floor(l * l * TONES.length * 1.05));
      var A = P[f[0]], B = P[f[1]], C3 = P[f[2]];
      for (var y = 0; y < N; y++) for (var x = 0; x < N; x++) {
        var px = x + 0.5, py = y + 0.5;
        var w0 = (B[0] - A[0]) * (py - A[1]) - (B[1] - A[1]) * (px - A[0]), w1 = (C3[0] - B[0]) * (py - B[1]) - (C3[1] - B[1]) * (px - B[0]), w2 = (A[0] - C3[0]) * (py - C3[1]) - (A[1] - C3[1]) * (px - C3[0]);
        if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) id[y * N + x] = fi;
      }
    });
    var inside = function (x, y) { return x >= 0 && y >= 0 && x < N && y < N && id[y * N + x] >= 0; };
    // drop the one-pixel spikes at the vertices
    for (var pass = 0; pass < 2; pass++) for (var q = 0; q < N * N; q++) {
      if (id[q] < 0) continue;
      var qx = q % N, qy = (q / N) | 0;
      if (inside(qx - 1, qy) + inside(qx + 1, qy) + inside(qx, qy - 1) + inside(qx, qy + 1) < 2) id[q] = -1;
    }
    for (var i = 0; i < N * N; i++) {
      if (id[i] < 0) continue;
      var x2 = i % N, y2 = (i / N) | 0, edge = !inside(x2 - 1, y2) || !inside(x2 + 1, y2) || !inside(x2, y2 - 1) || !inside(x2, y2 + 1);
      // inner edge: the face changes to the right or below
      var seam = !edge && ((id[i + 1] !== id[i]) || (id[i + N] !== id[i]));
      var h = edge ? '#16020a' : TONES[Math.max(0, col[id[i]] - (seam ? 2 : 0))], o = i * 4;
      img.data[o] = parseInt(h.substr(1, 2), 16); img.data[o + 1] = parseInt(h.substr(3, 2), 16); img.data[o + 2] = parseInt(h.substr(5, 2), 16); img.data[o + 3] = 255;
    }
    ctx.putImageData(img, 0, 0);
  }
  var DICE = restOn(0, 0.3);
  drawDice(DICE);
  // roll: tumble and hop on 12 fps steps, land on a random face, then run done()
  function rollDice(done) {
    var btn = $('randomize'), cv = $('dice');
    if (STILL || !cv) { done(); return; }
    var HOP = [0, -5, -9, -11, -11, -9, -5, 0, -3, 0], f = 0, R = Math.random;
    btn.classList.add('rolling');
    var t = setInterval(function () {
      f++;
      if (f < HOP.length - 1) DICE = mul(mul(rot(0, 0.7 + R()), rot(1, 0.7 + R())), DICE);
      else DICE = restOn(Math.floor(R() * 20), R() * Math.PI * 2);
      drawDice(DICE);
      cv.style.transform = 'translateY(' + HOP[Math.min(f, HOP.length - 1)] + 'px)';
      if (f === HOP.length - 2) done(); // settings land with the dice
      if (f >= HOP.length - 1) { clearInterval(t); btn.classList.remove('rolling'); }
    }, 83);
  }

  var em = document.querySelector('#empty small');
  if (H.standalone) {
    // no host app: open an image, save the result
    $('grab').textContent = 'Open image';
    $('apply').textContent = 'Save SVG'; $('apply').onclick = exportSvg;
    var png = document.createElement('button'); png.className = 'pill hot'; png.textContent = 'Save PNG'; png.onclick = exportPng;
    $('apply').after(png);
    $('srcinfo').textContent = 'Open an image or a video, drop one on the preview or paste an image';
    if (em) em.textContent = 'drop an image or a video here · or click to open';
    $('empty').classList.add('drop');
    ['layerName', 'hideSource'].forEach(function (id) { var r = $(id).closest('.row'); if (r) r.classList.add('hidden'); });
    ['exportSvg', 'exportPng'].forEach(function (id) { $(id).classList.add('hidden'); });
    var wrap = $('previewWrap'), depth = 0;
    wrap.addEventListener('click', function () { if (!SRC) pickFile(); });
    wrap.addEventListener('dragenter', function (e) { e.preventDefault(); depth++; wrap.classList.add('dragover'); });
    wrap.addEventListener('dragover', function (e) { e.preventDefault(); e.dataTransfer.dropEffect = 'copy'; });
    wrap.addEventListener('dragleave', function () { if (--depth <= 0) { depth = 0; wrap.classList.remove('dragover'); } });
    wrap.addEventListener('drop', function (e) {
      e.preventDefault(); depth = 0; wrap.classList.remove('dragover');
      var f = Array.prototype.filter.call(e.dataTransfer.files || [], function (x) { return /^image\//.test(x.type) || /\.svg$/i.test(x.name) || (window.ADVIDEO && window.ADVIDEO.isVideo(x)); })[0];
      if (f) openFile(f); else status('Drop an image (PNG, JPG, WebP, GIF, BMP, SVG) or a video (MP4, MOV, MKV, WebM, AVI)', 'err');
    });
    // a file dropped anywhere else must not navigate the window away
    window.addEventListener('dragover', function (e) { e.preventDefault(); });
    window.addEventListener('drop', function (e) { e.preventDefault(); });
    document.addEventListener('paste', function (e) {
      if (/^(INPUT|TEXTAREA)$/.test((document.activeElement || {}).tagName || '') && document.activeElement.type !== 'range' && document.activeElement.type !== 'checkbox') return;
      var it = Array.prototype.filter.call((e.clipboardData || {}).items || [], function (x) { return x.kind === 'file' && /^image\//.test(x.type); })[0];
      if (it) { e.preventDefault(); openFile(it.getAsFile()); }
    });
  } else {
    $('apply').textContent = 'Apply to ' + H.name;
    $('srcinfo').textContent = 'Select art or an image in ' + H.name + ', then press Grab';
    if (em) em.textContent = 'select art in ' + H.name + ' · press grab';
  }

  // for js/video.js (standalone): frames in, finished frames out
  window.ADCORE = {
    settings: function () { return S; },
    source: function () { return SRC; },
    setFrame: setFrame,
    render: render,
    // one frame for export: the art and its glow, no preview paint; false while a font is loading
    build: function () { var r = compute(); if (!r) return false; RESULT = r; bakeBloom(); return true; },
    // for the frame workers: the prepared glyphs (null while the font loads; empty for other engines)
    glyphs: function () { return S.engine === 'ascii' ? prepareGlyphs() : []; },
    // a result computed by a worker becomes the current art (and its glow)
    useResult: function (r) { RESULT = r; bakeBloom(); },
    drawScene: drawScene,
    repaint: function () { $('empty').classList.toggle('hidden', !!SRC); repaint(); },
    toolbar: function () { toolbar(); },
    status: status,
    defaults: function () { return DEFAULTS; },
    docSize: docSize,
    saveName: saveName,
    pickFile: pickFile
  };

  buildUI();
  toolbar();
  scanFonts();
  fillPresets();
  syncUI();
})();
