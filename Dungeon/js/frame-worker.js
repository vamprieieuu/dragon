/* ASCII Dungeon video: one frame per message, in parallel with the other workers (js/video.js).
   In: {id, buf (RGBA, transferred), w, h, Wpt, Hpt, s (settings), glyphs (only when they changed), render}.
   render: {k (px per pt), w, h, preview (checkerboard under transparent art), black (art over black),
            out: 'raw' (RGBA bytes) | 'bitmap' | 'jpeg' (a JPEG Blob plus a bitmap), thumb: {w, h} (a small bitmap too)}
   Out: {id, px, bmp, blob} or {id, error}. The engine and the drawing both run here, so the page only moves pixels. */
importScripts('engine.js', 'scene.js');
var glyphs = [];
onmessage = function (e) {
  var d = e.data;
  if (d.glyphs) glyphs = d.glyphs;
  frame(d).catch(function (err) { postMessage({ id: d.id, error: err.message || String(err) }); });
};
function frame(d) {
  var res = self.ASE.build(new ImageData(new Uint8ClampedArray(d.buf), d.w, d.h), d.Wpt, d.Hpt, d.s, glyphs);
  var r = d.render, S = d.s;
  var cv = new OffscreenCanvas(r.w, r.h), ctx = cv.getContext('2d', { willReadFrequently: r.cpu !== false });
  self.ADSCENE.drawScene(ctx, res, S, self.ADSCENE.bakeBloom(res, S), r.k, 0, 0, r.w, r.h, r.preview);
  if (r.black) {
    ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.globalCompositeOperation = 'destination-over';
    ctx.fillStyle = '#000'; ctx.fillRect(0, 0, r.w, r.h); ctx.globalCompositeOperation = 'source-over';
  }
  var out = { id: d.id }, moved = [];
  var thumb = r.thumb ? createImageBitmap(cv, { resizeWidth: r.thumb.w, resizeHeight: r.thumb.h, resizeQuality: 'medium' }) : Promise.resolve(null);
  return thumb.then(function (t) {
    if (t) { out.bmp = t; moved.push(t); }
    if (r.out === 'raw') { out.px = ctx.getImageData(0, 0, r.w, r.h).data.buffer; moved.push(out.px); return; }
    if (r.out === 'jpeg') return cv.convertToBlob({ type: 'image/jpeg', quality: 0.9 }).then(function (b) { out.blob = b; });
  }).then(function () {
    if (r.out !== 'raw' && !out.bmp) { out.bmp = cv.transferToImageBitmap(); moved.push(out.bmp); }
    postMessage(out, moved);
  });
}
