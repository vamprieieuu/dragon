/* ASCII Dungeon updates: version badge, "What's new", update check against the public releases repo on GitHub. */
(function () {
  'use strict';
  var H = window.HOST, $ = function (id) { return document.getElementById(id); };
  var LOCAL = { version: '0.0.0', releasesRepo: '' }, CHANGELOG = '', SEEN = 'asciiDungeon.seenVersion';

  function cmp(a, b) {
    a = String(a).replace(/^v/i, '').split('.').map(Number); b = String(b).replace(/^v/i, '').split('.').map(Number);
    for (var i = 0; i < 3; i++) { var d = (a[i] || 0) - (b[i] || 0); if (d) return d > 0 ? 1 : -1; }
    return 0;
  }
  function esc(s) { return String(s).replace(/[&<>"]/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]; }); }
  // tiny markdown: headings, bullets, bold, inline code
  function md(text) {
    var out = [], list = false;
    String(text || '').replace(/^﻿/, '').replace(/\r/g, '').split('\n').forEach(function (line) {
      var l = esc(line).replace(/\*\*(.+?)\*\*/g, '<b>$1</b>').replace(/`(.+?)`/g, '<code>$1</code>');
      var m;
      if ((m = l.match(/^\s*[-*] (.*)/))) { if (!list) { out.push('<ul>'); list = true; } out.push('<li>' + m[1] + '</li>'); return; }
      if (list) { out.push('</ul>'); list = false; }
      if ((m = l.match(/^###\s+(.*)/))) out.push('<h4 class="tag-' + m[1].toLowerCase() + '">' + m[1] + '</h4>');
      else if ((m = l.match(/^##\s+(.*)/))) out.push('<h3>' + m[1] + '</h3>');
      else if (l.trim()) out.push('<p>' + l + '</p>');
    });
    if (list) out.push('</ul>');
    return out.join('');
  }
  function section(ver) {
    var re = new RegExp('^## ' + ver.replace(/\./g, '\\.') + '\\b[^\\n]*\\n([\\s\\S]*?)(?=^## |$(?![\\s\\S]))', 'm'), m = CHANGELOG.match(re);
    return m ? m[1] : '';
  }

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
  function setStatus(t, cls) { var el = $('updStatus'); if (el) { el.textContent = t; el.className = 'info ' + (cls || ''); } }

  function whatsNew() {
    // from: the version updated from (string) when shown after an update, else the button's click event
    var from = typeof arguments[0] === 'string' ? arguments[0] : null;
    modal(from ? 'Updated to v' + LOCAL.version : 'What\'s new in v' + LOCAL.version,
      (from ? '<p class="muted">The dungeon was rebuilt: v' + esc(from) + ' → v' + esc(LOCAL.version) + '.</p>' : '') +
      (md(section(LOCAL.version)) || '<p>No notes for this version.</p>'), [{ label: 'Close' }]);
  }

  // the release zip of this edition (install.ps1 + payload, installed quietly), else its setup exe
  function pickAsset(rel) {
    var ed = H.edition === 'vectorcraft' ? 'VectorCraft-' : H.edition === 'standalone' ? 'App-' : '';
    var find = function (re) { return (rel.assets || []).filter(function (a) { return re.test(a.name); })[0]; };
    var zip = H.quietUpdate ? find(new RegExp('^ASCII-Dungeon-' + ed + '\\d+\\.\\d+\\.\\d+\\.zip$', 'i')) : null;
    if (zip) { zip.quiet = true; return zip; }
    return find(new RegExp('^ASCII-Dungeon-' + ed + 'Setup.*\\.exe$', 'i'));
  }

  // the update window turns into a progress bar: download, install, restart
  function mb(n) { return (n / 1048576).toFixed(1); }
  function progressModal(latest) {
    modal('Summoning v' + latest, '<p class="muted" id="updPhase">Downloading…</p><div class="dlbar"><i id="updFill"></i></div><p class="dlnum" id="updNum"></p>', []);
    return function (phase, got, total) {
      var ph = $('updPhase'), fill = $('updFill'), num = $('updNum'); if (!ph) return;
      ph.textContent = phase === 'download' ? 'Downloading…' : phase === 'install' ? 'Installing…' : 'Restarting…';
      var k = phase === 'download' ? (total ? got / total : 0) : 1;
      fill.style.width = Math.round(k * 100) + '%';
      fill.parentNode.classList.toggle('busy', phase !== 'download');
      num.textContent = phase === 'download' ? (total ? Math.round(k * 100) + '%  ·  ' + mb(got) + ' / ' + mb(total) + ' MB' : mb(got) + ' MB') : '';
    };
  }
  function runUpdate(rel, latest, asset, btn) {
    if (!asset) { H.openUrl(rel.html_url); return; }
    if (!asset.quiet) {
      // no quiet path for this host: start the setup window as before
      btn.disabled = true; btn.textContent = 'Downloading…';
      H.update(asset.browser_download_url, asset.name).then(function () {
        modal('Installer started', '<p>Finish the ASCII Dungeon setup window that just opened.</p><p>' +
          (H.edition === 'illustrator' ? 'Then restart Illustrator to load the new version.' : 'Then start ASCII Dungeon again from its shortcut.') + '</p>');
      }).catch(function (e) { btn.disabled = false; btn.textContent = 'Update now'; setStatus('Update failed: ' + e.message, 'err'); });
      return;
    }
    var show = progressModal(latest);
    H.update(asset.browser_download_url, asset.name, show).then(function () {
      show('restart');
      // the panel reloads itself; the app and the VectorCraft window are closed and started again by the installer
      if (H.edition === 'illustrator') setTimeout(function () { location.reload(); }, 600);
    }).catch(function (e) {
      modal('Update failed', '<p>' + esc(e.message) + '</p><p class="muted">Nothing was changed. You can try again or install it from the release page.</p>',
        [{ label: 'Release page', run: function () { H.openUrl(rel.html_url); } }, { label: 'Close' }]);
    });
  }

  function check(manual) {
    if (!LOCAL.releasesRepo || /^OWNER\//.test(LOCAL.releasesRepo)) { if (manual) setStatus('Updates are not set up in this build', 'err'); return; }
    setStatus('Checking…');
    fetch('https://api.github.com/repos/' + LOCAL.releasesRepo + '/releases/latest', { headers: { Accept: 'application/vnd.github+json' } })
      .then(function (r) { if (r.status === 404) throw new Error('no releases yet'); if (!r.ok) throw new Error('GitHub answered ' + r.status); return r.json(); })
      .then(function (rel) {
        var latest = (rel.tag_name || '').replace(/^v/i, '');
        if (cmp(latest, LOCAL.version) <= 0) { setStatus('You have the latest version (v' + LOCAL.version + ')', 'ok'); if (manual) modal('Up to date', '<p>v' + esc(LOCAL.version) + ' is the latest version.</p>'); return; }
        setStatus('v' + latest + ' is available', 'ok');
        $('ver').classList.add('new');
        var asset = pickAsset(rel);
        var how = asset && asset.quiet ? 'Update now downloads and installs it, then ' + (H.edition === 'illustrator' ? 'reloads this window.' : 'restarts the app.')
          : 'Update now downloads the new version and starts its installer.';
        modal('v' + latest + ' is out', '<p class="muted">You have v' + esc(LOCAL.version) + '. ' + how + '</p>' + md(rel.body), [
          { label: 'Update now', hot: true, run: function (btn) { runUpdate(rel, latest, asset, btn); } },
          { label: 'Release page', run: function () { H.openUrl(rel.html_url); } },
          { label: 'Later' }
        ]);
      })
      .catch(function (e) { setStatus('Update check failed: ' + e.message, manual ? 'err' : ''); });
  }

  Promise.all([H.readText('version.json'), H.readText('CHANGELOG.md').catch(function () { return ''; })]).then(function (r) {
    try { LOCAL = JSON.parse(r[0]); } catch (e) {}
    CHANGELOG = r[1] || '';
    $('ver').textContent = 'v' + LOCAL.version;
    // first start after an update: show what is new; otherwise look for a newer release right away
    var seen = null; try { seen = localStorage.getItem(SEEN); localStorage.setItem(SEEN, LOCAL.version); } catch (e) {}
    if (seen && cmp(LOCAL.version, seen) > 0) whatsNew(seen);
    else setTimeout(function () { check(false); }, 1500);
  }).catch(function () {});

  $('ver').onclick = whatsNew;
  $('checkUpdates').onclick = function () { check(true); };
  $('whatsNew').onclick = whatsNew;
  // a running update keeps its window open
  $('modal').addEventListener('click', function (e) { if (e.target.id === 'modal' && !$('updFill')) closeModal(); });
})();
