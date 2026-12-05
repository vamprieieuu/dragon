/* ASCII Dungeon scene drawing: background, bloom, aberration and art on a 2D canvas. Shared by the UI
   (main.js) and the video frame workers, which draw on an OffscreenCanvas. R is an engine result, S the settings. */
(function (root) {
  'use strict';
  var worker = typeof document === 'undefined';
  // workers draw on the CPU: GPU canvases in many workers queue up in one GPU process
  var CPU = { willReadFrequently: worker };
  function canvas(w, h) {
    if (worker) return new OffscreenCanvas(w, h);
    var c = document.createElement('canvas'); c.width = w; c.height = h; return c;
  }
  var CHUNK = 1.5e6; // characters of path data per merged path (about 150k points)
  function bandPath(b) { return b._p || (b._p = new Path2D(b.d)); }
  // art in pt space; bands outside vy0..vy1 are skipped
  // one fill per colour when most bands are on screen (no seams between bands), else only the visible bands
  function drawArt(ctx, R, vy0, vy1, color) {
    R.layers.forEach(function (l) {
      ctx.fillStyle = color || l.color;
      var vis = l.bands.filter(function (b) { return b.y1 >= vy0 && b.y0 <= vy1; });
      if (vis.length > l.bands.length * 0.5) {
        // whole bands merged into a few paths of moderate size: a GPU canvas silently drops one path of millions of points
        if (!l._all) {
          l._all = []; var cur = null, size = 0;
          l.bands.forEach(function (b) {
            if (!cur || size + b.d.length > CHUNK) { cur = new Path2D(); l._all.push(cur); size = 0; }
            cur.addPath(bandPath(b)); size += b.d.length;
          });
        }
        l._all.forEach(function (p) { ctx.fill(p); });
      } else vis.forEach(function (b) { ctx.fill(bandPath(b)); });
    });
  }
  // The glow is baked once per result: the art blurred twice, transparent elsewhere. Apply places this same image.
  function bakeBloom(R, S) {
    if (!R || !S.bloom || S.bloomIntensity <= 0) return null;
    var k = Math.min(150 / 72, 3000 / Math.max(R.W, R.H)), w = Math.ceil(R.W * k), h = Math.ceil(R.H * k);
    var art = canvas(w, h);
    var a = art.getContext('2d', CPU); a.setTransform(k, 0, 0, k, 0, 0); drawArt(a, R, -1e9, 1e9);
    var g = canvas(w, h), gc = g.getContext('2d', CPU);
    [[S.bloomRadius, 1], [S.bloomRadius * 3, 0.6]].forEach(function (p) {
      for (var amt = S.bloomIntensity * p[1]; amt > 0.001; amt -= 1) {
        gc.globalAlpha = Math.min(1, amt); gc.filter = 'blur(' + Math.max(0.5, p[0] * k) + 'px)'; gc.drawImage(art, 0, 0);
      }
    });
    return { canvas: g, k: k };
  }
  function bloomOp(S) { return S.bloomBlend === 'normal' ? 'source-over' : S.bloomBlend === 'lighten' ? 'lighten' : 'screen'; }

  var CHECKER = null;
  // background, bloom and art. k = device px per pt; (ox, oy) = the pt at the canvas's top-left
  function drawScene(ctx, R, S, bloom, k, ox, oy, wpx, hpx, preview) {
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, wpx, hpx);
    var x0 = -ox * k, y0 = -oy * k, W = R.W * k, Hh = R.H * k;
    if (S.bg === 'color') { ctx.fillStyle = S.bgColor; ctx.fillRect(x0, y0, W, Hh); }
    else if (preview) {
      if (!CHECKER) { var c = canvas(20, 20), cc = c.getContext('2d'); cc.fillStyle = '#ffffff'; cc.fillRect(0, 0, 20, 20); cc.fillStyle = '#e9e4ee'; cc.fillRect(0, 0, 10, 10); cc.fillRect(10, 10, 10, 10); CHECKER = c; }
      ctx.fillStyle = ctx.createPattern(CHECKER, 'repeat'); ctx.fillRect(x0, y0, W, Hh);
    }
    var op = bloomOp(S), bl = S.bloom ? bloom : null;
    var glow = function () { ctx.save(); ctx.globalCompositeOperation = op; ctx.drawImage(bl.canvas, x0, y0, W, Hh); ctx.restore(); };
    if (bl && op === 'source-over') glow();
    if (S.aberration > 0) {
      ctx.save();
      ctx.globalCompositeOperation = S.aberrationBlend === 'multiply' ? 'multiply' : S.aberrationBlend === 'normal' ? 'source-over' : 'screen';
      ctx.globalAlpha = S.aberrationOpacity;
      [['#00ffff', -S.aberration], ['#ff0033', S.aberration]].forEach(function (a) {
        ctx.setTransform(k, 0, 0, k, (a[1] - ox) * k, -oy * k);
        drawArt(ctx, R, oy, oy + hpx / k, a[0]);
      });
      ctx.restore();
    }
    ctx.setTransform(k, 0, 0, k, -ox * k, -oy * k);
    drawArt(ctx, R, oy, oy + hpx / k);
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    if (bl && op !== 'source-over') glow();
  }

  root.ADSCENE = { drawArt: drawArt, bakeBloom: bakeBloom, drawScene: drawScene };
})(typeof self !== 'undefined' ? self : this);
