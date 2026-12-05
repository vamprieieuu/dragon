/* ASCII Dungeon error log for bug reports (js/feedback.js): page errors, failed promises and the red status
   messages, the last 30, kept across starts so a report written after a crash still has them. Loaded first. */
(function () {
  'use strict';
  var KEY = 'asciiDungeon.errors', list = [];
  try { list = JSON.parse(localStorage.getItem(KEY)) || []; } catch (e) {}
  function add(kind, msg) {
    msg = String(msg == null ? '' : msg).replace(/\s+/g, ' ').slice(0, 400);
    var last = list[list.length - 1];
    if (last && last.msg === msg) { last.n = (last.n || 1) + 1; last.t = new Date().toISOString(); }
    else list.push({ t: new Date().toISOString(), kind: kind, msg: msg });
    if (list.length > 30) list = list.slice(-30);
    try { localStorage.setItem(KEY, JSON.stringify(list)); } catch (e) {}
  }
  window.addEventListener('error', function (e) {
    add('error', (e.message || 'error') + (e.filename ? ' @ ' + e.filename.split('/').pop() + ':' + e.lineno : ''));
  });
  window.addEventListener('unhandledrejection', function (e) {
    var r = e.reason; add('promise', r && (r.stack || r.message) || r);
  });
  window.ADERRORS = {
    add: add,
    text: function () {
      // the last week, in local time
      var week = Date.now() - 7 * 864e5, pad = function (n) { return (n < 10 ? '0' : '') + n; };
      return list.filter(function (x) { return Date.parse(x.t) > week; }).map(function (x) {
        var d = new Date(x.t);
        return d.getFullYear() + '-' + pad(d.getMonth() + 1) + '-' + pad(d.getDate()) + ' ' + pad(d.getHours()) + ':' + pad(d.getMinutes()) + ':' + pad(d.getSeconds()) +
          ' ' + x.kind + (x.n > 1 ? ' ×' + x.n : '') + ': ' + x.msg;
      }).join('\n');
    }
  };
})();
