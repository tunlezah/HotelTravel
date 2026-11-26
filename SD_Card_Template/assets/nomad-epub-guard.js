/* nomad-epub-guard.js - book chapters are someone else's web pages: keep their script out.

   epub.js puts each chapter in a frame on Nomad's own address (it has to reach in to lay out
   pages, so the frame can't be sandboxed: Safari then drops the page's tap and swipe listeners
   inside it, WebKit bugs 218086 and 209653). Without this, a chapter's <script>, an onerror=
   or a javascript: link runs as Nomad and can read the admin's sign-in (CVE-2021-33040 class).

   So before a chapter becomes the frame's text, this takes out what runs or embeds, then puts
   a Content-Security-Policy first in its <head>, so anything missed still can't run. It runs on
   the parsed chapter through epub.js's spine content hook, after epub.js's own replaceBase,
   before the chapter is serialised. <base> is left alone (links depend on it), and <body> stays
   the same element, so saved reading positions (CFIs) keep working.

   Used by epub.html and archive.html (books inside archives):
     NomadEpubGuard.protect(book)   right after ePub(...), before renderTo/display.
   It throws if this epub.js has no content hook, so a book never opens unguarded.
   Plain ASCII and ES2015 only: older iPhones, and archive.html loads it as-is. */
(function () {
  'use strict';
  var XHTML = 'http://www.w3.org/1999/xhtml';
  var CHAPTER_CSP = "script-src 'none'; object-src 'none'; frame-src 'none'; child-src 'none'; " +
                    "worker-src 'none'; form-action 'none'";
  var DROP = ['script', 'iframe', 'frame', 'frameset', 'object', 'embed', 'applet', 'portal'];
  var URL_ATTRS = ['href', 'src', 'action', 'formaction', 'data', 'poster', 'background'];

  /* nomad-test: scriptUrl */
  // a URL that runs script when followed or loaded. Browsers ignore control characters and
  // spaces inside a scheme ("java\tscript:"), so they're taken out before looking.
  function scriptUrl(v) {
    var s = String(v).replace(/[\x00-\x20\x7f]+/g, '').toLowerCase();
    return /^(javascript|vbscript):/.test(s) ||
           /^data:(text\/html|application\/xhtml|image\/svg|text\/xml|application\/xml)/.test(s);
  }
  /* end nomad-test */

  function all(doc, tag) { return Array.prototype.slice.call(doc.getElementsByTagNameNS('*', tag)); }

  function guardChapter(doc) {
    if (!doc || !doc.documentElement) return;
    if (doc.querySelector && doc.querySelector('meta[data-nomad-csp]')) return;   // already done
    DROP.forEach(function (tag) { all(doc, tag).forEach(function (el) { el.parentNode.removeChild(el); }); });
    all(doc, 'meta').forEach(function (el) {
      var h = (el.getAttribute('http-equiv') || '').toLowerCase();
      if (h === 'refresh' || h === 'set-cookie') el.parentNode.removeChild(el);
    });
    all(doc, '*').forEach(function (el) {
      var ln = el.localName;
      // SVG <set>/<animate> can turn an href into javascript: after the scrub has looked
      if ((ln === 'set' || ln === 'animate') && /href/i.test(el.getAttribute('attributeName') || '')) {
        if (el.parentNode) el.parentNode.removeChild(el);
        return;
      }
      Array.prototype.slice.call(el.attributes).forEach(function (a) {
        var n = a.localName.toLowerCase();
        if (n.indexOf('on') === 0 || (URL_ATTRS.indexOf(n) >= 0 && scriptUrl(a.value))) {
          el.removeAttributeNode(a);   // also xlink:href, whose local name is href
        }
      });
    });
    var head = doc.getElementsByTagNameNS('*', 'head')[0];
    if (!head) {
      head = doc.createElementNS(XHTML, 'head');
      doc.documentElement.insertBefore(head, doc.documentElement.firstChild);
    }
    var m = doc.createElementNS(XHTML, 'meta');
    m.setAttribute('http-equiv', 'Content-Security-Policy');
    m.setAttribute('content', CHAPTER_CSP);
    m.setAttribute('data-nomad-csp', '1');
    head.insertBefore(m, head.firstChild);
  }

  function protect(book) {
    var hooks = book && book.spine && book.spine.hooks;
    if (!hooks || !hooks.content || typeof hooks.content.register !== 'function') {
      throw new Error("this reader can't open books safely (no chapter hook in epub.js)");
    }
    hooks.content.register(function (doc) {
      try {
        guardChapter(doc);
      } catch (e) {
        // never show a chapter half-cleaned: blank it instead
        console.warn('EPUB guard', e);
        try {
          var body = doc.getElementsByTagNameNS('*', 'body')[0] || doc.documentElement;
          body.textContent = "This chapter couldn't be shown safely.";
        } catch (e2) { /* nothing more to do */ }
      }
    });
    return book;
  }

  window.NomadEpubGuard = { protect: protect, guardChapter: guardChapter, scriptUrl: scriptUrl, CHAPTER_CSP: CHAPTER_CSP };
})();
