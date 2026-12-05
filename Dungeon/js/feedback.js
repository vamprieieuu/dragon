/* ASCII Dungeon feedback: Report a bug / Suggest a feature. The text goes to a GitHub issue in the public releases
   repo, prefilled; the person posts it with their own account. A bug report adds the version, Windows, the settings
   that differ from the defaults and the error log (js/errors.js plus the window's log). A prefilled issue takes text
   only, so a screenshot goes to the clipboard and is pasted into the issue with Ctrl+V. */
(function () {
  'use strict';
  var H = window.HOST, C = window.ADCORE, $ = function (id) { return document.getElementById(id); };
  var wv = window.chrome && window.chrome.webview; // the ASCII Dungeon window (App, VectorCraft): capture and log
  if (!H || !$('fbOpen')) return;
  var INFO = { version: '?', repo: '4ebass-cmyk/ascii-dungeon-releases' };
  H.readText('version.json').then(function (t) { var v = JSON.parse(t); INFO.version = v.version; if (v.releasesRepo) INFO.repo = v.releasesRepo; }).catch(function () {});

  var KIND = {
    bug: { title: 'Report a bug', label: 'bug', prompt: 'What went wrong? What did you do just before it?', ph: 'I pressed Export video and…', prefix: 'Bug: ' },
    idea: { title: 'Suggest a feature', label: 'enhancement', prompt: 'What would you like ASCII Dungeon to do?', ph: 'It would help me if…', prefix: 'Idea: ' }
  };
  var shot = null; // {blob, bytes, url}

  function esc(s) { return String(s).replace(/[&<>"]/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]; }); }
  function edition() { return H.edition === 'standalone' ? 'App' : H.edition === 'vectorcraft' ? 'Plugin for VectorCraft' : 'Plugin for Illustrator'; }
  function windows() { var m = navigator.userAgent.match(/Windows NT [\d.]+/); return m ? m[0] : navigator.platform; }
  // one reply from the window, or null after a while
  function askWindow(type, ms) {
    if (!wv) return Promise.resolve(null);
    return new Promise(function (res) {
      var t = setTimeout(function () { wv.removeEventListener('message', on); res(null); }, ms || 3000);
      var on = function (e) {
        var m = e.data; if (typeof m === 'string') try { m = JSON.parse(m); } catch (x) { return; }
        if (!m || m.type !== type) return;
        clearTimeout(t); wv.removeEventListener('message', on); res(m);
      };
      wv.addEventListener('message', on);
      wv.postMessage(JSON.stringify({ type: type }));
    });
  }
  // only what differs from the defaults keeps the report short
  function changed() {
    if (!C || !C.settings) return {};
    var S = C.settings(), D = C.defaults ? C.defaults() : {}, out = {};
    Object.keys(S).forEach(function (k) { if (JSON.stringify(S[k]) !== JSON.stringify(D[k])) out[k] = typeof S[k] === 'number' ? Math.round(S[k] * 1e4) / 1e4 : S[k]; });
    return out;
  }
  // the page's errors and the window's log, newest last, cut from the front to fit a link
  function errorLog() {
    var page = window.ADERRORS ? window.ADERRORS.text() : '';
    return askWindow('log-tail', 1500).then(function (m) {
      var all = [page, m && m.text].filter(Boolean).join('\n');
      return all.length > 2500 ? '…' + all.slice(-2500) : all;
    });
  }
  function details(kind, log) {
    var lines = ['ASCII Dungeon ' + INFO.version + ' · ' + edition() + ' · ' + windows()];
    if (kind === 'bug') {
      lines.push('Settings: ' + JSON.stringify(changed()));
      var st = ($('status') || {}).textContent, src = ($('srcinfo') || {}).textContent;
      if (src && C && C.source && C.source()) lines.push('Source: ' + src);
      if (st) lines.push('Last message: ' + st);
    }
    var out = lines.join('\n');
    if (kind === 'bug') out += '\n\n<details><summary>Error log</summary>\n\n```\n' + (log || 'no errors recorded') + '\n```\n</details>';
    return out;
  }
  function title(kind, text) {
    var first = text.trim().split('\n')[0].replace(/\s+/g, ' ');
    return KIND[kind].prefix + (first.length > 70 ? first.slice(0, 67) + '…' : first);
  }

  // ---------- screenshot ----------
  function setShot(blob) {
    if (shot) URL.revokeObjectURL(shot.url);
    shot = null;
    if (!blob) return Promise.resolve(showShot());
    return blob.arrayBuffer().then(function (ab) { shot = { blob: blob, bytes: new Uint8Array(ab), url: URL.createObjectURL(blob) }; showShot(); });
  }
  function showShot() {
    var box = $('fbShot'); if (!box) return;
    box.innerHTML = shot ? '<img src="' + shot.url + '" alt=""><button id="fbShotX" class="pill small" title="Remove the screenshot">✕</button>' : '';
    box.classList.toggle('hidden', !shot);
    if (shot) $('fbShotX').onclick = function () { setShot(null); };
  }
  // the window as it is under this dialog (the ASCII Dungeon window), or the preview canvas (Illustrator)
  function capture() {
    var modal = $('modal'); modal.classList.add('hidden');
    var frame = function () { return new Promise(function (r) { requestAnimationFrame(function () { requestAnimationFrame(r); }); }); };
    var take = wv ? frame().then(function () { return askWindow('capture', 5000); }).then(function (m) {
      if (!m || !m.png) throw new Error(m && m.error || 'the window gave no picture');
      var bin = atob(m.png), b = new Uint8Array(bin.length); for (var i = 0; i < bin.length; i++) b[i] = bin.charCodeAt(i);
      return new Blob([b], { type: 'image/png' });
    }) : frame().then(function () { return new Promise(function (r) { $('preview').toBlob(r, 'image/png'); }); });
    return take.then(function (blob) { modal.classList.remove('hidden'); return setShot(blob); },
      function (e) { modal.classList.remove('hidden'); $('fbMsg').textContent = 'Capture failed: ' + e.message; });
  }
  var picker = null;
  function choose() {
    if (!picker) {
      picker = document.createElement('input'); picker.type = 'file'; picker.accept = 'image/png,image/jpeg,image/webp,image/gif'; picker.style.display = 'none';
      picker.onchange = function () { var f = picker.files[0]; picker.value = ''; if (f) setShot(f); };
      document.body.appendChild(picker);
    }
    picker.click();
  }
  function copyShot() {
    if (!shot) return Promise.resolve();
    if (H.copyImage) return H.copyImage(shot.bytes);
    if (wv) {
      // the window copies it through Windows (the page's clipboard API would ask for permission)
      var bin = ''; for (var i = 0; i < shot.bytes.length; i += 32768) bin += String.fromCharCode.apply(null, shot.bytes.subarray(i, i + 32768));
      return new Promise(function (res, rej) {
        var on = function (e) { var m = e.data; if (typeof m === 'string') try { m = JSON.parse(m); } catch (x) { return; } if (!m || m.type !== 'copy-image') return; wv.removeEventListener('message', on); if (m.ok) res(); else rej(new Error(m.error || 'copy failed')); };
        wv.addEventListener('message', on);
        wv.postMessage(JSON.stringify({ type: 'copy-image', png: btoa(bin) }));
      });
    }
    var png = shot.blob.type === 'image/png' ? Promise.resolve(shot.blob) : createImageBitmap(shot.blob).then(function (bmp) {
      var c = document.createElement('canvas'); c.width = bmp.width; c.height = bmp.height; c.getContext('2d').drawImage(bmp, 0, 0);
      return new Promise(function (r) { c.toBlob(r, 'image/png'); });
    });
    return png.then(function (b) { return navigator.clipboard.write([new ClipboardItem({ 'image/png': b })]); });
  }

  // ---------- the dialog ----------
  function open(kind) {
    var k = KIND[kind];
    setShot(null);
    $('modalTitle').textContent = k.title;
    $('modalBody').innerHTML = '<p>' + esc(k.prompt) + '</p>' +
      '<textarea id="fbText" class="fbtext" rows="6" spellcheck="true" placeholder="' + esc(k.ph) + '"></textarea>' +
      '<div class="row"><label class="fbcheck"><input id="fbInfo" type="checkbox" checked> Add version, Windows' + (kind === 'bug' ? ', my settings and the error log' : '') + '</label></div>' +
      '<div class="row fbshotrow"><span class="info">Screenshot</span><button id="fbCap" class="pill small">' + (wv ? 'Capture window' : 'Capture preview') + '</button>' +
      '<button id="fbPick" class="pill small">Choose image…</button></div>' +
      '<div id="fbShot" class="fbshot hidden"></div>' +
      '<p class="muted">GitHub opens a new issue with this text, ready to post (you need a GitHub account). A screenshot goes to the clipboard: paste it into the issue with Ctrl+V. No account? Copy text and send it to the developer.</p>' +
      '<p class="muted" id="fbMsg"></p>';
    $('fbCap').onclick = capture; $('fbPick').onclick = choose;
    var bar = $('modalButtons'); bar.innerHTML = '';
    var add = function (label, hot, run) { var el = document.createElement('button'); el.className = 'pill' + (hot ? ' hot' : ''); el.textContent = label; el.onclick = run; bar.appendChild(el); return el; };
    var close = function () { $('modal').classList.add('hidden'); setShot(null); };
    var compose = function () {
      var text = $('fbText').value;
      if (!text.trim()) { $('fbMsg').textContent = 'Write a few words first.'; $('fbText').focus(); return null; }
      var info = $('fbInfo').checked;
      return (info && kind === 'bug' ? errorLog() : Promise.resolve('')).then(function (log) {
        return { title: title(kind, text), body: text.trim() + (info ? '\n\n---\n' + details(kind, log) : '') };
      });
    };
    add('GitHub', true, function () {
      var c = compose(); if (!c) return;
      c.then(function (r) {
        var hadShot = !!shot;
        return copyShot().then(function () { return true; }, function () { return false; }).then(function (copied) {
          H.openUrl('https://github.com/' + INFO.repo + '/issues/new?labels=' + k.label + '&title=' + encodeURIComponent(r.title) + '&body=' + encodeURIComponent(r.body));
          var note = !hadShot ? '' : copied ? '<p>The screenshot is on the clipboard: click into the issue text and press <b>Ctrl+V</b>.</p>' :
            '<p>The screenshot could not be copied. Drag the image file into the issue instead.</p>';
          $('modalBody').innerHTML = '<p>The issue opened in your browser. Press <b>Create</b> there to send it.</p>' + note + '<p class="muted">Thank you. Every report is read.</p>';
          bar.innerHTML = ''; add('Close', false, close);
        });
      });
    });
    add('Copy text', false, function () {
      var c = compose(); if (!c) return;
      c.then(function (r) {
        var full = r.title + '\n\n' + r.body;
        return (H.copyText ? H.copyText(full) : navigator.clipboard.writeText(full)).then(function () {
          $('fbMsg').textContent = 'Copied. Send it to the developer' + (shot ? ' together with the screenshot.' : '.');
        });
      }).catch(function () { $('fbMsg').textContent = 'The clipboard is not available here.'; });
    });
    add('Cancel', false, close);
    $('modal').classList.remove('hidden');
    $('fbText').focus();
  }

  // the Feedback button in the header: pick bug or idea first
  $('fbOpen').onclick = function () {
    $('modalTitle').textContent = 'Feedback';
    $('modalBody').innerHTML = '<p>Found something broken, or missing something? It goes straight to the developer.</p>' +
      '<div class="fbchoice"><button id="fbBug" class="pill hot">Report a bug</button><button id="fbIdea" class="pill">Suggest a feature</button></div>';
    var bar = $('modalButtons'); bar.innerHTML = '';
    var c = document.createElement('button'); c.className = 'pill'; c.textContent = 'Cancel'; c.onclick = function () { $('modal').classList.add('hidden'); }; bar.appendChild(c);
    $('fbBug').onclick = function () { open('bug'); };
    $('fbIdea').onclick = function () { open('idea'); };
    $('modal').classList.remove('hidden');
  };
})();
