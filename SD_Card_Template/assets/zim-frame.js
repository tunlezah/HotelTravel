/* zim-frame.js - runs inside every page the full-mode archive reader shows (plan 6.4 §4.1.4).
 * Nomad puts it right after <head>, ahead of the page's own scripts (NomadZimServe.h; zim-sw.js
 * on the online demo).
 *
 * The page runs at an opaque origin: Nomad sends it a CSP "sandbox" without allow-same-origin,
 * so an archive, a file anyone could have put on the card, is a stranger to Nomad. It and
 * archive.html therefore talk only by postMessage, and only plain fields, shown as text.
 *  1. storage stand-ins: localStorage, sessionStorage and document.cookie throw in an opaque
 *     origin, and many archive pages (Zimit copies among them) read them at start. In-memory
 *     ones that last as long as the page, defined only where the real one throws.
 *  2. messages to the reader: ready {title}, external (a live-web link was tapped), open-doc
 *     {path} (a PDF or EPUB in the archive: Nomad's own viewers show it), toc {items}
 *  3. messages from the reader: back, forward, toc, scroll-to {i}, fit
 *  - "_top"/"_parent" links (Zimit copies of framed sites) open in place: they would replace
 *    the reader, and the browser blocks that */
(function () {
  'use strict';

  // ---- 1. storage
  function memStore() {
    var d = Object.create(null);
    var s = {
      getItem: function (k) { k = String(k); return k in d ? d[k] : null; },
      setItem: function (k, v) { d[String(k)] = String(v); },
      removeItem: function (k) { delete d[String(k)]; },
      clear: function () { d = Object.create(null); },
      key: function (i) { var ks = Object.keys(d); return i >= 0 && i < ks.length ? ks[i] : null; }
    };
    Object.defineProperty(s, 'length', { get: function () { return Object.keys(d).length; } });
    return s;
  }
  ['localStorage', 'sessionStorage'].forEach(function (n) {
    try { void window[n].length; } catch (e) {
      // configurable: Zimit's wombat redefines it with its own getter
      try { Object.defineProperty(window, n, { value: memStore(), configurable: true, writable: true }); } catch (e2) { }
    }
  });
  try { void document.cookie; } catch (e) {
    var jar = Object.create(null);
    try {
      Object.defineProperty(document, 'cookie', {
        configurable: true,
        get: function () { return Object.keys(jar).map(function (k) { return k + '=' + jar[k]; }).join('; '); },
        set: function (v) {
          var p = String(v).split(';')[0], i = p.indexOf('=');
          if (i > 0) jar[p.slice(0, i).trim()] = p.slice(i + 1).trim();
        }
      });
    } catch (e2) { }
  }

  // ---- 2. and 3. messages
  if (window.parent === window) return;   // opened on its own: the stand-ins are all it needs
  // An opaque document still reports its address's origin, which is the reader's. Sent with
  // that as the target, a message reaches only the reader: a nested archive frame's parent is
  // opaque, doesn't match, and gets nothing.
  var PARENT = location.origin;
  function tell(m) {
    m.nomadZim = 1;
    try { window.parent.postMessage(m, PARENT); } catch (e) { }
  }

  function fixTarget(el) {
    var t = (el.getAttribute('target') || '').toLowerCase();
    if (t === '_top' || t === '_parent') el.setAttribute('target', '_self');
  }

  document.addEventListener('click', function (e) {
    var a = e.target && e.target.closest && e.target.closest('a[href]');
    if (!a) return;
    var href = a.getAttribute('href') || '';
    if (/^(https?:)?\/\//i.test(href) && a.origin !== location.origin) {
      e.preventDefault();
      tell({ type: 'external' });
      return;
    }
    // a PDF or EPUB in this archive: Chromium won't show a PDF in a sandboxed frame, and
    // Nomad's own viewers are better on a phone anyway
    if (a.origin === location.origin && /^\/zimview\/\d+\/[^?#]*\.(pdf|epub)$/i.test(a.pathname)) {
      e.preventDefault();
      tell({ type: 'open-doc', path: a.pathname });
      return;
    }
    fixTarget(a);
  }, true);

  document.addEventListener('submit', function (e) { if (e.target && e.target.getAttribute) fixTarget(e.target); }, true);

  function headings() { return document.querySelectorAll('h1,h2,h3,h4'); }

  // A site built for a desktop screen: if it comes out wider than the phone, the widest
  // blocks scroll sideways on their own instead of dragging the whole page. A page that
  // already fits is left exactly as it was made. (Moved here from archive.html, which can no
  // longer reach into the page.)
  var FIT_SCAN_MAX = 4000;
  function fitWidth() {
    try {
      var de = document.documentElement, cw = de.clientWidth;
      if (!cw || !document.body) return;
      var all = document.body.querySelectorAll('*'), n = Math.min(all.length, FIT_SCAN_MAX);
      var PARTS = { TBODY: 1, THEAD: 1, TFOOT: 1, TR: 1, TD: 1, TH: 1, CAPTION: 1, COLGROUP: 1 };
      var wide = [];
      for (var i = 0; i < n; i++) {
        var el = all[i];
        if (el.getBoundingClientRect().width <= cw + 4) continue;
        // a row or a cell can't scroll by itself, only the table around it can
        var t = PARTS[el.tagName] ? el.closest('table') : el;
        if (t && wide.indexOf(t) < 0) wide.push(t);
      }
      for (var k = 0; k < wide.length; k++) {
        var w = wide[k], p = w.parentElement, nested = false;
        // clamp only the outermost offenders, the ones inside are just stretched
        while (p && p !== document.body) { if (wide.indexOf(p) >= 0) { nested = true; break; } p = p.parentElement; }
        if (nested) continue;
        w.style.maxWidth = '100%';
        if (w.tagName === 'IMG') continue;
        w.style.overflowX = 'auto';
        // overflow does nothing on a table box: it has to become a block first
        if (w.tagName === 'TABLE') w.style.display = 'block';
      }
    } catch (e) { }
  }
  function fit() {
    try {
      var d = document;
      if (d.documentElement.scrollWidth <= window.innerWidth + 4) return;
      if (!d.getElementById('nomad-fit-full')) {
        var st = d.createElement('style'); st.id = 'nomad-fit-full';
        st.textContent = 'img,video{max-width:100%!important;height:auto}';
        (d.head || d.documentElement).appendChild(st);
      }
      // a dropdown menu parked past the right edge: bring it back inside the screen
      var cw = d.documentElement.clientWidth, all = d.body.querySelectorAll('*');
      for (var i = 0; i < Math.min(all.length, FIT_SCAN_MAX); i++) {
        var el = all[i], r = el.getBoundingClientRect();
        if (r.right <= cw + 4 || !r.width || r.width > cw) continue;
        var cs = window.getComputedStyle(el), left = parseFloat(cs.left);
        if (cs.position === 'absolute' && !isNaN(left)) { el.style.left = (left - (r.right - cw)) + 'px'; el.style.right = 'auto'; continue; }
        // a button or box pushed out of a parent that itself fits gets the room that is left
        var pr = el.parentElement && el.parentElement.getBoundingClientRect();
        if (cs.position !== 'fixed' && pr && pr.right <= cw + 4 && r.left < cw - 40) el.style.maxWidth = (cw - r.left) + 'px';
      }
      fitWidth();
      // what still sticks out is a parked menu or a stray button, not something to read: cut
      // it off at the edge (clip, unlike hidden, keeps sticky headers)
      if (d.documentElement.scrollWidth > window.innerWidth + 4 && !d.getElementById('nomad-clip-full')) {
        var st2 = d.createElement('style'); st2.id = 'nomad-clip-full';
        st2.textContent = 'html,body{overflow-x:clip!important}';
        (d.head || d.documentElement).appendChild(st2);
      }
    } catch (e) { }
  }
  var fitAsked = false;

  window.addEventListener('message', function (e) {
    if (e.source !== window.parent || e.origin !== PARENT) return;
    var d = e.data;
    if (!d || d.nomadZim !== 1 || typeof d.type !== 'string') return;
    if (d.type === 'back') history.back();
    else if (d.type === 'forward') history.forward();
    else if (d.type === 'toc') {
      var hs = headings(), items = [];
      for (var i = 0; i < hs.length && i < 500; i++) items.push({ level: +hs[i].tagName.charAt(1) || 1, text: String(hs[i].textContent || '').trim().slice(0, 200) });
      tell({ type: 'toc', items: items });
    } else if (d.type === 'scroll-to') {
      var h = headings()[d.i | 0];
      if (h) h.scrollIntoView({ behavior: 'smooth' });
    } else if (d.type === 'fit' && !fitAsked) {
      // not straight away: until its stylesheets land, any page measures wide
      fitAsked = true;
      setTimeout(fit, 1500);
      setTimeout(fit, 5000);
      window.addEventListener('load', fit);
    }
  });

  function ready() { tell({ type: 'ready', title: String(document.title || '').trim().slice(0, 200) }); }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', ready);
  else ready();
})();
