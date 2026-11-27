// <!-- Version 6 -->
/* Nomad's look, worked out before the page paints. Every page loads this in <head>.
 *
 * What it holds:
 *  - NOMAD_BRAND: the product name and tagline. The only place the interface keeps the name:
 *    pages show it through [data-brand] elements and the tab title, filled in from here.
 *  - The six palettes from the redesign, each with a light and a dark variant.
 *  - The colour maths that turns a palette into the design system's CSS variables
 *    (--color-primary and friends, master.css section 1). Shades and the text colour that
 *    reads on the primary colour are worked out here, once per change, because older
 *    iPhones don't have color-mix().
 *
 * Which look applies, in order:
 *  1. this browser's own choice (the Appearance panel): nomad_dark_mode and nomad_theme_own
 *  2. the card's theme, copied here by theme-manager.js from /.system-theme.json:
 *     nomad_dark_default and nomad_custom_theme
 *  3. the built-in blue, light
 *
 * Everything is kept in localStorage, inside try/catch: a captive-portal sheet may not keep
 * it, and then the card's theme or the default applies. Nothing here runs on a timer. It
 * runs at load, when someone changes the theme, when another tab does (storage event), and
 * when the device switches light/dark while "Match device" is on (a media query event). */
(function () {
  'use strict';

  // ---- the name: change it here and every page follows (the firmware has NOMAD_APP_NAME).
  // host is the name on the network, <host>.local (the firmware's NOMAD_HOST_NAME, where
  // NomadBrand.h says why it isn't the product's name). SHIPPED is the name the pages'
  // HTML is written with (tab titles, descriptions, data-brand-attr), swapped for BRAND.name
  // below when the two differ.
  var BRAND = { name: 'Travel', host: 'traveller', tagline: 'Your personal media library' };
  var SHIPPED = 'Travel';
  window.NOMAD_BRAND = BRAND;
  window.NOMAD_NAME = BRAND.name;   // for messages built in script: 'Couldn't reach ' + NOMAD_NAME
  window.NOMAD_HOST = BRAND.host + '.local';   // the address to type: 'open http://' + NOMAD_HOST

  var OWN_MODE = 'nomad_dark_mode';       // this browser's mode: 'true' dark, 'false' light, 'auto'
  var CARD_MODE = 'nomad_dark_default';   // the card's mode, copied: 'dark', 'auto' or none (light)
  var CARD_COLORS = 'nomad_custom_theme'; // the card's colours, copied (theme-manager.js)
  var OWN_PALETTE = 'nomad_theme_own';    // this browser's palette: {"id":"forest"} or a whole one

  function get(k) { try { return localStorage.getItem(k); } catch (e) { return null; } }
  function set(k, v) {
    try { if (v === null || v === undefined) localStorage.removeItem(k); else localStorage.setItem(k, v); } catch (e) {}
  }

  // ---- colour maths. Colours are '#rrggbb'; anything else falls back to the default
  function rgb(hex) {
    var m = /^#?([0-9a-f]{2})([0-9a-f]{2})([0-9a-f]{2})$/i.exec(String(hex || '').trim());
    if (!m) {
      m = /^#?([0-9a-f])([0-9a-f])([0-9a-f])$/i.exec(String(hex || '').trim());
      if (!m) return null;
      return [parseInt(m[1] + m[1], 16), parseInt(m[2] + m[2], 16), parseInt(m[3] + m[3], 16)];
    }
    return [parseInt(m[1], 16), parseInt(m[2], 16), parseInt(m[3], 16)];
  }
  function hex(c) {
    var s = '#';
    for (var i = 0; i < 3; i++) s += ('0' + Math.max(0, Math.min(255, Math.round(c[i]))).toString(16)).slice(-2);
    return s;
  }
  function valid(h) { return !!rgb(h); }
  function norm(h) { var c = rgb(h); return c ? hex(c) : null; }
  // a, moved toward b by t (0 = a, 1 = b)
  function mix(a, b, t) {
    var x = rgb(a), y = rgb(b);
    if (!x || !y) return a;
    return hex([x[0] + (y[0] - x[0]) * t, x[1] + (y[1] - x[1]) * t, x[2] + (y[2] - x[2]) * t]);
  }
  // WCAG relative luminance and contrast ratio (1 to 21)
  function lum(h) {
    var c = rgb(h);
    if (!c) return 0;
    var v = c.map(function (x) { x /= 255; return x <= 0.03928 ? x / 12.92 : Math.pow((x + 0.055) / 1.055, 2.4); });
    return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
  }
  function contrast(a, b) {
    var x = lum(a), y = lum(b);
    return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05);
  }
  // text for on top of a colour: white while it reads (3:1, the WCAG level for bold header
  // text and controls; every built-in primary passes), else near-black
  function onColor(bg) { return contrast(bg, '#ffffff') >= 3 ? '#ffffff' : '#111827'; }
  // a colour moved toward another until it reads on bg at 4.5:1 (for primary-coloured text)
  function readable(fg, bg, toward) {
    var c = fg;
    for (var i = 0; i < 10 && contrast(c, bg) < 4.5; i++) c = mix(c, toward, 0.15);
    return c;
  }

  // ---- the palettes. Light values are the spec's; the five light palettes share one
  // neutral dark variant with the same primary (R-Q5's interim default). Midnight is the
  // dark variant of an indigo palette, with a light variant on a light background.
  var DARK = { background: '#0f1218', surface: '#1a1e27', text: '#e7eaf0', muted: '#9aa3b2', border: '#2b313d' };
  function pal(id, name, primary, accent, bg, text, muted, border, dark) {
    var light = { primary: primary, accent: accent, background: bg, surface: '#ffffff', text: text, muted: muted, border: border };
    var d = { primary: primary, accent: accent };
    for (var k in DARK) d[k] = (dark && dark[k]) || DARK[k];
    return { id: id, name: name, light: light, dark: d };
  }
  var PALETTES = [
    pal('blue', BRAND.name + ' Blue', '#0878f9', '#49a5ff', '#f4f5fa', '#1c2738', '#697386', '#e2e6ef'),
    pal('forest', 'Forest', '#16865b', '#3db17f', '#f2f7f4', '#17271f', '#5f7168', '#dde8e1'),
    pal('lavender', 'Lavender', '#7557d9', '#a08beb', '#f6f3fc', '#241d38', '#6c6682', '#e6e0f3'),
    pal('sunset', 'Sunset', '#e65a68', '#f59e73', '#fff5f3', '#2e1d1f', '#77615f', '#f2e1de'),
    pal('ocean', 'Ocean', '#087fad', '#38b2d9', '#f0f7fa', '#13262f', '#5d717c', '#dce8ee'),
    pal('midnight', 'Midnight', '#6366f1', '#818cf8', '#f5f5fb', '#1e2033', '#696d84', '#e3e4ef',
        { background: '#151923', surface: '#1f2433', text: '#e6e8f2', muted: '#9ca3ba', border: '#2e3446' })
  ];
  function byId(id) {
    for (var i = 0; i < PALETTES.length; i++) if (PALETTES[i].id === id) return PALETTES[i];
    return null;
  }
  var DEFAULT = PALETTES[0];
  var FIVE = ['primary', 'accent', 'background', 'surface', 'text'];

  // one variant with every colour present and valid: missing ones are worked out
  function complete(v, dark) {
    var base = dark ? DEFAULT.dark : DEFAULT.light, o = {};
    for (var i = 0; i < FIVE.length; i++) o[FIVE[i]] = norm(v && v[FIVE[i]]) || base[FIVE[i]];
    if (!(v && valid(v.accent))) o.accent = mix(o.primary, dark ? '#ffffff' : o.surface, 0.3);
    o.muted = norm(v && v.muted) || mix(o.text, o.background, 0.42);
    o.border = norm(v && v.border) || mix(o.surface, o.text, dark ? 0.16 : 0.11);
    return o;
  }

  // the old card format (11 colours, theme-manager.js COLOR_KEYS, plus the optional accents
  // this version writes) as a palette
  function fromCard(c) {
    if (!c || !valid(c.primary)) return null;
    return {
      id: c.palette ? String(c.palette) : 'card', name: c.name ? String(c.name) : 'Card theme',
      light: { primary: c.primary, accent: c.accent, background: c.bgLight, surface: c.cardLight, text: c.textLight, muted: c.mutedLight },
      dark: { primary: c.primaryDarkTheme || c.primary, accent: c.accentDark || c.accent, background: c.bgDark, surface: c.cardDark, text: c.textDark, muted: c.mutedDark }
    };
  }
  // and back, for "Save as everyone's default": the old keys stay so older pages read it
  function toCard(p) {
    var l = complete(p.light, false), d = complete(p.dark, true);
    var o = { primary: l.primary, primaryDark: mix(l.primary, '#000000', 0.18), bgLight: l.background, cardLight: l.surface,
              textLight: l.text, mutedLight: l.muted, bgDark: d.background, cardDark: d.surface, textDark: d.text,
              mutedDark: d.muted, primaryDarkTheme: d.primary, accent: l.accent, accentDark: d.accent };
    if (p.id && p.id !== 'card') o.palette = String(p.id).slice(0, 40);
    if (p.name) o.name = String(p.name).slice(0, 60);
    return o;
  }

  // this browser's palette: a built-in by id, or a whole palette (custom, or one of the
  // older themes under More palettes)
  function readOwn() {
    var raw = get(OWN_PALETTE);
    if (!raw) return null;
    try {
      var o = JSON.parse(raw);
      if (!o || typeof o !== 'object') return null;
      if (o.light || o.dark) return { id: String(o.id || 'custom'), name: String(o.name || 'Custom'), light: o.light || {}, dark: o.dark || {}, from: o.from };
      return byId(o.id);
    } catch (e) { return null; }
  }
  function readCard() {
    try { return fromCard(JSON.parse(get(CARD_COLORS) || 'null')); } catch (e) { return null; }
  }

  // ---- modes: 'light', 'dark' or 'auto' (follow the device)
  var mq = null;
  try { mq = window.matchMedia ? window.matchMedia('(prefers-color-scheme: dark)') : null; } catch (e) {}
  function ownMode() {
    var v = get(OWN_MODE);
    return v === 'true' ? 'dark' : v === 'false' ? 'light' : v === 'auto' ? 'auto' : '';
  }
  function cardMode() {
    var d = get(CARD_MODE);
    return d === 'dark' || d === 'auto' ? d : 'light';
  }
  function mode() { return ownMode() || cardMode(); }
  function isDark(m) {
    m = m || mode();
    return m === 'dark' || (m === 'auto' && !!(mq && mq.matches));
  }
  window.nomadIsDark = function () { return isDark(); };

  // the design system's variables for one variant
  function tokens(v, dark) {
    v = complete(v, dark);
    var c = rgb(v.primary), on = onColor(v.primary), white = on === '#ffffff';
    return {
      '--color-primary': v.primary,
      '--color-accent': v.accent,
      '--color-background': v.background,
      '--color-surface': v.surface,
      '--color-text': v.text,
      '--color-text-muted': v.muted,
      '--color-border': v.border,
      '--color-success': dark ? '#2bc48a' : '#12a875',
      '--color-on-primary': on,
      // a button's fill on the header: the header's text colour, faint
      '--color-on-primary-soft': white ? 'rgba(255, 255, 255, 0.16)' : 'rgba(0, 0, 0, 0.08)',
      '--color-on-primary-soft-2': white ? 'rgba(255, 255, 255, 0.26)' : 'rgba(0, 0, 0, 0.14)',
      '--color-primary-strong': mix(v.primary, '#000000', 0.18),
      '--color-primary-soft': mix(v.surface, v.primary, dark ? 0.22 : 0.1),
      '--color-primary-text': readable(v.primary, v.surface, v.text),
      '--color-primary-rgb': c[0] + ', ' + c[1] + ', ' + c[2],
      '--color-surface-alt': mix(v.surface, v.text, dark ? 0.06 : 0.035)
    };
  }

  // ---- applying
  var root = document.documentElement;
  var lastDark = null, booted = false, previewing = null;
  function current() { return previewing || readOwn() || readCard() || DEFAULT; }
  function setDarkClass(dark) {
    root.classList.toggle('dark', dark);
    if (document.body) document.body.classList.toggle('dark', dark);
  }
  function apply() {
    var p = current(), dark = isDark();
    var t = tokens(dark ? p.dark : p.light, dark);
    for (var k in t) root.style.setProperty(k, t[k]);
    // native controls (scrollbars, date and colour pickers) in the same mode
    root.style.setProperty('color-scheme', dark ? 'dark' : 'light');
    setDarkClass(dark);
    // the phone's own bar above the page, in the header's colour
    var meta = document.querySelector('meta[name="theme-color"]');
    if (!meta && document.head) {
      meta = document.createElement('meta');
      meta.name = 'theme-color';
      document.head.appendChild(meta);
    }
    if (meta) meta.content = t['--color-primary'];
    var changed = lastDark !== null && lastDark !== dark;
    lastDark = dark;
    if (booted) {
      try {
        // pages that colour things by hand (shows, movies, admin) listen for nomad-dark
        if (changed) window.dispatchEvent(new CustomEvent('nomad-dark', { detail: dark }));
        window.dispatchEvent(new CustomEvent('nomad-theme', { detail: { dark: dark, palette: p, mode: mode() } }));
      } catch (e) {}
    }
    return dark;
  }

  window.NomadTheme = {
    brand: BRAND,
    palettes: PALETTES,
    byId: byId,
    mix: mix, contrast: contrast, onColor: onColor, valid: valid, norm: norm,
    complete: complete, tokens: tokens, fromCard: fromCard, toCard: toCard,
    FIVE: FIVE,
    mode: mode, ownMode: ownMode, cardMode: cardMode, isDark: isDark,
    // the palette in use, and where it came from
    palette: current,
    own: readOwn,
    card: function () { return readCard() || DEFAULT; },
    hasOwn: function () { return !!(ownMode() || readOwn()); },
    apply: apply,
    // this browser's mode: 'light', 'dark', 'auto', or '' for the card's
    setMode: function (m) {
      set(OWN_MODE, m === 'dark' ? 'true' : m === 'light' ? 'false' : m === 'auto' ? 'auto' : null);
      return apply();
    },
    // the sun/moon button: the other of light and dark, as this browser's own choice
    toggle: function () { return this.setMode(isDark() ? 'light' : 'dark'); },
    // this browser's palette: a built-in's id, a whole palette, or null for the card's
    setPalette: function (p) {
      previewing = null;
      if (!p) set(OWN_PALETTE, null);
      else if (typeof p === 'string') set(OWN_PALETTE, JSON.stringify({ id: p }));
      else if (byId(p.id) && !p.custom) set(OWN_PALETTE, JSON.stringify({ id: p.id }));
      else set(OWN_PALETTE, JSON.stringify({ id: p.id || 'custom', name: p.name || 'Custom', light: p.light, dark: p.dark, from: p.from }));
      return apply();
    },
    // "Use the default": drop this browser's mode and palette
    useDefault: function () {
      previewing = null;
      set(OWN_MODE, null);
      set(OWN_PALETTE, null);
      return apply();
    },
    // show a palette without keeping it (the old Theme Customizer's previews); null ends it
    preview: function (p) { previewing = p || null; return apply(); }
  };

  // ---- first paint
  try {
    apply();
    if (isDark() && !document.body) {
      // master.css keys some dark rules on body.dark, and <body> doesn't exist yet while this
      // runs in <head>. tag it the instant the parser creates it, otherwise dark pages flash light
      new MutationObserver(function (m, o) {
        if (document.body) { document.body.classList.toggle('dark', isDark()); o.disconnect(); }
      }).observe(root, { childList: true });
    }
  } catch (e) {}
  booted = true;

  // another tab changed the theme, or the card's copy was refreshed there
  window.addEventListener('storage', function (e) {
    if (!e.key || e.key === OWN_MODE || e.key === CARD_MODE || e.key === CARD_COLORS || e.key === OWN_PALETTE) apply();
  });
  // the device went light or dark: only matters while a mode is 'auto'
  if (mq) {
    var onDevice = function () { if (mode() === 'auto') apply(); };
    if (mq.addEventListener) mq.addEventListener('change', onDevice);
    else if (mq.addListener) mq.addListener(onDevice);
  }

  // ---- the name, on the page: the tab title and every [data-brand] element. Until the page
  // is parsed, master.css draws an empty [data-brand] from --app-name, so there's no flash
  root.style.setProperty('--app-name', JSON.stringify(BRAND.name));
  function brand() {
    var els = document.querySelectorAll('[data-brand]');
    for (var i = 0; i < els.length; i++) {
      var what = els[i].getAttribute('data-brand');
      els[i].textContent = what === 'tagline' ? BRAND.tagline : what === 'host' ? window.NOMAD_HOST : BRAND.name;
    }
    if (BRAND.name === SHIPPED) return;
    // an attribute that names it (a title or a placeholder): data-brand-attr="title"
    var shipped = new RegExp('\\b' + SHIPPED + '\\b', 'g');
    var at = document.querySelectorAll('[data-brand-attr]');
    for (var j = 0; j < at.length; j++) {
      var names = at[j].getAttribute('data-brand-attr').split(' ');
      for (var k = 0; k < names.length; k++) {
        var v = at[j].getAttribute(names[k]);
        if (v) at[j].setAttribute(names[k], v.replace(shipped, BRAND.name));
      }
    }
    // titles are written "Travel • Movies"; the first word is the name
    document.title = document.title.replace(new RegExp('^' + SHIPPED + '\\b'), BRAND.name);
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', brand);
  else brand();

  // ---- the header's two buttons, on every page (master.css "The header component"):
  // data-nomad="theme" flips light and dark as this browser's own choice, data-nomad=
  // "settings" opens the Appearance panel. One listener for the page, nothing per button.
  // The panel's script is fetched the first time someone opens it, not before.
  var SETTINGS_JS = '/nomad-settings.js?v=4';
  var loading = null;
  function openSettings(from) {
    if (!loading) {
      loading = new Promise(function (ok, fail) {
        var s = document.createElement('script');
        s.src = SETTINGS_JS;
        s.onload = ok;
        s.onerror = function () { loading = null; fail(); };
        document.head.appendChild(s);
      });
    }
    loading.then(function () { if (window.NomadSettings) window.NomadSettings.open(from); }, function () {});
  }
  window.NomadTheme.openSettings = openSettings;
  document.addEventListener('click', function (e) {
    var b = e.target && e.target.closest ? e.target.closest('[data-nomad]') : null;
    if (!b) return;
    var what = b.getAttribute('data-nomad');
    if (what === 'theme') { e.preventDefault(); window.NomadTheme.toggle(); }
    else if (what === 'settings') { e.preventDefault(); openSettings(b); }
  });
  // the toggle says whether the page is dark (its icon follows html.dark in master.css)
  function pressed() {
    var dark = isDark(), els = document.querySelectorAll('[data-nomad="theme"]');
    for (var i = 0; i < els.length; i++) els[i].setAttribute('aria-pressed', dark ? 'true' : 'false');
  }
  window.addEventListener('nomad-theme', pressed);
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', pressed);
  else pressed();

  // older phones (iOS before 15, Chrome before 88) ignore aspect-ratio and covers collapse
  // to nothing: set the height from the width there
  if (!(window.CSS && CSS.supports && CSS.supports('aspect-ratio', '1'))) {
    var shapes = [['.thumb-wrapper', 1.5], ['.resume-thumb', 1.5], ['.np-art', 1]];
    if (/gallery/.test(location.pathname)) shapes.push(['.media-card', 1]);
    var fitting = false;
    var fit = function () {
      fitting = false;
      for (var i = 0; i < shapes.length; i++) {
        var els = document.querySelectorAll(shapes[i][0]);
        for (var j = 0; j < els.length; j++) {
          var w = els[j].getBoundingClientRect().width;
          if (w) els[j].style.height = Math.round(w * shapes[i][1]) + 'px';
        }
      }
    };
    var soon = function () { if (!fitting) { fitting = true; setTimeout(fit, 60); } };
    document.addEventListener('DOMContentLoaded', function () {
      fit();
      if (window.MutationObserver) new MutationObserver(soon).observe(document.body, { childList: true, subtree: true });
    });
    window.addEventListener('resize', soon);
    window.addEventListener('orientationchange', soon);
  }
})();
