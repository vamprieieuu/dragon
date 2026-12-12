// ASCII Dungeon engine: image -> cell grid -> vector paths (one path string per colour).
// Pure functions, no DOM; runs in the CEP panel and in node for tests.
(function (root) {
  'use strict';

  // ---------- palettes & charsets ----------
  var PALETTES = {
    mono: ['#000000', '#ffffff'],
    grey4: ['#000000', '#555555', '#aaaaaa', '#ffffff'],
    grey8: ['#000000', '#242424', '#494949', '#6d6d6d', '#929292', '#b6b6b6', '#dbdbdb', '#ffffff'],
    gameboy: ['#0f380f', '#306230', '#8bac0f', '#9bbc0f'],
    cga0: ['#000000', '#00aa00', '#aa0000', '#aa5500'],
    cga1: ['#000000', '#00aaaa', '#aa00aa', '#aaaaaa'],
    pico8: ['#000000', '#1d2b53', '#7e2553', '#008751', '#ab5236', '#5f574f', '#c2c3c7', '#fff1e8', '#ff004d', '#ffa300', '#ffec27', '#00e436', '#29adff', '#83769c', '#ff77a8', '#ffccaa'],
    rgb3: ['#000000', '#ff0000', '#00ff00', '#0000ff', '#ffff00', '#00ffff', '#ff00ff', '#ffffff'],
    sepia: ['#2b1d0e', '#6b4f2a', '#b08d57', '#e8d5b0'],
    riso: ['#1a1a1a', '#0078bf', '#ff48b0', '#ffe800', '#f2efe6'],
    cyber: ['#0d0221', '#261447', '#ff3864', '#2de2e6', '#f6019d', '#ffffff'],
    monitorGlow: ['#222323', '#f0f6f0'],
    gameBoyDMG: ['#0f380f', '#306230', '#8bac0f', '#9bbc0f'],
    oil6: ['#fbf5ef', '#f2d3ab', '#c69fa5', '#8b6d9c', '#494d7e', '#272744'],
    retrotronic: ['#392b35', '#7a9c96', '#486b7f', '#d1bfb0', '#bb474f'],
    gothicBit: ['#0e0e12', '#1a1a24', '#333346', '#535373', '#8080a4', '#a6a6bf', '#c1c1d2', '#e6e6ec'],
    curiosities: ['#46425e', '#15788c', '#00b9be', '#ffeecc', '#ffb0a3', '#ff6973'],
    cgaPalette1: ['#000000', '#aa00aa', '#00aaaa', '#aaaaaa'],
    cgaPalette1Bright: ['#000000', '#ff55ff', '#55ffff', '#ffffff'],
    cgaPalette0Bright: ['#000000', '#ff5555', '#55ff55', '#ffff55']
  };

  var CHARSETS = {
    standard: ' .:-=+*#%@',
    dense: " .'`^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$",
    blocks: ' ░▒▓█',
    fraktur: 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz',
    caps: 'ABCDEFGHIJKLMNOPQRSTUVWXYZ',
    binary: ' 01',
    hex: ' 0123456789ABCDEF',
    symbols: ' ·:+×*#',
    slashes: ' .-/\\|X#',
    alien: ' #%&(38:HJLPSUVXZ\\^`cefksx}',
    circuits1: ')147:;=IJ]',
    circuits2: ')14:EFIJNOde\\',
    typewriter: ' ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:;!?@#$%&*+-=/()[]{}<>_'
  };

  // ---------- helpers ----------
  function hexToRgb(h) {
    h = String(h).replace('#', '');
    if (h.length === 3) h = h[0] + h[0] + h[1] + h[1] + h[2] + h[2];
    var n = parseInt(h, 16);
    return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
  }
  function rgbToHex(r, g, b) {
    return '#' + [r, g, b].map(function (v) { v = Math.max(0, Math.min(255, Math.round(v))); return (v < 16 ? '0' : '') + v.toString(16); }).join('');
  }
  function luma(rgb) { return (0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]) / 255; }
  function parsePalette(s) {
    var m = String(s || '').match(/#?[0-9a-fA-F]{6}\b|#[0-9a-fA-F]{3}\b/g) || [];
    return m.map(function (x) { return '#' + x.replace('#', ''); });
  }
  function rng(seed) {
    var s = (seed >>> 0) || 1;
    return function () { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
  }
  function f2(v) { return Math.round(v * 100) / 100; }

  // ---------- threshold maps ----------
  function bayer(n) {
    var m = [[0]];
    while (m.length < n) {
      var k = m.length, r = [];
      for (var y = 0; y < 2 * k; y++) {
        r.push([]);
        for (var x = 0; x < 2 * k; x++) {
          var b = m[y % k][x % k] * 4, q = (y < k ? 0 : 2) + (x < k ? 0 : 1);
          r[y].push(b + [0, 2, 3, 1][q]);
        }
      }
      m = r;
    }
    return m;
  }
  var BAYER = { 2: bayer(2), 4: bayer(4), 8: bayer(8), 16: bayer(16) };
  var CLUSTER = [[24, 10, 12, 26, 35, 47, 49, 37], [8, 0, 2, 14, 45, 59, 61, 51], [22, 6, 4, 16, 43, 57, 63, 53], [30, 20, 18, 28, 33, 41, 55, 39],
    [34, 46, 48, 36, 25, 11, 13, 27], [44, 58, 60, 50, 9, 1, 3, 15], [42, 56, 62, 52, 23, 7, 5, 17], [32, 40, 54, 38, 31, 21, 19, 29]];

  var ORDERED = {
    bayer2: function (x, y) { return (BAYER[2][y & 1][x & 1] + 0.5) / 4; },
    bayer4: function (x, y) { return (BAYER[4][y & 3][x & 3] + 0.5) / 16; },
    bayer8: function (x, y) { return (BAYER[8][y & 7][x & 7] + 0.5) / 64; },
    bayer16: function (x, y) { return (BAYER[16][y & 15][x & 15] + 0.5) / 256; },
    halftone: function (x, y) { return (CLUSTER[y & 7][x & 7] + 0.5) / 64; },
    linesH: function (x, y) { return ((y & 3) + 0.5) / 4; },
    linesV: function (x, y) { return ((x & 3) + 0.5) / 4; },
    linesD: function (x, y) { return (((x + y) & 3) + 0.5) / 4; },
    radial: function (x, y) { var dx = (x & 7) - 3.5, dy = (y & 7) - 3.5; return Math.min(0.999, Math.sqrt(dx * dx + dy * dy) / 5); },
    blue: function (x, y) { var v = 0.06711056 * x + 0.00583715 * y; v -= Math.floor(v); v *= 52.9829189; return v - Math.floor(v); }
  };
  var DIFFUSION = {
    floyd: { div: 16, k: [[1, 0, 7], [-1, 1, 3], [0, 1, 5], [1, 1, 1]] },
    atkinson: { div: 8, k: [[1, 0, 1], [2, 0, 1], [-1, 1, 1], [0, 1, 1], [1, 1, 1], [0, 2, 1]] },
    stucki: { div: 42, k: [[1, 0, 8], [2, 0, 4], [-2, 1, 2], [-1, 1, 4], [0, 1, 8], [1, 1, 4], [2, 1, 2], [-2, 2, 1], [-1, 2, 2], [0, 2, 4], [1, 2, 2], [2, 2, 1]] },
    sierraLite: { div: 4, k: [[1, 0, 2], [-1, 1, 1], [0, 1, 1]] }
  };

  // Quantize values (0..1) on a cols x rows grid to n levels with the chosen dither.
  function quantize(vals, cols, rows, n, algo, strength, seed) {
    var out = new Int16Array(vals.length), top = n - 1;
    if (n <= 1) return out;
    var st = strength == null ? 1 : strength;
    if (DIFFUSION[algo]) {
      var buf = Float32Array.from(vals, function (v) { return v * top; }), K = DIFFUSION[algo];
      for (var y = 0; y < rows; y++) for (var x = 0; x < cols; x++) {
        var i = y * cols + x, v = buf[i];
        if (v < -1e8) { out[i] = -1; continue; } // masked cell
        var q = Math.max(0, Math.min(top, Math.round(v)));
        out[i] = q;
        var e = (v - q) * st;
        for (var j = 0; j < K.k.length; j++) {
          var xx = x + K.k[j][0], yy = y + K.k[j][1];
          if (xx >= 0 && xx < cols && yy < rows) { var ii = yy * cols + xx; if (buf[ii] > -1e8) buf[ii] += e * K.k[j][2] / K.div; }
        }
      }
      return out;
    }
    var R = rng(seed || 1), T = algo === 'white' ? function () { return R(); } : (ORDERED[algo] || null);
    for (var yy2 = 0; yy2 < rows; yy2++) for (var x2 = 0; x2 < cols; x2++) {
      var i2 = yy2 * cols + x2, v2 = vals[i2];
      if (v2 < -1e8) { out[i2] = -1; continue; }
      var t = T ? T(x2, yy2) - 0.5 : 0;
      out[i2] = Math.max(0, Math.min(top, Math.floor(v2 * top + 0.5 + t * st)));
    }
    return out;
  }

  // ---------- sampling ----------
  // img: {width,height,data RGBA}. Returns cell grid with tone-mapped "ink" (0 = paper, 1 = full ink).
  function sample(img, Wpt, Hpt, cw, ch, s) {
    cw = Math.max(0.25, cw); ch = Math.max(0.25, ch); var estimate = Math.max(1, Math.floor(Wpt / cw + 1e-6)) * Math.max(1, Math.floor(Hpt / ch + 1e-6)); if (estimate > 1500000) { var gridScale = Math.sqrt(estimate / 1500000); cw *= gridScale; ch *= gridScale; } var cols = Math.max(1, Math.floor(Wpt / cw + 1e-6)), rows = Math.max(1, Math.floor(Hpt / ch + 1e-6));
    var ox = (Wpt - cols * cw) / 2, oy = (Hpt - rows * ch) / 2;
    var sx = img.width / Wpt, sy = img.height / Hpt, D = img.data, N = cols * rows;
    var ink = new Float32Array(N), alpha = new Float32Array(N), rgb = new Float32Array(N * 3);
    for (var r = 0; r < rows; r++) {
      var y0 = Math.floor((oy + r * ch) * sy), y1 = Math.max(y0 + 1, Math.floor((oy + (r + 1) * ch) * sy));
      for (var c = 0; c < cols; c++) {
        var x0 = Math.floor((ox + c * cw) * sx), x1 = Math.max(x0 + 1, Math.floor((ox + (c + 1) * cw) * sx));
        var R = 0, G = 0, B = 0, A = 0, k = 0;
        for (var y = y0; y < y1 && y < img.height; y++) for (var x = x0; x < x1 && x < img.width; x++) {
          var p = (y * img.width + x) * 4, a = D[p + 3] / 255;
          R += D[p] * a; G += D[p + 1] * a; B += D[p + 2] * a; A += a; k++;
        }
        var i = r * cols + c, al = k ? A / k : 0;
        alpha[i] = al;
        if (A > 0) { R /= A; G /= A; B /= A; } else { R = G = B = 255; }
        rgb[i * 3] = R; rgb[i * 3 + 1] = G; rgb[i * 3 + 2] = B;
        // light value composited on white paper, then tone curve
        var v = (0.2126 * R + 0.7152 * G + 0.0722 * B) / 255;
        v = v * al + (1 - al);
        v += s.brightness || 0;
        v = (v - 0.5) * (s.contrast == null ? 1 : s.contrast) + 0.5;
        v = Math.max(0, Math.min(1, v));
        v = Math.pow(v, s.gamma || 1);
        if (s.grain) v = Math.max(0, Math.min(1, v + (hash01(i, s.seed) - 0.5) * s.grain));
        if (s.invert) v = 1 - v;
        ink[i] = 1 - v;
      }
    }
    return { cols: cols, rows: rows, ox: ox, oy: oy, cw: cw, ch: ch, ink: ink, alpha: alpha, rgb: rgb };
  }

  function masked(grid, s, i) {
    if (grid.alpha[i] < (s.alphaCut == null ? 0.02 : s.alphaCut) && !s.invert) return true;
    return grid.ink[i] < (s.emptyBelow || 0);
  }

  // ---------- colour assignment ----------
  function colorPicker(s, grid) {
    if (s.colorMode === 'source') { return function (i) { return rgbToHex(Math.round(grid.rgb[i * 3]), Math.round(grid.rgb[i * 3 + 1]), Math.round(grid.rgb[i * 3 + 2])); }; }
    if (s.colorMode === 'original') {
      return function (i) {
        var q = 16; // group similar colours
        return rgbToHex(Math.round(grid.rgb[i * 3] / q) * q, Math.round(grid.rgb[i * 3 + 1] / q) * q, Math.round(grid.rgb[i * 3 + 2] / q) * q);
      };
    }
    if (s.colorMode === 'palette') {
      var dark = s.bg === 'color' && luma(hexToRgb(s.bgColor || '#fff')) < 0.5;
      // more ink -> darker colour on paper, brighter colour on a dark background
      var pal = getPalette(s).slice().sort(function (a, b) { var d = luma(hexToRgb(b)) - luma(hexToRgb(a)); return dark ? -d : d; });
      return function (i) { var t = Math.max(0, Math.min(0.9999, grid.ink[i])); return pal[Math.floor(t * pal.length)]; };
    }
    return function () { return s.fg || '#000000'; };
  }
  function getPalette(s) {
    var p = s.palette === 'custom' ? parsePalette(s.customPalette) : PALETTES[s.palette];
    return p && p.length ? p : PALETTES.mono;
  }

  // ---------- path builders ----------
  // Paths are collected per colour and per horizontal band, so hosts and the preview can skip what is off screen.
  var BAND = 48; // pt
  function Bag() { this.map = {}; this.order = []; this.count = 0; this.pts = 0; this.nb = 0; this.bot = []; }
  Bag.prototype.add = function (color, d, y, pts, yBottom) {
    var m = this.map[color];
    if (!m) { m = this.map[color] = []; this.order.push(color); }
    var b = Math.max(0, Math.floor((y || 0) / BAND));
    (m[b] || (m[b] = [])).push(d);
    if (yBottom > (this.bot[b] || 0)) this.bot[b] = yBottom;
    if (b + 1 > this.nb) this.nb = b + 1;
    this.count++; this.pts += pts || 4;
  };
  // [{color, bands: [{y0, y1, d}]}]
  Bag.prototype.layers = function () {
    var m = this.map, bot = this.bot;
    return this.order.map(function (c) {
      var bands = [];
      m[c].forEach(function (arr, i) { if (arr && arr.length) bands.push({ y0: i * BAND - BAND, y1: Math.max((i + 2) * BAND, bot[i] || 0), d: arr.join('') }); });
      return { color: c, bands: bands };
    });
  };
  Bag.prototype.result = function (W, H, extra) {
    var r = { W: W, H: H, layers: this.layers(), count: this.count, points: this.pts };
    for (var k in extra) r[k] = extra[k];
    return r;
  };

  // Flatten curves and drop points closer than tol to the outline (Ramer-Douglas-Peucker): far fewer anchors
  function simplifyCmds(cmds, tol) {
    var out = [], poly = [], px = 0, py = 0;
    function flush(closed) {
      if (poly.length < 3) { poly = []; return; }
      var keep = rdp(poly, tol);
      if (keep.length < 3) { poly = []; return; }
      out.push({ type: 'M', x: keep[0][0], y: keep[0][1] });
      for (var i = 1; i < keep.length; i++) out.push({ type: 'L', x: keep[i][0], y: keep[i][1] });
      if (closed) out.push({ type: 'Z' });
      poly = [];
    }
    for (var i = 0; i < cmds.length; i++) {
      var c = cmds[i], n, t, u;
      if (c.type === 'M') { flush(true); poly.push([c.x, c.y]); px = c.x; py = c.y; }
      else if (c.type === 'L') { poly.push([c.x, c.y]); px = c.x; py = c.y; }
      else if (c.type === 'Q') { n = 6; for (t = 1; t <= n; t++) { u = t / n; poly.push([(1 - u) * (1 - u) * px + 2 * u * (1 - u) * c.x1 + u * u * c.x, (1 - u) * (1 - u) * py + 2 * u * (1 - u) * c.y1 + u * u * c.y]); } px = c.x; py = c.y; }
      else if (c.type === 'C') { n = 8; for (t = 1; t <= n; t++) { u = t / n; var a = (1 - u) * (1 - u) * (1 - u), b = 3 * u * (1 - u) * (1 - u), d = 3 * u * u * (1 - u), e = u * u * u;
        poly.push([a * px + b * c.x1 + d * c.x2 + e * c.x, a * py + b * c.y1 + d * c.y2 + e * c.y]); } px = c.x; py = c.y; }
      else if (c.type === 'Z') flush(true);
    }
    flush(true);
    return out;
  }
  function rdp(pts, tol) {
    if (pts.length < 3) return pts;
    var keep = new Uint8Array(pts.length), stack = [[0, pts.length - 1]];
    keep[0] = keep[pts.length - 1] = 1;
    while (stack.length) {
      var s = stack.pop(), a = pts[s[0]], b = pts[s[1]], dx = b[0] - a[0], dy = b[1] - a[1], L = Math.sqrt(dx * dx + dy * dy), best = -1, bi = -1;
      for (var i = s[0] + 1; i < s[1]; i++) {
        var d = L > 1e-6 ? Math.abs((pts[i][0] - a[0]) * dy - (pts[i][1] - a[1]) * dx) / L : Math.hypot(pts[i][0] - a[0], pts[i][1] - a[1]);
        if (d > best) { best = d; bi = i; }
      }
      if (best > tol) { keep[bi] = 1; stack.push([s[0], bi], [bi, s[1]]); }
    }
    return pts.filter(function (_, i) { return keep[i]; });
  }

  // Glyph commands (opentype-style, relative to cell centre) -> absolute path string
  function glyphD(cmds, cx, cy) {
    var s = '';
    for (var i = 0; i < cmds.length; i++) {
      var c = cmds[i];
      switch (c.type) {
        case 'M': s += 'M' + f2(c.x + cx) + ' ' + f2(c.y + cy); break;
        case 'L': s += 'L' + f2(c.x + cx) + ' ' + f2(c.y + cy); break;
        case 'Q': s += 'Q' + f2(c.x1 + cx) + ' ' + f2(c.y1 + cy) + ' ' + f2(c.x + cx) + ' ' + f2(c.y + cy); break;
        case 'C': s += 'C' + f2(c.x1 + cx) + ' ' + f2(c.y1 + cy) + ' ' + f2(c.x2 + cx) + ' ' + f2(c.y2 + cy) + ' ' + f2(c.x + cx) + ' ' + f2(c.y + cy); break;
        case 'Z': s += 'Z'; break;
      }
    }
    return s;
  }

  // glyphs: [{ch, cmds, ink}] sorted light -> heavy (prepared by the panel with opentype)
  function buildAscii(img, Wpt, Hpt, s, glyphs) {
    var cell = s.cell, cw = cell * (s.aspect || 0.6), ch = cell;
    var g = sample(img, Wpt, Hpt, cw, ch, s), N = g.cols * g.rows, n = glyphs.length;
    var vals = new Float32Array(N);
    for (var i = 0; i < N; i++) vals[i] = masked(g, s, i) ? -1e9 : Math.pow(g.ink[i], s.depth || 1);
    var lv = quantize(vals, g.cols, g.rows, n, s.dither || 'none', s.ditherStrength, s.seed);
    var R = rng((s.seed || 1) * 7919), pick = colorPicker(s, g), bag = new Bag(), tileBag = s.mosaic ? new Bag() : null, txt = [];
    // glitch: shift bands of rows sideways
    var shift = new Int32Array(g.rows);
    if (s.glitch > 0) {
      var bands = Math.round(s.glitch * g.rows * 0.15);
      for (var b = 0; b < bands; b++) {
        var r0 = Math.floor(R() * g.rows), h = 1 + Math.floor(R() * 3), d = Math.round((R() - 0.5) * g.cols * 0.12 * (0.5 + s.glitch));
        for (var rr = r0; rr < Math.min(g.rows, r0 + h); rr++) shift[rr] = d;
      }
    }
    // cells: one [char, colour] list per row, for live text output (colour null on blanks)
    var cells = [];
    for (var r = 0; r < g.rows; r++) {
      var line = '', row = [];
      for (var c = 0; c < g.cols; c++) {
        var src = c - shift[r];
        if (src < 0 || src >= g.cols) { line += ' '; row.push([' ', null]); continue; }
        var j = r * g.cols + src, L = lv[j];
        if (L < 0) { line += ' '; row.push([' ', null]); continue; }
        L += s.offset || 0;
        if (s.jitter > 0 && R() < s.jitter) L += R() < 0.5 ? -1 : 1;
        L = Math.max(0, Math.min(n - 1, L));
        if ((s.fit || "fill") === "fill") { var candidate = glyphs[L], label = String(candidate.ch || ""); if (label.length === 1 && "Oo0Qq689@".indexOf(label) >= 0) { var moves = (candidate.cmds || []).filter(function (cmd) { return cmd.type === "M"; }).length; if (moves <= 1) { for (var tries = 0; tries < n && label.length === 1 && "Oo0Qq689@".indexOf(label) >= 0 && moves <= 1; tries++) { L = (L + 1) % n; candidate = glyphs[L]; label = String(candidate.ch || ""); moves = (candidate.cmds || []).filter(function (cmd) { return cmd.type === "M"; }).length; } } } }
        var gl = glyphs[L], glyphColor = pick(j);
        if (s.mosaic) {
          var tileGap = s.mosaicGrid === false ? 0 : Math.max(0, Math.min(cw, ch) * Math.max(0, Math.min(0.18, s.mosaicGap == null ? 0.035 : s.mosaicGap))), tileColor = pick(j);
          var tileRgb = hexToRgb(tileColor), sourceRgb = [g.rgb[j * 3], g.rgb[j * 3 + 1], g.rgb[j * 3 + 2]], mosaicStrength = Math.max(0, Math.min(3, (s.mosaicStrength == null ? 100 : s.mosaicStrength) / 100));
          var tileMix = Math.min(1, mosaicStrength);
          tileRgb = tileRgb.map(function (v, k) { return sourceRgb[k] + (v - sourceRgb[k]) * tileMix; });
          if (mosaicStrength > 1) { var extra = (mosaicStrength - 1) * 0.45; tileRgb = tileRgb.map(function (v) { return luma(tileRgb) < 0.5 ? v * (1 - extra) : v + (255 - v) * extra; }); }
          tileColor = rgbToHex(tileRgb[0], tileRgb[1], tileRgb[2]);
          if (s.mosaicGrid !== false) tileBag.add(s.mosaicGridColor || "#000000", rect(g.ox + c * cw, g.oy + r * ch, cw, ch), g.oy + r * ch, 4);
          tileBag.add(tileColor, rect(g.ox + c * cw + tileGap, g.oy + r * ch + tileGap, Math.max(0.1, cw - 2 * tileGap), Math.max(0.1, ch - 2 * tileGap)), g.oy + r * ch, 4);
          glyphColor = luma(hexToRgb(tileColor)) < 0.43 ? '#eaf2ff' : '#14243a';
        }
        line += gl.ch;
        row.push([gl.ch, gl.ch === ' ' ? null : glyphColor]);
        if (!gl.cmds.length) continue;
        bag.add(glyphColor, glyphD(gl.cmds, g.ox + (c + 0.5) * cw, g.oy + (r + 0.5) * ch), g.oy + (r + 0.5) * ch, gl.cmds.length);
      }
      txt.push(line.replace(/\s+$/, ''));
      cells.push(row);
    }
    var rendered = bag.result(Wpt, Hpt, { txt: txt.join('\n'), cols: g.cols, rows: g.rows, cells: cells, ox: g.ox, oy: g.oy, cw: cw, ch: ch });
    if (s.mosaic) { var tiles = tileBag.result(Wpt, Hpt, {}); rendered.layers = tiles.layers.concat(rendered.layers); rendered.count += tiles.count; rendered.points += tiles.points; }
    return rendered;
  }

  function buildDither(img, Wpt, Hpt, s) {
    var px = s.pixel, g = sample(img, Wpt, Hpt, px, px, s), N = g.cols * g.rows;
    var pal = getPalette(s), prgb = pal.map(hexToRgb), lum = prgb.map(luma);
    var idx = new Int16Array(N);
    if (s.chroma === 'nearest' && s.colorMode !== 'single') {
      idx = nearestDither(g, s, prgb);
    } else {
      // luminance mode: palette sorted light -> dark, ink picks the level
      var order = pal.map(function (_, i) { return i; }).sort(function (a, b) { return lum[b] - lum[a]; });
      var vals = new Float32Array(N);
      for (var i = 0; i < N; i++) vals[i] = (g.alpha[i] < (s.alphaCut == null ? 0.02 : s.alphaCut) && !s.invert) ? -1e9 : Math.max(0, Math.min(1, g.ink[i] + (s.threshold || 0) + (s.randomShuffle > 0 ? (hash01(i, s.seed) - 0.5) * s.randomShuffle * 0.25 : 0)));
      var q = quantize(vals, g.cols, g.rows, pal.length, s.algo, s.strength, s.seed);
      for (var k = 0; k < N; k++) idx[k] = q[k] < 0 ? -1 : order[q[k]];
    }
    var drop = s.dropColor || (s.dropLightest ? 'lightest' : 'none');
    var dropIdx = drop === 'lightest' ? lum.indexOf(Math.max.apply(null, lum)) : drop === 'darkest' ? lum.indexOf(Math.min.apply(null, lum)) : -2, bag = new Bag();
    var OVd = Math.min(0.3, px * 0.05);
    for (var r = 0; r < g.rows; r++) {
      var y = f2(g.oy + r * px), c = 0;
      while (c < g.cols) {
        var v = idx[r * g.cols + c], c0 = c;
        while (c < g.cols && idx[r * g.cols + c] === v) c++;
        if (v < 0 || v === dropIdx) continue;
        bag.add(pal[v], 'M' + f2(g.ox + c0 * px) + ' ' + y + 'h' + f2((c - c0) * px + OVd) + 'v' + f2(px + OVd) + 'h' + f2(-(c - c0) * px - OVd) + 'Z', y, 4);
      }
    }
    return bag.result(Wpt, Hpt, { cols: g.cols, rows: g.rows });
  }

  function nearestDither(g, s, prgb) {
    var N = g.cols * g.rows, out = new Int16Array(N), K = DIFFUSION[s.algo], T = ORDERED[s.algo];
    var R = rng(s.seed || 1), st = s.strength == null ? 1 : s.strength, spread = 255 / Math.max(1, Math.cbrt(prgb.length));
    var buf = new Float32Array(N * 3);
    for (var i = 0; i < N; i++) {
      for (var ch = 0; ch < 3; ch++) {
        var v = g.rgb[i * 3 + ch] / 255;
        v = v + (s.brightness || 0); v = (v - 0.5) * (s.contrast == null ? 1 : s.contrast) + 0.5;
        v = Math.pow(Math.max(0, Math.min(1, v)), s.gamma || 1); if (s.invert) v = 1 - v;
        buf[i * 3 + ch] = v * 255 - (s.threshold || 0) * 255 + (s.randomShuffle > 0 ? (hash01(i, s.seed) - 0.5) * s.randomShuffle * 48 : 0);
      }
      if (s.grain) { var gr = (hash01(i, s.seed) - 0.5) * s.grain * 255; buf[i * 3] += gr; buf[i * 3 + 1] += gr; buf[i * 3 + 2] += gr; }
    }
    function near(r, g2, b) {
      var best = 0, bd = 1e12;
      for (var p = 0; p < prgb.length; p++) { var dr = r - prgb[p][0], dg = g2 - prgb[p][1], db = b - prgb[p][2], d = dr * dr * 0.3 + dg * dg * 0.59 + db * db * 0.11; if (d < bd) { bd = d; best = p; } }
      return best;
    }
    for (var y = 0; y < g.rows; y++) for (var x = 0; x < g.cols; x++) {
      var j = y * g.cols + x;
      if (g.alpha[j] < (s.alphaCut == null ? 0.02 : s.alphaCut) && !s.invert) { out[j] = -1; continue; }
      var r0 = buf[j * 3], g0 = buf[j * 3 + 1], b0 = buf[j * 3 + 2];
      if (!K) {
        var t = (s.algo === 'white' ? R() : T ? T(x, y) : 0.5) - 0.5;
        r0 += t * spread * st; g0 += t * spread * st; b0 += t * spread * st;
      }
      var q = near(r0, g0, b0); out[j] = q;
      if (K) {
        var er = (r0 - prgb[q][0]) * st, eg = (g0 - prgb[q][1]) * st, eb = (b0 - prgb[q][2]) * st;
        for (var kk = 0; kk < K.k.length; kk++) {
          var xx = x + K.k[kk][0], yy = y + K.k[kk][1];
          if (xx >= 0 && xx < g.cols && yy < g.rows) {
            var ii = (yy * g.cols + xx) * 3, w = K.k[kk][2] / K.div;
            buf[ii] += er * w; buf[ii + 1] += eg * w; buf[ii + 2] += eb * w;
          }
        }
      }
    }
    return out;
  }

  function circle(cx, cy, r) { return 'M' + f2(cx - r) + ' ' + f2(cy) + 'a' + f2(r) + ' ' + f2(r) + ' 0 1 0 ' + f2(2 * r) + ' 0a' + f2(r) + ' ' + f2(r) + ' 0 1 0 ' + f2(-2 * r) + ' 0Z'; }
  function rect(x, y, w, h) { return 'M' + f2(x) + ' ' + f2(y) + 'h' + f2(w) + 'v' + f2(h) + 'h' + f2(-w) + 'Z'; }

  function shapeD(shape, cx, cy, sz, cell, s) {
    var h = sz / 2, t = Math.max(cell * (s.stroke || 0.18), 0.05);
    switch (shape) {
      case 'square': return rect(cx - h, cy - h, sz, sz);
      case 'diamond': return 'M' + f2(cx) + ' ' + f2(cy - h) + 'L' + f2(cx + h) + ' ' + f2(cy) + 'L' + f2(cx) + ' ' + f2(cy + h) + 'L' + f2(cx - h) + ' ' + f2(cy) + 'Z';
      case 'cross': return rect(cx - h, cy - t / 2, sz, t) + rect(cx - t / 2, cy - h, t, (sz - t) / 2) + rect(cx - t / 2, cy + t / 2, t, (sz - t) / 2);
      case 'ring': var ri = Math.max(0, h - t); return circle(cx, cy, h) + (ri > 0.05 ? circle(cx, cy, ri).replace(/a([\d.]+) ([\d.]+) 0 1 0/g, 'a$1 $2 0 1 1') : '');
      case 'lineH': return rect(cx - cell / 2, cy - h / 2, cell, Math.max(h, 0.05));
      case 'lineV': return rect(cx - h / 2, cy - cell / 2, Math.max(h, 0.05), cell);
      case 'lineD': var a = cell / 2, w2 = sz / 2 * 0.7071;
        return 'M' + f2(cx - a - w2) + ' ' + f2(cy + a - w2) + 'L' + f2(cx + a - w2) + ' ' + f2(cy - a - w2) + 'L' + f2(cx + a + w2) + ' ' + f2(cy - a + w2) + 'L' + f2(cx - a + w2) + ' ' + f2(cy + a + w2) + 'Z';
      default: return circle(cx, cy, h);
    }
  }

  function buildShapes(img, Wpt, Hpt, s) {
    var cell = s.cell, bag = new Bag();
    if (s.shape === 'braille') {
      // each cell = 2 x 4 dots, on/off by dither
      var sub = sample(img, Wpt, Hpt, cell / 2, cell / 4, s), N = sub.cols * sub.rows, vals = new Float32Array(N);
      for (var i = 0; i < N; i++) vals[i] = masked(sub, s, i) ? -1e9 : sub.ink[i];
      var q = quantize(vals, sub.cols, sub.rows, 2, s.dither === 'none' ? 'bayer4' : s.dither, s.ditherStrength, s.seed);
      var pick = colorPicker(s, sub), r = cell / 4 * (s.maxSize || 0.8) / 2;
      for (var y = 0; y < sub.rows; y++) for (var x = 0; x < sub.cols; x++) {
        var j = y * sub.cols + x;
        if (q[j] === 1) bag.add(pick(j), circle(sub.ox + (x + 0.5) * cell / 2, sub.oy + (y + 0.5) * cell / 4, r), sub.oy + (y + 0.5) * cell / 4, 3);
      }
      return bag.result(Wpt, Hpt, { cols: Math.floor(sub.cols / 2), rows: Math.floor(sub.rows / 4) });
    }
    var g = sample(img, Wpt, Hpt, cell, cell, s), n = s.levels > 1 ? s.levels : 0, M = g.cols * g.rows;
    var lv = null;
    if (n) {
      var v2 = new Float32Array(M);
      for (var k = 0; k < M; k++) v2[k] = masked(g, s, k) ? -1e9 : g.ink[k];
      lv = quantize(v2, g.cols, g.rows, n, s.dither || 'none', s.ditherStrength, s.seed);
    }
    var pk = colorPicker(s, g), mn = s.minSize || 0, mx = s.maxSize == null ? 1 : s.maxSize;
    for (var rr = 0; rr < g.rows; rr++) for (var c = 0; c < g.cols; c++) {
      var ii = rr * g.cols + c;
      if (masked(g, s, ii)) continue;
      var t = n ? (lv[ii] < 0 ? -1 : lv[ii] / (n - 1)) : Math.pow(g.ink[ii], s.depth || 1);
      if (t <= 0) continue;
      if (s.randomShuffle > 0) t = Math.max(0, Math.min(1, t + (hash01(ii, s.seed) - 0.5) * s.randomShuffle * 0.3)); var sz = cell * (mn + (mx - mn) * t);
      if (sz < 0.05) continue;
      bag.add(pk(ii), shapeD(s.shape, g.ox + (c + 0.5) * cell, g.oy + (rr + 0.5) * cell, sz, cell, s), g.oy + (rr + 0.5) * cell, s.shape === 'cross' ? 12 : s.shape === 'ring' ? 6 : 4);
    }
    return bag.result(Wpt, Hpt, { cols: g.cols, rows: g.rows });
  }

  // ---------- FX: grain, displacement ----------
  function hash01(i, seed) {
    var h = (i * 374761393 + (seed || 1) * 668265263) | 0;
    h = Math.imul(h ^ (h >>> 13), 1274126177); h ^= h >>> 16;
    return (h >>> 0) / 4294967296;
  }
  // smooth value noise in 0..1
  function vnoise(x, y, seed) {
    var xi = Math.floor(x), yi = Math.floor(y), xf = x - xi, yf = y - yi;
    var u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf);
    var h = function (a, b) { return hash01((a * 73856093) ^ (b * 19349663), seed); };
    var a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
  }
  // Warp the source image. s.dispType: noise | wave | glitch; s.dispAmount and s.dispScale in pt.
  function displace(img, Wpt, s) {
    if (!s.dispType || s.dispType === 'none' || !(s.dispAmount > 0)) return img;
    var w = img.width, h = img.height, k = w / Wpt, amp = s.dispAmount * k, sc = Math.max(1, (s.dispScale || 40) * k), seed = s.seed || 1;
    var src = img.data, out = new Uint8ClampedArray(src.length), shiftRow = null;
    if (s.dispType === 'glitch') {
      shiftRow = new Float32Array(h);
      var R = rng(seed * 31), y = 0;
      while (y < h) {
        var bh = Math.max(1, Math.round(sc * (0.2 + R()))), on = R() < 0.45, dx = on ? (R() - 0.5) * 2 * amp : 0;
        for (var yy = y; yy < Math.min(h, y + bh); yy++) shiftRow[yy] = dx;
        y += bh;
      }
    }
    for (var py = 0; py < h; py++) for (var px = 0; px < w; px++) {
      var dx2 = 0, dy2 = 0;
      if (s.dispType === 'noise') { dx2 = (vnoise(px / sc, py / sc, seed) - 0.5) * 2 * amp; dy2 = (vnoise(px / sc + 91.7, py / sc + 13.3, seed) - 0.5) * 2 * amp; }
      else if (s.dispType === 'wave') { dx2 = Math.sin(py / sc * Math.PI * 2) * amp; }
      else if (shiftRow) dx2 = shiftRow[py];
      var sx = Math.min(w - 1, Math.max(0, Math.round(px - dx2))), sy = Math.min(h - 1, Math.max(0, Math.round(py - dy2)));
      var o = (py * w + px) * 4, i = (sy * w + sx) * 4;
      out[o] = src[i]; out[o + 1] = src[i + 1]; out[o + 2] = src[i + 2]; out[o + 3] = src[i + 3];
    }
    return { width: w, height: h, data: out };
  }

  // ---------- pixel art ----------
  // k-means palette from the image (deterministic)
  function autoPalette(g, k, seed) {
    var pts = [], N = g.cols * g.rows, step = Math.max(1, Math.floor(N / 6000));
    for (var i = 0; i < N; i += step) if (g.alpha[i] > 0.5) pts.push([g.rgb[i * 3], g.rgb[i * 3 + 1], g.rgb[i * 3 + 2]]);
    if (!pts.length) return ['#000000'];
    var R = rng(seed || 1), cs = [pts[Math.floor(R() * pts.length)].slice()];
    while (cs.length < Math.min(k, pts.length)) { // k-means++
      var d = pts.map(function (p) { var m = 1e12; cs.forEach(function (c) { var e = (p[0] - c[0]) * (p[0] - c[0]) + (p[1] - c[1]) * (p[1] - c[1]) + (p[2] - c[2]) * (p[2] - c[2]); if (e < m) m = e; }); return m; });
      var tot = d.reduce(function (a, b) { return a + b; }, 0), r = R() * tot, j = 0;
      while (j < d.length - 1 && r > d[j]) { r -= d[j]; j++; }
      cs.push(pts[j].slice());
    }
    for (var it = 0; it < 10; it++) {
      var sum = cs.map(function () { return [0, 0, 0, 0]; });
      pts.forEach(function (p) {
        var b = 0, bd = 1e12;
        cs.forEach(function (c, ci) { var e = (p[0] - c[0]) * (p[0] - c[0]) + (p[1] - c[1]) * (p[1] - c[1]) + (p[2] - c[2]) * (p[2] - c[2]); if (e < bd) { bd = e; b = ci; } });
        sum[b][0] += p[0]; sum[b][1] += p[1]; sum[b][2] += p[2]; sum[b][3]++;
      });
      cs = cs.map(function (c, ci) { return sum[ci][3] ? [sum[ci][0] / sum[ci][3], sum[ci][1] / sum[ci][3], sum[ci][2] / sum[ci][3]] : c; });
    }
    return cs.map(function (c) { return rgbToHex(c[0], c[1], c[2]); });
  }

  function buildPixel(img, Wpt, Hpt, s) {
    var px = s.pixel, g = sample(img, Wpt, Hpt, px, px, s), N = g.cols * g.rows, C = g.cols;
    var pal = s.palette === 'auto' ? autoPalette(g, s.colors || 8, s.seed) : getPalette(s);
    var prgb = pal.map(hexToRgb), lum = prgb.map(luma);
    var idx = nearestDither(g, { algo: s.algo === 'none' ? 'none' : s.algo, strength: s.strength, seed: s.seed, brightness: s.brightness, contrast: s.contrast,
      gamma: s.gamma, invert: s.invert, threshold: 0, alphaCut: s.alphaCut, grain: s.grain }, prgb);
    // cleanup: a pixel that disagrees with most of its 8 neighbours takes their colour
    for (var pass = 0; pass < (s.cleanup || 0); pass++) {
      var nx = Int16Array.from(idx);
      for (var y = 1; y < g.rows - 1; y++) for (var x = 1; x < C - 1; x++) {
        var i = y * C + x, cnt = {}, best = -2, bc = 0;
        for (var dy = -1; dy <= 1; dy++) for (var dx = -1; dx <= 1; dx++) { if (!dx && !dy) continue; var v = idx[i + dy * C + dx]; cnt[v] = (cnt[v] || 0) + 1; if (cnt[v] > bc) { bc = cnt[v]; best = v; } }
        if (bc >= 5 && best !== idx[i]) nx[i] = best;
      }
      idx = nx;
    }
    var drop = s.dropColor || 'none';
    var dropIdx = drop === 'lightest' ? lum.indexOf(Math.max.apply(null, lum)) : drop === 'darkest' ? lum.indexOf(Math.min.apply(null, lum)) : -2;
    for (var q = 0; q < N; q++) if (idx[q] === dropIdx) idx[q] = -1;
    // outline: empty pixels touching art
    if (s.outline && s.outline !== 'none') {
      var oc = s.outline === 'dark' ? pal[lum.indexOf(Math.min.apply(null, lum))] : s.outlineColor || '#000000';
      var oi = pal.indexOf(oc); if (oi < 0) { pal = pal.concat([oc]); oi = pal.length - 1; }
      var ol = Int16Array.from(idx);
      for (var y2 = 0; y2 < g.rows; y2++) for (var x2 = 0; x2 < C; x2++) {
        var j = y2 * C + x2; if (idx[j] >= 0) continue;
        if ((x2 > 0 && idx[j - 1] >= 0) || (x2 < C - 1 && idx[j + 1] >= 0) || (y2 > 0 && idx[j - C] >= 0) || (y2 < g.rows - 1 && idx[j + C] >= 0)) ol[j] = oi;
      }
      idx = ol;
    }
    // merge pixels: horizontal runs, then stack identical runs downwards
    var bag = new Bag(), open = {};
    var OV = Math.min(0.3, px * 0.05); // small overlap hides anti-aliasing seams between neighbouring blocks
    var emit = function (o) { bag.add(pal[o.v], 'M' + f2(g.ox + o.x0 * px) + ' ' + f2(g.oy + o.y * px) + 'h' + f2((o.x1 - o.x0) * px + OV) + 'v' + f2(o.h * px + OV) + 'h' + f2(-(o.x1 - o.x0) * px - OV) + 'Z', g.oy + o.y * px, 4, g.oy + (o.y + o.h) * px); };
    for (var r = 0; r <= g.rows; r++) {
      var runs = {};
      if (r < g.rows) for (var c = 0; c < C;) {
        var v2 = idx[r * C + c], c0 = c; while (c < C && idx[r * C + c] === v2) c++;
        if (v2 >= 0) runs[c0 + ':' + c + ':' + v2] = { x0: c0, x1: c, v: v2 };
      }
      for (var key in open) { if (runs[key]) { open[key].h++; delete runs[key]; } else { emit(open[key]); delete open[key]; } }
      for (var key2 in runs) { var o = runs[key2]; o.y = r; o.h = 1; open[key2] = o; }
    }
    return bag.result(Wpt, Hpt, { cols: g.cols, rows: g.rows, palette: pal });
  }

  // o.anchors: 'rect' (Illustrator: an unpainted frame named "anchor"), 'corners' (VectorCraft drops unpainted
  // objects, so two invisible specks mark the corners), 'none'. o.background: include the background rect.
  function toSVG(res, s, o) {
    o = o || { anchors: 'rect', background: true };
    var W = res.W, H = res.H, out = ['<svg xmlns="http://www.w3.org/2000/svg" width="' + W + 'pt" height="' + H + 'pt" viewBox="0 0 ' + W + ' ' + H + '">'];
    if (o.anchors === 'rect') out.push('<rect id="anchor" x="0" y="0" width="' + W + '" height="' + H + '" fill="none" stroke="none"/>');
    if (o.anchors === 'corners') out.push('<path id="anchor_a" fill="#000000" opacity="0" d="M0 0h0.01v0.01h-0.01Z"/>',
      '<path id="anchor_b" fill="#000000" opacity="0" d="M' + (W - 0.01) + ' ' + (H - 0.01) + 'h0.01v0.01h-0.01Z"/>');
    if (o.background && s.bg === 'color') out.push('<rect id="background" x="0" y="0" width="' + W + '" height="' + H + '" fill="' + s.bgColor + '"/>');
    // o.bloom {png: base64, blend}: the baked glow as an image, under the art for normal, over it otherwise
    var glow = o.bloom ? '<image id="bloom" x="0" y="0" width="' + W + '" height="' + H + '" preserveAspectRatio="none" href="data:image/png;base64,' + o.bloom.png + '"' +
      (o.bloom.blend === 'normal' ? '' : ' style="mix-blend-mode:' + (o.bloom.blend === 'lighten' ? 'lighten' : 'screen') + '"') + '/>' : '';
    if (glow && o.bloom.blend === 'normal') out.push(glow);
    if (s.aberration > 0) {
      var ab = s.aberration, blend = s.aberrationBlend || 'screen', op = Math.round((s.aberrationOpacity == null ? 0.8 : s.aberrationOpacity) * 100);
      [['cyan', '#00ffff', -ab], ['red', '#ff0033', ab]].forEach(function (a) {
        out.push('<g id="aberr_' + a[0] + '-' + blend + '-' + op + '" fill="' + a[1] + '" transform="translate(' + a[2] + ' 0)">');
        res.layers.forEach(function (l) { l.bands.forEach(function (b) { out.push('<path d="' + b.d + '"/>'); }); });
        out.push('</g>');
      });
    }
    res.layers.forEach(function (l, i) {
      out.push('<g id="color_' + (i + 1) + '" fill="' + l.color + '">');
      l.bands.forEach(function (b, j) { out.push('<path id="color_' + (i + 1) + '_' + (j + 1) + '" fill-rule="nonzero" d="' + b.d + '"/>'); });
      out.push('</g>');
    });
    if (glow && o.bloom.blend !== 'normal') out.push(glow);
    out.push('</svg>');
    return out.join('\n');
  }

  function buildMosaic(img, Wpt, Hpt, s) {
    var cell = Math.max(1, Number(s.mosaicCell || s.cell || 60)), cw = cell * (s.aspect || 0.8), ch = cell;
    var g = sample(img, Wpt, Hpt, cw, ch, s), bag = new Bag(), pick = colorPicker(s, g);
    var strength = Math.max(0, Math.min(3, (s.mosaicStrength == null ? 200 : s.mosaicStrength) / 100));
    for (var y = 0; y < g.rows; y++) for (var x = 0; x < g.cols; x++) {
      var j = y * g.cols + x;
      if (masked(g, s, j)) continue;
      var tile = hexToRgb(pick(j)), source = [g.rgb[j * 3], g.rgb[j * 3 + 1], g.rgb[j * 3 + 2]], mix = Math.min(1, strength);
      tile = tile.map(function (v, k) { return source[k] + (v - source[k]) * mix; });
      if (strength > 1) { var extra = (strength - 1) * 0.45; tile = tile.map(function (v) { return luma(tile) < 0.5 ? v * (1 - extra) : v + (255 - v) * extra; }); }
      var color = rgbToHex(tile[0], tile[1], tile[2]), gap = s.mosaicGrid === false ? 0 : Math.max(0, Math.min(cw, ch) * Math.max(0, Math.min(0.18, s.mosaicGap == null ? 0.035 : s.mosaicGap)));
      if (s.mosaicGrid !== false) bag.add(s.mosaicGridColor || "#000000", rect(g.ox + x * cw, g.oy + y * ch, cw, ch), g.oy + y * ch, 4);
      bag.add(color, rect(g.ox + x * cw + gap, g.oy + y * ch + gap, Math.max(0.1, cw - 2 * gap), Math.max(0.1, ch - 2 * gap)), g.oy + y * ch, 4);
    }
    return bag.result(Wpt, Hpt, { cols: g.cols, rows: g.rows, ox: g.ox, oy: g.oy, cw: cw, ch: ch });
  }

  // one frame from the UI settings: displacement, then the engine (main.js compute and the video workers)
  function build(img, Wpt, Hpt, settings, glyphs) {
    var s = JSON.parse(JSON.stringify(settings)), src = displace(img, Wpt, s);
    if (s.engine === 'mosaic') return buildMosaic(src, Wpt, Hpt, s);
    if (s.engine === 'ascii') return buildAscii(src, Wpt, Hpt, s, glyphs);
    if (s.engine === 'dither') { s.colorMode = 'palette'; return buildDither(src, Wpt, Hpt, s); }
    if (s.engine === 'pixel') { s.pixel = s.pxSize; s.palette = s.pxPalette; s.algo = s.pxAlgo; return buildPixel(src, Wpt, Hpt, s); }
    return buildShapes(src, Wpt, Hpt, s);
  }

  // the character sets a parsed opentype.js font draws completely (every character but the space has a glyph)
  function fontCovers(font) {
    return Object.keys(CHARSETS).filter(function (k) {
      return Array.from(CHARSETS[k]).every(function (c) { return c === ' ' || font.charToGlyphIndex(c) > 0; });
    });
  }

  var API = { build: build, fontCovers: fontCovers, PALETTES: PALETTES, CHARSETS: CHARSETS, quantize: quantize, sample: sample, buildAscii: buildAscii, buildDither: buildDither,
    buildShapes: buildShapes, buildPixel: buildPixel, buildMosaic: buildMosaic, displace: displace, toSVG: toSVG, simplifyCmds: simplifyCmds, BAND: BAND, hexToRgb: hexToRgb, parsePalette: parsePalette, getPalette: getPalette };
  if (typeof window !== 'undefined') window.ASE = API;
  else if (typeof self !== 'undefined') self.ASE = API; // web worker
  if (typeof module !== 'undefined' && module.exports) module.exports = API;
})(this);
