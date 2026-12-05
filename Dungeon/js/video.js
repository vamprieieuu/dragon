/* ASCII Dungeon video (standalone app only). The window runs ffmpeg (vectorcraft/window/Video.cs):
   frames come in as raw RGBA from /video/frame (scrubbing) and from decoders (/video/next), the engine runs
   on them in a pool of workers (js/frame-worker.js), and finished frames go to the encoder (/video/write).
   Play: cached frames play in real time with sound; the rest plays live, as fast as the engine allows.
   Preview: renders frames at the preview size into memory (like a RAM preview), then plays them.
   Export renders every frame again at the full output size. Settings are locked while anything renders. */
(function () {
  'use strict';
  var H = window.HOST, C = window.ADCORE, wv = window.chrome && window.chrome.webview;
  if (!H || !H.standalone || !C) return;
  var $ = function (id) { return document.getElementById(id); };
  var EXT = /\.(mp4|m4v|mov|mkv|webm|avi|mxf|wmv|flv|mpg|mpeg|ts|mts|m2ts|3gp)$/i;
  var RATES = [['source', 'Source'], ['60', '60'], ['50', '50'], ['30', '30'], ['29.97', '29.97'], ['25', '25'], ['24', '24'], ['23.976', '23.976'], ['15', '15'], ['12', '12'], ['8', '8']];
  var CACHE_MB = 1200;

  var V = null;   // {name, dir, w, h, srcFps, srcFrames, duration, audio, bitrate, ww, wh, pt, rate, n}
  var cur = 0, want = -1, busy = false, first = false;
  var job = null; // {kind: 'export' | 'preview' | 'live', cancel}
  var cache = { key: '', frames: [], bytes: 0, w: 0, h: 0 };
  var RATE = load('ad.videoRate', 'source');

  function load(k, d) { try { var v = localStorage.getItem(k); return v == null ? d : JSON.parse(v); } catch (e) { return d; } }
  function save(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch (e) {} }
  function esc(s) { return String(s).replace(/[&<>"]/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]; }); }
  function post(msg, objs) {
    if (!wv) throw new Error('video needs the ASCII Dungeon window');
    if (objs) wv.postMessageWithAdditionalObjects(JSON.stringify(msg), objs); else wv.postMessage(JSON.stringify(msg));
  }
  // one reply of the given type; progress messages of type+'-progress' go to onProgress
  function ask(msg, objs, onProgress) {
    return new Promise(function (res) {
      var on = function (e) {
        var m = e.data; if (typeof m === 'string') try { m = JSON.parse(m); } catch (x) { return; }
        if (!m) return;
        if (m.type === msg.type + '-progress') { if (onProgress) onProgress(m); return; }
        if (m.type !== msg.type) return;
        wv.removeEventListener('message', on); res(m);
      };
      wv.addEventListener('message', on);
      post(msg, objs);
    });
  }
  function get(url) {
    return fetch(url, { cache: 'no-store' }).then(function (r) {
      if (r.status === 204) return null;
      if (!r.ok) return r.text().then(function (t) { throw new Error(t || r.statusText); });
      return r.arrayBuffer();
    });
  }
  function sleep(ms) { return new Promise(function (r) { setTimeout(r, ms); }); }
  function fmtT(s) { var m = Math.floor(s / 60), r = s - m * 60; return (m < 10 ? '0' : '') + m + ':' + (r < 10 ? '0' : '') + r.toFixed(2); }
  function fmtDur(s) { s = Math.round(s); return Math.floor(s / 60) + ':' + (s % 60 < 10 ? '0' : '') + s % 60; }
  function fmtFps(f) { return Math.abs(f - Math.round(f)) < 0.01 ? String(Math.round(f)) : f.toFixed(3).replace(/0+$/, ''); }

  // ---------- modal (same card as the updater) ----------
  function modal(title, html, buttons) {
    $('modalTitle').textContent = title;
    $('modalBody').innerHTML = html;
    var bar = $('modalButtons'); bar.innerHTML = '';
    (buttons || [{ label: 'Close' }]).forEach(function (b) {
      var el = document.createElement('button'); el.className = 'pill' + (b.hot ? ' hot' : ''); el.textContent = b.label;
      el.onclick = function () { if (b.run) b.run(el); else closeModal(); };
      bar.appendChild(el);
    });
    $('modal').classList.remove('hidden');
  }
  function closeModal() { $('modal').classList.add('hidden'); }

  // ---------- open ----------
  function isVideo(f) { return /^video\//.test(f.type || '') || EXT.test(f.name || ''); }
  function open(file) {
    stopPlay();
    C.status('Opening ' + file.name + '…');
    ask({ type: 'video-open' }, [file]).then(function (m) {
      if (m.noFfmpeg) return offerFfmpeg(file);
      if (!m.ok) return C.status('Cannot open ' + file.name + ': ' + (m.error || 'unknown format'), 'err');
      // the engine samples a grid of cells: 1024 px on the long side is plenty and keeps frames quick to move
      var k = Math.min(1, 1024 / Math.max(m.w, m.h));
      V = { name: m.name, dir: m.dir, w: m.w, h: m.h, srcFps: m.fps, srcFrames: m.frames, duration: m.duration, audio: m.audio, bitrate: m.bitrate,
        ww: Math.max(1, Math.round(m.w * k)), wh: Math.max(1, Math.round(m.h * k)), pt: C.docSize(m.w, m.h) };
      setRate(RATE, true);
      first = true; AUDIO = null;
      bar(true);
      $('srcinfo').textContent = V.name + ' · ' + V.w + ' × ' + V.h + ' px · ' + fmtFps(V.srcFps) + ' fps · ' + fmtDur(V.duration) + (V.audio ? ' · audio' : '');
      show(0);
    }).catch(function (e) { C.status(e.message, 'err'); });
  }
  // the timeline's frame rate: export and preview use it
  function setRate(r, keepTime) {
    RATE = r; save('ad.videoRate', r);
    if (!V) return;
    var t = cur / (V.rate || 1);
    V.rate = r === 'source' ? V.srcFps : +r;
    V.n = r === 'source' && V.srcFrames > 0 ? V.srcFrames : Math.max(1, Math.round(V.duration * V.rate));
    $('vrate').value = r;
    $('vrate').options[0].textContent = 'Source · ' + fmtFps(V.srcFps) + ' fps';
    $('vscrub').max = V.n - 1;
    clearCache();
    cur = keepTime ? 0 : Math.min(V.n - 1, Math.round(t * V.rate));
    label();
  }
  function offerFfmpeg(file) {
    modal('Video needs ffmpeg', '<p>ASCII Dungeon reads and writes video with ffmpeg. It is normally installed with the app, but it is missing here.</p>' +
      '<p class="muted">About 90 MB from GitHub (BtbN/FFmpeg-Builds), downloaded once into the app\'s data folder.</p>', [
      { label: 'Download', hot: true, run: function () {
        modal('Getting ffmpeg', '<p class="muted" id="ffPhase">Downloading…</p><div class="dlbar"><i id="ffFill"></i></div><p class="dlnum" id="ffNum"></p>', []);
        ask({ type: 'video-ffmpeg' }, null, function (p) {
          if (p.phase === 'unpack') { $('ffPhase').textContent = 'Unpacking…'; $('ffFill').parentNode.classList.add('busy'); $('ffNum').textContent = ''; return; }
          if (p.total > 0) { $('ffFill').style.width = Math.round(p.got / p.total * 100) + '%'; $('ffNum').textContent = (p.got / 1048576).toFixed(1) + ' / ' + (p.total / 1048576).toFixed(1) + ' MB'; }
        }).then(function (m) {
          if (!m.ok) return modal('ffmpeg download failed', '<p>' + esc(m.error) + '</p>');
          closeModal(); open(file);
        });
      } },
      { label: 'Cancel' }]);
  }
  function close() { stopPlay(); fetch('video/stream/stop').catch(function () {}); V = null; clearCache(); bar(false); }

  // ---------- single frames (scrubbing) ----------
  function useFrame(buf, keep) {
    C.setFrame(new ImageData(new Uint8ClampedArray(buf), V.ww, V.wh), { w: V.pt.w, h: V.pt.h, doc: V.name, keep: keep });
  }
  // newest request wins: while a frame is on its way, only the last asked index is kept
  function show(i) {
    if (!V) return;
    want = Math.max(0, Math.min(V.n - 1, i));
    cur = want; label();
    if (busy) return;
    var n = want; want = -1; busy = true;
    get('video/frame?t=' + Math.max(0, (n - 0.2) / V.rate).toFixed(4) + '&w=' + V.ww + '&h=' + V.wh).then(function (buf) {
      busy = false;
      if (!V || job) return;
      if (buf) { useFrame(buf, !first); first = false; C.render(); }
      if (want >= 0) show(want);
    }).catch(function (e) { busy = false; C.status('Frame ' + (n + 1) + ': ' + e.message, 'err'); });
  }
  function label() {
    if (!V) return;
    $('vscrub').value = cur;
    if (!job || job.kind !== 'export' && job.kind !== 'preview') $('vtime').textContent = fmtT(cur / V.rate) + ' · ' + (cur + 1) + ' / ' + V.n;
  }

  // ---------- the worker pool ----------
  var POOL = null;
  function pool() {
    if (POOL) return POOL;
    var n = Math.max(2, Math.min(10, (navigator.hardwareConcurrency || 4) - 2));
    POOL = { n: n, free: [], queue: [], cb: {}, id: 0, gl: null, gver: 0 };
    for (var i = 0; i < n; i++) {
      var w = new Worker('js/frame-worker.js'); w.gver = -1;
      w.onmessage = (function (w) { return function (e) {
        var cb = POOL.cb[e.data.id]; delete POOL.cb[e.data.id];
        POOL.free.push(w); pump();
        if (e.data.error) cb.rej(new Error(e.data.error)); else cb.res(e.data);
      }; })(w);
      POOL.free.push(w);
    }
    return POOL;
  }
  function pump() {
    while (POOL.free.length && POOL.queue.length) {
      var w = POOL.free.shift(), t = POOL.queue.shift(), msg = t.msg;
      if (w.gver !== POOL.gver) { msg.glyphs = POOL.gl; w.gver = POOL.gver; }
      POOL.cb[msg.id] = t;
      w.postMessage(msg, [msg.buf]);
    }
  }
  // one frame through the engine with a job's frozen settings and glyphs
  function compute(buf, jb) {
    var P = pool();
    if (jb.glyphs !== P.gl) { P.gl = jb.glyphs; P.gver++; }
    return new Promise(function (res, rej) {
      P.queue.push({ res: res, rej: rej, msg: { id: ++P.id, buf: buf, w: V.ww, h: V.wh, Wpt: V.pt.w, Hpt: V.pt.h, s: jb.s, render: jb.render } });
      pump();
    });
  }
  // frames in order: next() gives raw frames (null at the end), sink(result, i) takes finished ones in the same order
  function runFrames(jb, next, sink) {
    var P = pool(), q = [], end = false, i = 0;
    var fill = function () {
      if (end || jb.cancel || q.length >= P.n + 2) return Promise.resolve();
      return next().then(function (buf) {
        if (!buf) { end = true; return; }
        if (jb.cancel) return;
        var idx = buf.idx;
        var p = compute(buf, jb).then(function (r) { r.idx = idx; return r; });
        p.catch(function () {}); // frames still queued when a job is cancelled
        q.push(p);
        return fill();
      });
    };
    var loop = function () {
      if (jb.cancel) return Promise.resolve();
      return fill().then(function () {
        if (!q.length || jb.cancel) return;
        return q.shift().then(function (res) { if (!jb.cancel) return sink(res, i++); }).then(loop);
      });
    };
    return loop();
  }
  // a job freezes the settings and the glyphs (waits for the font)
  function newJob(kind) {
    var tries = 0;
    var wait = function () {
      var gl = C.glyphs();
      if (gl) return Promise.resolve({ kind: kind, cancel: false, s: JSON.parse(JSON.stringify(C.settings())), glyphs: gl, key: settingsKey() });
      if (++tries > 100) return Promise.reject(new Error('the font did not load'));
      return sleep(100).then(wait);
    };
    return wait();
  }
  function settingsKey() { return JSON.stringify(C.settings()); }

  // ---------- lock ----------
  function lock(on, cancelLabel) {
    document.body.classList.toggle('vbusy', on);
    if (on && document.activeElement) document.activeElement.blur();
    $('vcancel').classList.toggle('hidden', !on);
    if (cancelLabel) $('vcancel').textContent = cancelLabel;
  }
  function progress(text, frac) {
    $('vtime').textContent = text;
    $('vprog').style.width = frac == null ? '0' : (Math.min(1, frac) * 100).toFixed(2) + '%';
  }

  // ---------- RAM preview ----------
  function clearCache() { cache = { key: '', frames: [], bytes: 0, w: 0, h: 0 }; drawCacheBar(); }
  function drawCacheBar() {
    var cv = $('vcache'); if (!cv) return;
    var W = cv.clientWidth || 300; if (cv.width !== W) cv.width = W;
    var c = cv.getContext('2d'); c.clearRect(0, 0, cv.width, cv.height);
    if (!V) return;
    c.fillStyle = '#39ff6a';
    var n = V.n, run = -1;
    for (var i = 0; i <= n; i++) {
      var has = i < n && cache.frames[i];
      if (has && run < 0) run = i;
      if (!has && run >= 0) { c.fillRect(Math.floor(run / n * W), 0, Math.max(1, Math.ceil((i - run) / n * W)), cv.height); run = -1; }
    }
  }
  function previewSize() {
    var wrap = $('previewWrap'), dpr = window.devicePixelRatio || 1;
    var k = Math.min((wrap.clientWidth - 24) / V.pt.w, (wrap.clientHeight - 24) / V.pt.h) * dpr;
    k = Math.min(k, 1920 / V.pt.w);
    return { k: k, w: Math.max(2, Math.round(V.pt.w * k)), h: Math.max(2, Math.round(V.pt.h * k)) };
  }
  // draws a frame (canvas or bitmap) into the preview, fitted and centred
  function blit(img, w, h) {
    var cv = $('preview'), ctx = cv.getContext('2d'), k = Math.min(cv.width / w, cv.height / h, (window.devicePixelRatio || 1) * 4);
    var dw = w * k, dh = h * k;
    ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.clearRect(0, 0, cv.width, cv.height);
    ctx.imageSmoothingQuality = 'high';
    ctx.drawImage(img, (cv.width - dw) / 2, (cv.height - dh) / 2, dw, dh);
  }
  function preview() {
    if (!V || job) return;
    stopPlay();
    var from = cur;
    newJob('preview').then(function (jb) {
      if (cache.key !== jb.key) clearCache();
      cache.key = jb.key;
      var sz = previewSize(); cache.w = sz.w; cache.h = sz.h;
      jb.render = { k: sz.k, w: sz.w, h: sz.h, preview: true, out: 'jpeg' };
      job = jb; lock(true, 'Stop');
      var t0 = performance.now(), done = 0, total = V.n - from;
      return get('video/stream/start?t=' + (from / V.rate).toFixed(4) + '&fps=' + V.rate + '&w=' + V.ww + '&h=' + V.wh).then(function () {
        return runFrames(jb, function () { return get('video/next?d=stream'); }, function (res, i) {
          var idx = from + i;
          blit(res.bmp, sz.w, sz.h); res.bmp.close();
          cur = idx; $('vscrub').value = idx;
          return Promise.resolve(res.blob).then(function (blob) {
            if (!cache.frames[idx]) { cache.frames[idx] = blob; cache.bytes += blob.size; }
            done++;
            var fps = done / ((performance.now() - t0) / 1000);
            progress('Preview ' + done + ' / ' + total + ' · ' + fps.toFixed(1) + ' fps', done / total);
            if (done % 4 === 0) drawCacheBar();
            if (cache.bytes > CACHE_MB * 1048576) { jb.cancel = true; jb.full = true; }
          });
        });
      }).then(function () {
        fetch('video/stream/stop').catch(function () {});
        var stopped = jb.cancel && !jb.full;
        job = null; lock(false); progress('', null); drawCacheBar();
        if (jb.full) C.status('Preview memory is full (' + CACHE_MB + ' MB): the rest plays live', 'err');
        cur = from; label();
        if (!stopped) play(); else show(cur);
      });
    }).catch(function (e) { job = null; lock(false); progress('', null); C.status('Preview: ' + e.message, 'err'); show(cur); });
  }

  // ---------- play ----------
  var AUDIO = null, actx = null, asrc = null;
  function audioBuffer() {
    if (!V.audio) return Promise.resolve(null);
    if (AUDIO) return AUDIO;
    actx = actx || new AudioContext();
    return (AUDIO = get('video/audio').then(function (b) { return b ? actx.decodeAudioData(b) : null; }).catch(function () { return null; }));
  }
  function cachedFrom(i) { var n = 0; while (i + n < V.n && cache.frames[i + n]) n++; return n; }
  function play() {
    if (!V || (job && job.kind !== 'live')) return;
    if (job || PLAY) return stopPlay();
    if (cur >= V.n - 1) cur = 0;
    if (cache.key === settingsKey() && cachedFrom(cur) > 1) playCached(); else playLive();
  }
  var PLAY = null; // cached playback: {raf, t0, from, to}
  function playCached() {
    var from = cur, to = from + cachedFrom(from), bitmaps = {}, loading = {};
    setPlayIcon(true);
    var p = PLAY = { stop: false };
    var getBmp = function (i) {
      if (bitmaps[i] || loading[i] || !cache.frames[i]) return;
      loading[i] = createImageBitmap(cache.frames[i]).then(function (b) { bitmaps[i] = b; delete loading[i]; });
    };
    audioBuffer().then(function (buf) {
      return actx && actx.state !== 'running' ? Promise.race([actx.resume(), sleep(300)]).then(function () { return buf; }) : buf;
    }).then(function (buf) {
      if (p.stop) return;
      // the sound is the clock when it runs; without sound (or if Windows keeps it suspended) the page clock
      var sound = function () { return buf && actx && actx.state === 'running'; };
      var clock = function () { return sound() ? actx.currentTime : performance.now() / 1000; };
      var start = function () {
        p.t0 = clock();
        if (sound()) { asrc = actx.createBufferSource(); asrc.buffer = buf; asrc.connect(actx.destination); asrc.start(0, from / V.rate); }
      };
      start();
      var last = -1;
      var tick = function () {
        if (p.stop) return;
        var now = clock(), idx = from + Math.floor((now - p.t0) * V.rate);
        if (idx >= to) {
          // loop the cached range, like a RAM preview
          if (asrc) try { asrc.stop(); } catch (e) {}
          Object.keys(bitmaps).forEach(function (k) { bitmaps[k].close(); delete bitmaps[k]; });
          start(); idx = from; last = -1;
        }
        for (var j = idx; j < Math.min(to, idx + 6); j++) getBmp(j);
        if (idx !== last && bitmaps[idx]) {
          blit(bitmaps[idx], cache.w, cache.h); last = idx; cur = idx; label();
          Object.keys(bitmaps).forEach(function (k) { if (+k < idx) { bitmaps[k].close(); delete bitmaps[k]; } });
        }
        p.raf = requestAnimationFrame(tick);
      };
      tick();
    });
  }
  // live: the engine renders from a stream decoder; frames that fall behind are skipped
  function playLive() {
    newJob('live').then(function (jb) {
      var sz = previewSize();
      jb.render = { k: sz.k, w: sz.w, h: sz.h, preview: true, out: 'bitmap' };
      job = jb; setPlayIcon(true);
      var from = cur, t0 = performance.now(), read = from;
      var wantAt = function () { return from + Math.floor((performance.now() - t0) / 1000 * V.rate); };
      return get('video/stream/start?t=' + (from / V.rate).toFixed(4) + '&fps=' + V.rate + '&w=' + V.ww + '&h=' + V.wh).then(function () {
        return runFrames(jb, function () {
          // settings may change while it plays: each frame takes the current ones
          var gl = C.glyphs(); if (gl) { jb.glyphs = gl; jb.s = JSON.parse(JSON.stringify(C.settings())); }
          var skip = Math.max(0, wantAt() - read), idx = read + skip; read = idx + 1;
          if (idx >= V.n) return Promise.resolve(null);
          return get('video/next?d=stream&skip=' + skip).then(function (b) { if (b) b.idx = idx; return b; });
        }, function (res) {
          // never ahead of the clock
          var ahead = (res.idx - from) / V.rate * 1000 - (performance.now() - t0);
          return (ahead > 0 ? sleep(Math.min(ahead, 250)) : Promise.resolve()).then(function () {
            if (jb.cancel) { res.bmp.close(); return; }
            blit(res.bmp, sz.w, sz.h); res.bmp.close();
            cur = res.idx; label();
          });
        });
      }).then(function () { fetch('video/stream/stop').catch(function () {}); job = null; setPlayIcon(false); show(cur); });
    }).catch(function (e) { job = null; setPlayIcon(false); C.status('Play: ' + e.message, 'err'); });
  }
  function stopPlay() {
    if (PLAY) { PLAY.stop = true; cancelAnimationFrame(PLAY.raf); PLAY = null; if (asrc) try { asrc.stop(); } catch (e) {} asrc = null; setPlayIcon(false); show(cur); }
    if (job && job.kind === 'live') job.cancel = true;
  }
  // transport icons on a 7 x 7 pixel grid, drawn like the skull and the torches
  var ICONS = {
    prev: ['X....X.', 'X...XX.', 'X..XXX.', 'X.XXXX.', 'X..XXX.', 'X...XX.', 'X....X.'],
    next: ['.X....X', '.XX...X', '.XXX..X', '.XXXX.X', '.XXX..X', '.XX...X', '.X....X'],
    play: ['.X.....', '.XX....', '.XXX...', '.XXXX..', '.XXX...', '.XX....', '.X.....'],
    pause: ['.XX.XX.', '.XX.XX.', '.XX.XX.', '.XX.XX.', '.XX.XX.', '.XX.XX.', '.XX.XX.']
  };
  function icon(name) {
    var rows = ICONS[name], r = '';
    rows.forEach(function (row, y) { for (var x = 0; x < row.length; x++) if (row[x] === 'X') r += '<rect x="' + x + '" y="' + y + '" width="1" height="1"/>'; });
    return '<svg viewBox="0 0 7 7" width="14" height="14" fill="currentColor" shape-rendering="crispEdges">' + r + '</svg>';
  }
  function setPlayIcon(on) { var b = $('vplay'); if (b) { b.innerHTML = icon(on ? 'pause' : 'play'); b.title = on ? 'Stop (Space)' : 'Play (Space)'; } }

  // ---------- timeline bar ----------
  function build() {
    var el = document.createElement('div'); el.id = 'vbar'; el.className = 'hidden';
    el.innerHTML = '<button id="vprev" class="pill small icon" title="Previous frame (←)">' + icon('prev') + '</button>' +
      '<button id="vplay" class="pill small icon" title="Play (Space)">' + icon('play') + '</button>' +
      '<button id="vnext" class="pill small icon" title="Next frame (→)">' + icon('next') + '</button>' +
      '<button id="vprev2" class="pill small" title="Render a preview from here and play it in real time (P)">Preview</button>' +
      '<div id="vtrack"><canvas id="vcache" height="3"></canvas><i id="vprog"></i><input id="vscrub" type="range" min="0" max="0" step="1" value="0"></div>' +
      '<span id="vtime" class="info"></span>' +
      '<select id="vrate" class="pill small" title="Frame rate of the preview and the export">' + RATES.map(function (r) { return '<option value="' + r[0] + '">' + r[1] + ' fps</option>'; }).join('') + '</select>' +
      '<button id="vcancel" class="pill small hot hidden">Cancel</button>';
    $('statusbar').before(el);
    var keys = document.createElement('span'); keys.id = 'vkeys'; keys.className = 'hidden';
    keys.textContent = 'space play · ← → frame · P preview · C before / after · esc cancel';
    $('statusbar').appendChild(keys);
    $('vprev').onclick = function () { stopPlay(); show(cur - 1); };
    $('vnext').onclick = function () { stopPlay(); show(cur + 1); };
    $('vplay').onclick = play;
    $('vprev2').onclick = preview;
    $('vcancel').onclick = function () { if (job) { job.cancel = true; $('vcancel').textContent = 'Stopping…'; } };
    $('vscrub').addEventListener('input', function () { stopPlay(); show(+this.value); });
    $('vrate').onchange = function () { stopPlay(); setRate(this.value); show(cur); };
    var ex = document.createElement('button'); ex.id = 'vexport'; ex.className = 'pill hot hidden'; ex.textContent = 'Export video'; ex.onclick = exportDialog;
    $('grab').after(ex);
    window.addEventListener('resize', drawCacheBar);
    document.addEventListener('keydown', function (e) {
      if (!V || !$('modal').classList.contains('hidden')) return;
      if (e.key === 'Escape' && job && job.kind !== 'live') { job.cancel = true; return; }
      var t = (document.activeElement || {}).tagName;
      if (/^(INPUT|SELECT|TEXTAREA)$/.test(t) && document.activeElement.id !== 'vscrub') return;
      if (e.key === ' ') { e.preventDefault(); play(); }
      else if (job && job.kind !== 'live') return;
      else if ((e.key === 'p' || e.key === 'P') && !e.ctrlKey) preview();
      else if (e.key === 'ArrowLeft' && document.activeElement.id !== 'vscrub') { stopPlay(); show(cur - 1); }
      else if (e.key === 'ArrowRight' && document.activeElement.id !== 'vscrub') { stopPlay(); show(cur + 1); }
    });
  }
  function bar(on) {
    $('vbar').classList.toggle('hidden', !on);
    $('vexport').classList.toggle('hidden', !on);
    $('vkeys').classList.toggle('hidden', !on);
    $('apply').textContent = on ? 'Frame SVG' : 'Save SVG';
    var png = $('apply').nextElementSibling; if (png) png.textContent = on ? 'Frame PNG' : 'Save PNG';
    if (C.toolbar) C.toolbar(); // with a video, Export video is the red one
    drawCacheBar();
  }

  // ---------- export ----------
  var LAST = load('ad.videoExport', {});
  var FORMATS = [['h264', 'MP4 · H.264'], ['h265', 'MP4 · H.265 (HEVC)'], ['png', 'PNG sequence (alpha)'], ['exr', 'EXR sequence (linear, alpha)']];
  var QUALITY = [['low', 'Low'], ['medium', 'Medium'], ['high', 'High'], ['source', 'Source']];
  function even(n) { return Math.max(2, Math.round(n / 2) * 2); }
  // Low: 720p, Medium: 1080p, High and Source: the video's own size (never upscaled)
  function outSize(q) {
    var short = Math.min(V.w, V.h), cap = q === 'low' ? 720 : q === 'medium' ? 1080 : 1e9, k = Math.min(1, cap / short);
    return { w: even(V.w * k), h: even(V.h * k) };
  }
  function qualityNote(fmt, q) {
    var o = outSize(q), size = o.w + ' × ' + o.h;
    if (fmt === 'png' || fmt === 'exr') return size + (fmt === 'exr' ? ', half float, ZIP' : '');
    if (q === 'source') return size + ', ' + (V.bitrate > 0 ? 'the source bitrate (' + (V.bitrate / 1e6).toFixed(1) + ' Mbit/s)' : 'near lossless');
    return size + ', ' + { low: 'small file', medium: 'balanced', high: 'high bitrate' }[q];
  }
  function sel(id, opts, val) {
    return '<select id="' + id + '" class="pill grow">' + opts.map(function (o) { return '<option value="' + o[0] + '"' + (o[0] === val ? ' selected' : '') + '>' + o[1] + '</option>'; }).join('') + '</select>';
  }
  function exportDialog() {
    if (!V || job) return;
    stopPlay();
    var S = C.settings(), flicker = /^(floyd|atkinson|stucki|sierraLite|white)$/.test(S.engine === 'pixel' ? S.pxAlgo : S.engine === 'dither' ? S.algo : S.dither) || S.jitter > 0 || S.glitch > 0;
    var dir = LAST.dir || V.dir, rates = RATES.map(function (r) { return [r[0], r[0] === 'source' ? 'Source · ' + fmtFps(V.srcFps) + ' fps' : r[1] + ' fps']; });
    modal('Export video', '<div class="vform">' +
      '<div class="row"><label>Format</label>' + sel('vxFormat', FORMATS, LAST.format || 'h264') + '</div>' +
      '<div class="row"><label>Quality</label>' + sel('vxQuality', QUALITY, LAST.quality || 'high') + '</div>' +
      '<div class="row"><label></label><span id="vxNote" class="info"></span></div>' +
      '<div class="row"><label>Frame rate</label>' + sel('vxRate', rates, RATE) + '</div>' +
      '<div class="row" id="vxAudioRow"><label>Audio</label><input id="vxAudio" type="checkbox"' + (LAST.audio === false ? '' : ' checked') + '><span class="info" id="vxAudioNote"></span></div>' +
      '<div class="row"><label>Save to</label><span id="vxDir" class="info grow" title=""></span><button id="vxBrowse" class="pill small">Browse</button></div>' +
      '<div class="row"><label>Name</label><input id="vxName" type="text" class="grow" spellcheck="false"></div>' +
      '</div>' +
      '<p class="muted" id="vxFrames"></p>' +
      (flicker ? '<div class="row note">⚠ Error diffusion, white noise, jitter and glitch change from frame to frame and flicker in motion. Bayer, halftone and blue noise stay steady.</div>' : ''), [
      { label: 'Export', hot: true, run: function () {
        var o = { format: $('vxFormat').value, quality: $('vxQuality').value, audio: $('vxAudio').checked, dir: dir, name: $('vxName').value.trim() };
        if (!o.name) return $('vxName').focus();
        runExport(o);
      } },
      { label: 'Cancel' }]);
    $('vxName').value = C.saveName('x').replace(/\.x$/, '');
    var setDir = function (d) { dir = d; $('vxDir').textContent = d; $('vxDir').title = d; };
    setDir(dir);
    $('vxBrowse').onclick = function () { ask({ type: 'video-folder', start: dir }).then(function (m) { if (m.path) setDir(m.path); }); };
    var upd = function () {
      var f = $('vxFormat').value, seq = f === 'png' || f === 'exr';
      $('vxNote').textContent = qualityNote(f, $('vxQuality').value);
      $('vxAudioRow').classList.toggle('hidden', seq);
      $('vxAudio').disabled = !V.audio; $('vxAudioNote').textContent = V.audio ? 'from the source' : 'the source has none';
      $('vxFrames').textContent = V.n + ' frames at ' + fmtFps(V.rate) + ' fps. ' + (seq ? 'The frames go into a new folder with this name. ' : '') +
        'Every frame is rendered again at full size with the current settings.';
    };
    $('vxFormat').onchange = upd; $('vxQuality').onchange = upd;
    $('vxRate').onchange = function () { setRate(this.value); show(cur); upd(); };
    upd();
  }

  // the frame ring (shared memory, see Video.cs): the window posts the slots when an export starts
  var RING = { bufs: [], free: [], wait: null, error: null };
  function ringReset() {
    RING.bufs.forEach(function (b) { try { wv.releaseBuffer(b); } catch (e) {} });
    RING = { bufs: [], free: [], wait: null, error: null };
  }
  function ringWake() { var w = RING.wait; RING.wait = null; if (w) w(); }
  function ringSlot() { return RING.free.length ? Promise.resolve(RING.free.shift()) : new Promise(function (r) { RING.wait = r; }).then(ringSlot); }
  function ringIdle() { return RING.free.length >= RING.bufs.length && RING.bufs.length ? Promise.resolve() : new Promise(function (r) { RING.wait = r; }).then(ringIdle); }
  if (wv) {
    wv.addEventListener('sharedbufferreceived', function (e) {
      var d = e.additionalData; if (!d || d.type !== 'video-slot') return;
      RING.bufs[d.slot] = e.getBuffer(); RING.free.push(d.slot); ringWake();
    });
    wv.addEventListener('message', function (e) {
      var m = e.data; if (typeof m === 'string') try { m = JSON.parse(m); } catch (x) { return; }
      if (!m || m.type !== 'video-slot-free') return;
      if (m.error) RING.error = m.error;
      RING.free.push(m.slot); ringWake();
    });
  }

  function runExport(o) {
    LAST = o; save('ad.videoExport', o);
    var size = outSize(o.quality), seq = o.format === 'png' || o.format === 'exr';
    closeModal();
    newJob('export').then(function (jb) {
      ringReset();
      return ask({ type: 'video-export', format: o.format, quality: o.quality, w: size.w, h: size.h, ww: V.ww, wh: V.wh, fps: V.rate, audio: o.audio && V.audio, dir: o.dir, name: o.name }).then(function (m) {
        if (!m.ok) return modal('Export failed', '<p>' + esc(m.error) + '</p>');
        var ps = previewSize(), tk = Math.min(1, ps.w / size.w);
        jb.render = { k: size.w / V.pt.w, w: size.w, h: size.h, preview: false, black: !seq && jb.s.bg !== 'color', out: 'raw',
          thumb: { w: Math.max(2, Math.round(size.w * tk)), h: Math.max(2, Math.round(size.h * tk)) } };
        job = jb; lock(true, 'Cancel');
        var t0 = performance.now(), n = 0;
        return runFrames(jb, function () { return get('video/next?d=export'); }, function (res, i) {
          // a movie has no alpha: the worker puts the art over black (render.black)
          blit(res.bmp, res.bmp.width, res.bmp.height); res.bmp.close();
          return ringSlot().then(function (slot) {
            if (RING.error) throw new Error(RING.error);
            new Uint8Array(RING.bufs[slot]).set(new Uint8Array(res.px));
            post({ type: 'video-frame', slot: slot });
            n++; cur = Math.min(V.n - 1, i); $('vscrub').value = cur;
            var dt = (performance.now() - t0) / 1000, fps = n / dt, left = (V.n - n) / Math.max(fps, 0.001);
            progress('Export ' + n + ' / ' + V.n + ' · ' + fps.toFixed(1) + ' fps' + (n > 3 ? ' · ' + fmtDur(left) + ' left' : ''), n / V.n);
          });
        }).then(function () {
          if (jb.cancel) {
            job = null; lock(false); progress('', null);
            return ask({ type: 'video-cancel' }).then(function () {
              ringReset(); show(cur);
              setTimeout(function () { C.status('Export cancelled, nothing was saved', 'err'); }, 900); // after the frame repaints
            });
          }
          progress('Finishing…', 1);
          // every frame has to be in the encoder before it is closed
          return ringIdle().then(function () {
            if (RING.error) throw new Error(RING.error);
            return fetch('video/finish', { cache: 'no-store' });
          }).then(function (r) { return r.json(); }).then(function (f) {
            ringReset();
            job = null; lock(false); progress('', null);
            var secs = (performance.now() - t0) / 1000;
            if (!f.ok) return modal('Export failed', '<p>' + esc(f.error || 'the encoder failed') + '</p>');
            C.status('Video saved: ' + f.path, 'ok');
            modal('Video saved', '<p>' + n + ' frames, ' + size.w + ' × ' + size.h + ', ' + fmtFps(V.rate) + ' fps' + (seq ? ', in the folder:' : ':') + '</p><p><code>' + esc(f.path) + '</code></p>' +
              '<p class="muted">Took ' + fmtDur(secs) + ' (' + (n / secs).toFixed(1) + ' frames a second).</p>',
              [{ label: 'Show in folder', run: function () { post({ type: 'video-reveal', path: f.path }); closeModal(); } }, { label: 'Close' }]);
            show(cur);
          });
        });
      });
    }).catch(function (e) {
      var wasJob = job; job = null; lock(false); progress('', null);
      if (wasJob) ask({ type: 'video-cancel' }).then(ringReset);
      modal('Export failed', '<p>' + esc(e.message) + '</p>'); show(cur);
    });
  }

  build();
  window.ADVIDEO = {
    isVideo: isVideo, open: open, close: close,
    busy: function () { return !!job && job.kind !== 'live'; },
    // settings changed: a preview made with other settings no longer matches
    changed: function () { if (cache.frames.length && !job && cache.key !== settingsKey()) clearCache(); }
  };
})();
