/* ASCII Dungeon host adapter: the standalone app (vectorcraft/window in standalone mode).
   The window serves the app folder at https://app.ascii-dungeon.example/, system fonts under /sysfonts/
   and /userfonts/, injects the font file list as window.__AD_FONTS, and answers postMessage requests
   ({type: 'update'}). Images come from a file picker, drag and drop or the clipboard, not from a host app. */
(function () {
  'use strict';
  var wv = window.chrome && window.chrome.webview;
  function post(msg) { if (wv) wv.postMessage(JSON.stringify(msg)); }

  window.HOST = {
    name: 'ASCII Dungeon',
    edition: 'standalone',
    standalone: true,
    readText: function (p) { return fetch(p, { cache: 'no-store' }).then(function (r) { if (!r.ok) throw new Error(p); return r.text(); }); },
    openUrl: function (u) { window.open(u, '_blank'); },
    // the window downloads the release (progress comes back as messages); a zip is installed quietly and
    // the app starts again, a setup exe is started as it is
    quietUpdate: true,
    update: function (url, name, onProgress) {
      if (!wv) return Promise.reject(new Error('updates need the ASCII Dungeon window'));
      return new Promise(function (res, rej) {
        var on = function (e) {
          var m = e.data; if (typeof m === 'string') try { m = JSON.parse(m); } catch (x) { return; }
          if (!m) return;
          if (m.type === 'update-progress') { if (onProgress) onProgress(m.phase, m.got, m.total); return; }
          if (m.type !== 'update') return;
          wv.removeEventListener('message', on);
          if (m.ok) res(m); else rej(new Error(m.error || 'update failed'));
        };
        wv.addEventListener('message', on);
        post({ type: 'update', url: url, name: name, quiet: /\.zip$/i.test(name) });
      });
    },
    anchors: 'none',
    opentype: window.opentype,

    listFonts: function (cb) {
      var bundled = ['UnifrakturMaguntia.ttf', 'PressStart2P-Regular.ttf', 'Silkscreen-Regular.ttf', 'Silkscreen-Bold.ttf', 'VT323-Regular.ttf'].map(function (f) {
        return { id: 'bundled:' + f, url: 'fonts/' + f, base: f.toLowerCase(), name: f.replace(/\.\w+$/, '') + ' (bundled)' };
      });
      var sys = (window.__AD_FONTS || []).map(function (f) {
        return { id: f.dir + ':' + f.file, url: f.dir + '/' + encodeURIComponent(f.file), base: f.file.toLowerCase(), file: f.file, name: f.file.replace(/\.\w+$/, '') };
      }).sort(function (a, b) { return a.name.toLowerCase() < b.name.toLowerCase() ? -1 : 1; });
      var all = bundled.concat(sys);
      cb(all);
      // every font is parsed once, a few at a time: its real name (bundled ones keep theirs) and the character sets it can draw
      var i = 0, op = window.opentype;
      (function step() {
        var batch = all.slice(i, i + 6); i += batch.length;
        Promise.all(batch.map(function (f) {
          return fetch(f.url).then(function (r) { return r.arrayBuffer(); }).then(function (ab) {
            if (ab.byteLength > 12e6) return;
            var font = op.parse(ab), fn = font.names.fullName || {};
            if (!/^bundled:/.test(f.id)) f.name = fn.en || fn[Object.keys(fn)[0]] || f.name;
            f.cover = window.ASE.fontCovers(font);
          }).catch(function () { f.bad = true; });
        })).then(function () { if (i < all.length) setTimeout(step, 10); else cb(all); });
      })();
    },
    readFont: function (font) { return fetch(font.url).then(function (r) { if (!r.ok) throw new Error('cannot read ' + font.name); return r.arrayBuffer(); }); },

    grab: function () { return Promise.reject(new Error('Open an image first')); },
    apply: function () { return Promise.reject(new Error('Save as SVG or PNG instead')); },

    // the window shows a Save As dialog for downloads
    saveFile: function (title, defName, ext, data) {
      var blob = new Blob([data], { type: ext === 'svg' ? 'image/svg+xml' : 'image/png' });
      var a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = defName;
      document.body.appendChild(a); a.click(); a.remove();
      setTimeout(function () { URL.revokeObjectURL(a.href); }, 5000);
      return Promise.resolve(defName);
    }
  };
})();
