/* ASCII Dungeon host adapter: Adobe Illustrator (CEP panel with Node). */
(function () {
  'use strict';
  var fs = require('fs'), path = require('path'), os = require('os');
  var EXT = decodeURIComponent(location.pathname.replace(/^\/(\w:)/, '$1')).replace(/\/index\.html$/, '');
  var opentype = require(path.join(EXT, 'lib', 'opentype.min.js'));
  var TMP = path.join(os.tmpdir(), 'ascii-dungeon'); try { fs.mkdirSync(TMP, { recursive: true }); } catch (e) {}

  function evalHost(script) {
    return new Promise(function (res, rej) {
      if (!window.__adobe_cep__) return rej(new Error('No connection to Illustrator'));
      window.__adobe_cep__.evalScript(script, function (r) {
        try { var o = JSON.parse(r); if (o.ok) res(o); else rej(new Error(o.error)); } catch (e) { rej(new Error(String(r))); }
      });
    });
  }
  function q(s) { return JSON.stringify(String(s).replace(/\\/g, '/')); }
  // Illustrator keeps the first loaded host.jsx until it restarts; reload it so an updated panel
  // never runs old host code
  if (window.__adobe_cep__) window.__adobe_cep__.evalScript('$.evalFile(new File(' + q(path.join(EXT, 'jsx', 'host.jsx')) + '))', function () {});
  function toAB(buf) { return buf.buffer.slice(buf.byteOffset, buf.byteOffset + buf.byteLength); }
  function first(o) { for (var k in o) return o[k]; return ''; }

  window.HOST = {
    name: 'Illustrator',
    edition: 'illustrator',
    readText: function (p) { return Promise.resolve(fs.readFileSync(path.join(EXT, p), 'utf8')); },
    openUrl: function (u) { if (window.cep && window.cep.util) window.cep.util.openURLInDefaultBrowser(u); else window.open(u); },
    // Download from GitHub (following redirects, reporting progress). A setup exe is started as it is;
    // a release zip is unpacked and its install.ps1 runs quietly into this extension's folder, after
    // which the updater reloads the panel.
    quietUpdate: true,
    update: function (url, name, onProgress) {
      var https = require('https'), cp = require('child_process'), file = path.join(TMP, name.replace(/[^\w.-]/g, '_'));
      var psq = function (s) { return "'" + String(s).replace(/'/g, "''") + "'"; };
      var zip = /\.zip$/i.test(file);
      try { if (zip && fs.lstatSync(EXT).isSymbolicLink()) return Promise.reject(new Error('this is a development copy linked to the source: update it with git')); } catch (e) {}
      return new Promise(function (res, rej) {
        (function get(u, hops) {
          if (!/^https:\/\/([a-z0-9-]+\.)*(github\.com|githubusercontent\.com)\//i.test(u)) return rej(new Error('unexpected download host'));
          https.get(u, { headers: { 'User-Agent': 'ascii-dungeon' } }, function (r) {
            if (r.statusCode >= 300 && r.statusCode < 400 && r.headers.location && hops < 6) { r.resume(); return get(r.headers.location, hops + 1); }
            if (r.statusCode !== 200) { r.resume(); return rej(new Error('download failed (' + r.statusCode + ')')); }
            var total = +r.headers['content-length'] || 0, got = 0, last = 0;
            r.on('data', function (c) { got += c.length; if (onProgress && Date.now() - last > 100) { last = Date.now(); onProgress('download', got, total); } });
            var out = fs.createWriteStream(file); r.pipe(out);
            out.on('finish', function () { out.close(function () { if (onProgress) onProgress('download', got, total); res(); }); });
            out.on('error', rej);
          }).on('error', rej);
        })(url, 0);
      }).then(function () {
        if (!zip) { cp.spawn(file, [], { detached: true, stdio: 'ignore' }).unref(); return file; }
        if (onProgress) onProgress('install');
        var dir = path.join(TMP, 'update');
        var cmd = 'Remove-Item -LiteralPath ' + psq(dir) + ' -Recurse -Force -ErrorAction SilentlyContinue; Expand-Archive -LiteralPath ' + psq(file) + ' -DestinationPath ' + psq(dir) + ' -Force; ' +
          '& (Join-Path ' + psq(dir) + " 'install.ps1') -Quiet -Target " + psq(EXT);
        return new Promise(function (res, rej) {
          cp.execFile('powershell.exe', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-Command', cmd], { windowsHide: true }, function (e, out, err) {
            if (e) rej(new Error(((out || '') + ' ' + (err || '')).trim().split('\n').pop() || e.message)); else res(file);
          });
        });
      });
    },
    anchors: 'rect',
    opentype: opentype,

    // cb(list) is called at once with file names, then again with real family names
    listFonts: function (cb) {
      var bundled = [], sys = [];
      try {
        fs.readdirSync(path.join(EXT, 'fonts')).forEach(function (f) {
          if (/\.(ttf|otf)$/i.test(f)) bundled.push({ id: 'bundled:' + f, file: path.join(EXT, 'fonts', f), base: f.toLowerCase(), name: f.replace(/\.\w+$/, '') + ' (bundled)' });
        });
      } catch (e) {}
      bundled.sort(function (a, b) { return /Unifraktur/.test(a.id) ? -1 : /Unifraktur/.test(b.id) ? 1 : 0; });
      [path.join(process.env.WINDIR || 'C:\\Windows', 'Fonts'), path.join(process.env.LOCALAPPDATA || '', 'Microsoft', 'Windows', 'Fonts')].forEach(function (d) {
        try { fs.readdirSync(d).forEach(function (f) { if (/\.(ttf|otf)$/i.test(f)) sys.push({ id: path.join(d, f), file: path.join(d, f), base: f.toLowerCase(), name: f.replace(/\.\w+$/, '') }); }); } catch (e) {}
      });
      sys.sort(function (a, b) { return a.name.toLowerCase() < b.name.toLowerCase() ? -1 : 1; });
      var all = bundled.concat(sys);
      cb(all);
      // every font is parsed once: its real name (bundled ones keep theirs) and the character sets it can draw
      var i = 0;
      (function step() {
        var end = Math.min(all.length, i + 6);
        for (; i < end; i++) {
          var f = all[i];
          try {
            if (fs.statSync(f.file).size > 12e6) continue;
            var font = opentype.parse(toAB(fs.readFileSync(f.file))), n = font.names;
            if (!/^bundled:/.test(f.id)) f.name = (n.fullName && (n.fullName.en || first(n.fullName))) || f.name;
            f.cover = window.ASE.fontCovers(font);
          } catch (e) { f.bad = true; }
        }
        if (i < all.length) setTimeout(step, 15); else cb(all);
      })();
    },

    readFont: function (font) { return Promise.resolve(toAB(fs.readFileSync(font.file))); },

    grab: function () {
      var png = path.join(TMP, 'grab-' + Date.now() + '.png');
      return evalHost('asGrab(' + q(png) + ', 1600)').then(function (o) {
        var buf = fs.readFileSync(png);
        try { fs.unlinkSync(png); } catch (e) {}
        return { blob: new Blob([buf], { type: 'image/png' }), bounds: o.bounds, w: o.w, h: o.h, doc: o.doc };
      });
    },

    // svg already contains the background; bloom handled by host.jsx
    apply: function (o) {
      var file = path.join(TMP, 'out-' + Date.now() + '.svg');
      fs.writeFileSync(file, o.svg);
      var bloom = o.bloom ? [o.bloom.radius, o.bloom.intensity, o.bloom.blend].join(',') : '', png = '';
      if (o.bloom && o.bloom.png) { png = path.join(TMP, 'bloom-' + Date.now() + '.png'); fs.writeFileSync(png, Buffer.from(o.bloom.png, 'base64')); }
      var txt = '';
      if (o.text) { txt = path.join(TMP, 'text-' + Date.now() + '.json'); fs.writeFileSync(txt, JSON.stringify(o.text), 'utf8'); }
      var clean = function () { try { fs.unlinkSync(file); if (png) fs.unlinkSync(png); if (txt) fs.unlinkSync(txt); } catch (e) {} };
      return evalHost('asPlace(' + q(file) + ',' + o.src.bounds[0] + ',' + o.src.bounds[1] + ',' + q(o.layerName) + ',"' + (o.hideSource ? 1 : 0) + '",' + q(bloom) + ',' + q(png) + ',' + q(txt) + ')')
        .then(function (r) { clean(); return r; }, function (e) { clean(); throw e; });
    },

    // Windows clipboard through PowerShell: the CEP panel's own clipboard calls do not reliably reach it.
    // The text goes through a UTF-8 file so block and fraktur characters survive.
    // a PNG (Uint8Array) to the clipboard through Windows, for the bug report screenshot
    copyImage: function (bytes) {
      var cp = require('child_process'), f = path.join(TMP, 'shot-' + Date.now() + '.png');
      fs.writeFileSync(f, Buffer.from(bytes));
      return new Promise(function (res, rej) {
        cp.execFile('powershell.exe', ['-NoProfile', '-STA', '-Command', "Add-Type -AssemblyName System.Windows.Forms,System.Drawing; $i = [Drawing.Image]::FromFile('" +
          f.replace(/'/g, "''") + "'); [Windows.Forms.Clipboard]::SetImage($i); $i.Dispose()"],
          { windowsHide: true }, function (e, out, err) { try { fs.unlinkSync(f); } catch (x) {} if (e) rej(new Error((err || '').trim() || e.message)); else res(); });
      });
    },
    copyText: function (text) {
      var cp = require('child_process'), f = path.join(TMP, 'copy-' + Date.now() + '.txt');
      fs.writeFileSync(f, '﻿' + text, 'utf8');
      return new Promise(function (res, rej) {
        cp.execFile('powershell.exe', ['-NoProfile', '-STA', '-Command', "Set-Clipboard -Value ([IO.File]::ReadAllText('" + f.replace(/'/g, "''") + "', [Text.Encoding]::UTF8))"],
          { windowsHide: true }, function (e, out, err) { try { fs.unlinkSync(f); } catch (x) {} if (e) rej(new Error((err || '').trim() || e.message)); else res(); });
      });
    },

    // data: string or Uint8Array
    saveFile: function (title, defName, ext, data) {
      var r = window.cep && window.cep.fs.showSaveDialogEx(title, os.homedir(), [ext], defName);
      if (!r || r.err || !r.data) return Promise.resolve(null);
      var f = new RegExp('\\.' + ext + '$', 'i').test(r.data) ? r.data : r.data + '.' + ext;
      fs.writeFileSync(f, typeof data === 'string' ? data : Buffer.from(data));
      return Promise.resolve(f);
    }
  };
})();
