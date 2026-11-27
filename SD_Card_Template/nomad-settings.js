// <!-- Version 3 -->
/* The settings panel behind the gear in the header (master.css "The header component").
 * theme-boot.js fetches this file the first time someone opens the panel, so pages don't
 * carry it until then.
 *
 * It is open to every visitor, with no sign-in. What a visitor picks here (the mode, a
 * palette, their own colours) is kept in this browser only, through NomadTheme
 * (theme-boot.js), and applies at once without a reload. "Use the default" drops it and
 * the card's theme shows again. A browser signed in as the admin also gets "Save as
 * everyone's default", which writes the palette and mode to the card's theme file through
 * theme-manager.js, the same way the admin page's Theme Customizer does. The firmware
 * decides whether that write is allowed; the button only shows where it is likely to be.
 *
 * Built with DOM calls, no inline handlers or eval: pages keep working under a strict
 * policy. The 28 older themes (More palettes) are fetched only when that list is opened. */
(function () {
  'use strict';
  if (window.NomadSettings) return;
  var T = window.NomadTheme;
  var NAME = (window.NOMAD_BRAND && window.NOMAD_BRAND.name) || 'Travel';
  var TM_JS = '/theme-manager.js?v=8';

  var CSS = ''
    + '.nxs-back{position:fixed;inset:0;top:0;right:0;bottom:0;left:0;background:rgba(10,14,22,.45);z-index:7000;display:none}'
    + '.nxs-back.open{display:block}'
    + '.nxs{position:fixed;top:0;right:0;bottom:0;width:min(420px,100%);z-index:7001;display:none;flex-direction:column;'
    +   'background:var(--color-background);color:var(--color-text);box-shadow:-8px 0 32px rgba(0,0,0,.18);'
    +   'font-family:var(--font-system);font-size:15px;line-height:1.45;text-align:left}'
    + '.nxs.open{display:flex}'
    + '.nxs-head{display:flex;align-items:center;gap:10px;padding:12px 12px 12px 20px;background:var(--color-surface);'
    +   'border-bottom:1px solid var(--color-border)}'
    + '.nxs-head h2{flex:1;margin:0;font-size:1.15rem;font-weight:700;color:var(--color-text)}'
    + '.nxs-x{width:44px;height:44px;border-radius:50%;border:0;background:transparent;color:var(--color-text);display:grid;'
    +   'place-items:center;cursor:pointer;font-size:24px;line-height:1}'
    + '.nxs-x:hover{background:var(--color-surface-alt)}'
    + '.nxs-body{flex:1;overflow:auto;padding:16px 16px 24px;display:flex;flex-direction:column;gap:14px;-webkit-overflow-scrolling:touch}'
    + '.nxs-card{background:var(--color-surface);border:1px solid var(--color-border);border-radius:var(--radius-card);padding:16px}'
    + '.nxs-card h3{margin:0 0 4px;font-size:.98rem;font-weight:700;color:var(--color-text)}'
    + '.nxs-note{margin:0 0 12px;font-size:.85rem;color:var(--color-text-muted)}'
    + '.nxs fieldset{border:0;margin:0;padding:0;min-width:0}'
    + '.nxs-seg{display:flex;gap:4px;padding:4px;border-radius:var(--radius-control);background:var(--color-surface-alt);'
    +   'border:1px solid var(--color-border)}'
    + '.nxs-seg label{flex:1;position:relative;display:block}'
    + '.nxs input.nxs-hide{position:absolute;opacity:0;width:1px;height:1px;margin:0;pointer-events:none}'
    + '.nxs-seg span{display:flex;align-items:center;justify-content:center;min-height:40px;padding:0 8px;border-radius:9px;'
    +   'font-weight:600;font-size:.9rem;color:var(--color-text-muted);cursor:pointer;text-align:center}'
    + '.nxs-seg input:checked+span{background:var(--color-primary);color:var(--color-on-primary)}'
    + '.nxs input.nxs-hide:focus-visible+span{outline:2px solid var(--color-primary);outline-offset:2px}'
    // the palette previews: a little page in each palette's colours
    + '.nxs-pals{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}'
    + '.nxs-pals.more{grid-template-columns:repeat(4,minmax(0,1fr));gap:8px;margin-top:12px}'
    + '.nxs-pal{position:relative;display:flex;flex-direction:column;gap:6px;cursor:pointer;min-width:0}'
    + '.nxs-sw{position:relative;display:block;height:58px;border-radius:12px;border:1px solid rgba(0,0,0,.12);overflow:hidden}'
    + '.more .nxs-sw{height:40px;border-radius:10px}'
    + '.nxs-sw i{position:absolute;display:block}'
    + '.nxs-sw .h{left:0;right:0;top:0;height:30%}'
    + '.nxs-sw .c{left:12%;right:12%;top:42%;bottom:14%;border-radius:5px}'
    + '.nxs-sw .a{right:18%;top:52%;width:16%;height:22%;border-radius:50%}'
    + '.nxs-sw .t{left:20%;top:56%;width:34%;height:12%;border-radius:3px}'
    + '.nxs-pal b{font-size:.8rem;font-weight:600;color:var(--color-text);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}'
    + '.more .nxs-pal b{font-size:.72rem;font-weight:500}'
    + '.nxs-pal input:checked+.nxs-sw{box-shadow:0 0 0 2px var(--color-surface),0 0 0 4px var(--color-primary)}'
    + '.nxs-pal input:checked+.nxs-sw::after{content:"\\2713";position:absolute;right:5px;top:3px;font-size:13px;font-weight:700;'
    +   'color:var(--color-on-primary);text-shadow:0 0 2px rgba(0,0,0,.5)}'
    + '.nxs-pal input:focus-visible+.nxs-sw{outline:2px solid var(--color-primary);outline-offset:4px}'
    + '.nxs details>summary{list-style:none;display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:44px;'
    +   'cursor:pointer;font-weight:700;font-size:.98rem;color:var(--color-text)}'
    + '.nxs details>summary::-webkit-details-marker{display:none}'
    + '.nxs details>summary::after{content:"";width:8px;height:8px;margin-right:6px;border-right:2px solid currentColor;'
    +   'border-bottom:2px solid currentColor;transform:rotate(45deg);transition:transform .15s}'
    + '.nxs details[open]>summary::after{transform:rotate(-135deg)}'
    + '.nxs details>summary:focus-visible{outline:2px solid var(--color-primary);outline-offset:2px;border-radius:6px}'
    // the custom colour editor
    + '.nxs-cols{display:grid;gap:8px;margin:4px 0 12px}'
    + '.nxs-col{display:flex;align-items:center;gap:12px;min-height:44px}'
    + '.nxs-col span{flex:1;font-weight:600;font-size:.9rem}'
    + '.nxs-col code{font:500 .82rem var(--font-mono);color:var(--color-text-muted)}'
    + '.nxs-col input{width:52px;height:36px;padding:2px;border:1px solid var(--color-border);border-radius:10px;'
    +   'background:var(--color-surface);cursor:pointer}'
    + '.nxs-warn{margin:0 0 10px;font-size:.85rem;color:#b45309}'
    + '.nxs-warn:empty{display:none}'
    + '.nxs-row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}'
    + '.nxs-btn{min-height:44px;padding:0 16px;border-radius:var(--radius-control);border:1px solid var(--color-border);'
    +   'background:var(--color-surface);color:var(--color-text);font:inherit;font-weight:600;font-size:.9rem;cursor:pointer}'
    + '.nxs-btn:hover:not(:disabled){border-color:var(--color-primary)}'
    + '.nxs-btn:disabled{opacity:.5;cursor:not-allowed}'
    + '.nxs-btn.primary{background:var(--color-primary);border-color:var(--color-primary);color:var(--color-on-primary)}'
    + '.nxs-btn.primary:hover:not(:disabled){background:var(--color-primary-strong)}'
    + '.nxs-admin{margin-top:14px;padding-top:14px;border-top:1px solid var(--color-border)}'
    + '.nxs-status{margin:0;font-size:.88rem;color:var(--color-text-muted);padding:0 4px}'
    + '.nxs-status:empty{display:none}.nxs-status.bad{color:#c0392b}'
    + '.nxs-link{display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:44px;color:var(--color-primary-text);'
    +   'font-weight:600;text-decoration:none}'
    + '.nxs-link::after{content:"\\203A";font-size:1.4rem;line-height:1}'
    + 'html.dark .nxs-warn{color:#f5b453}html.dark .nxs-status.bad{color:#ff8a80}'
    + '@media (max-width:600px){.nxs{top:auto;width:100%;max-height:88vh;border-radius:20px 20px 0 0;box-shadow:0 -8px 32px rgba(0,0,0,.2)}'
    +   '.nxs-head{border-radius:20px 20px 0 0}}';

  function el(tag, cls, text) {
    var e = document.createElement(tag);
    if (cls) e.className = cls;
    if (text) e.textContent = text;
    return e;
  }
  function card(title, note) {
    var c = el('section', 'nxs-card');
    if (title) c.appendChild(el('h3', '', title));
    if (note) c.appendChild(el('p', 'nxs-note', note));
    return c;
  }
  function load(src) {
    return new Promise(function (ok, fail) {
      var s = document.createElement('script');
      s.src = src;
      s.onload = ok;
      s.onerror = fail;
      document.head.appendChild(s);
    });
  }
  // theme-manager.js writes the card's theme; every page with the header has it, but load
  // it if one doesn't. (Its const isn't a property of window: ask for the name itself.)
  function tm() { return typeof ThemeManager !== 'undefined' ? ThemeManager : null; }
  function manager() {
    return tm() ? Promise.resolve(tm()) : load(TM_JS).then(tm);
  }
  // the admin's sign-in, as far as this browser knows (NomadAdmin in nomad-utils.js)
  function adminHinted() {
    if (typeof NomadAdmin !== 'undefined' && NomadAdmin.hinted) return NomadAdmin.hinted();
    try { return !!(sessionStorage.getItem('nomad_admin_hint') || localStorage.getItem('nomad_admin_hint') || sessionStorage.getItem('nomad_admin_token')); }
    catch (e) { return false; }
  }

  var ui = null, opener = null, morePalettes = null;

  // the variant on show now: the palette's dark or light colours
  function variantOf(p) { var d = T.isDark(); return T.complete(d ? p.dark : p.light, d); }

  // a small preview of a palette: its background, the header in its primary, a card in its
  // surface with a line of its text, and its accent
  function swatch(p) {
    var v = variantOf(p), sw = el('span', 'nxs-sw');
    sw.style.background = v.background;
    var parts = [['h', v.primary], ['c', v.surface], ['t', v.text], ['a', v.accent]];
    for (var i = 0; i < parts.length; i++) { var x = el('i', parts[i][0]); x.style.background = parts[i][1]; sw.appendChild(x); }
    sw.setAttribute('aria-hidden', 'true');
    return sw;
  }
  function choice(p, group, onPick) {
    var l = el('label', 'nxs-pal'), i = el('input', 'nxs-hide');
    i.type = 'radio';
    i.name = group;
    i.value = p.id;
    i.setAttribute('aria-label', p.name);
    i.addEventListener('change', function () { if (i.checked) onPick(p); });
    l.appendChild(i);
    l.appendChild(swatch(p));
    l.appendChild(el('b', '', p.name));
    l.title = p.name;
    return l;
  }

  // ---- Mode: Light / Dark / Match device
  function modeCard() {
    var c = card('Mode', 'Light, dark, or whatever this device is set to.');
    var seg = el('fieldset', 'nxs-seg');
    seg.setAttribute('aria-label', 'Mode');
    [['light', 'Light'], ['dark', 'Dark'], ['auto', 'Match device']].forEach(function (m) {
      var l = el('label'), i = el('input', 'nxs-hide'), s = el('span', '', m[1]);
      i.type = 'radio';
      i.name = 'nxs-mode';
      i.value = m[0];
      i.addEventListener('change', function () { if (i.checked) { T.setMode(m[0]); refresh(); } });
      l.appendChild(i);
      l.appendChild(s);
      seg.appendChild(l);
    });
    c.appendChild(seg);
    return c;
  }

  // ---- Palette: the six, and the older 28 under More palettes
  function paletteCard() {
    var c = card('Palette', 'Each has a light and a dark look.');
    var set = el('fieldset', 'nxs-pals');
    set.setAttribute('aria-label', 'Palette');
    set.setAttribute('data-nxs', 'six');
    for (var i = 0; i < T.palettes.length; i++) set.appendChild(choice(T.palettes[i], 'nxs-pal', pick));
    c.appendChild(set);
    var more = el('details');
    more.style.marginTop = '12px';
    more.appendChild(el('summary', '', 'More palettes'));
    var box = el('fieldset', 'nxs-pals more');
    box.setAttribute('aria-label', 'More palettes');
    box.setAttribute('data-nxs', 'more');
    var wait = el('p', 'nxs-note', 'Loading…');
    box.appendChild(wait);
    more.appendChild(box);
    // fetched the first time the list opens, not before
    more.addEventListener('toggle', function () {
      if (!more.open || morePalettes) return;
      morePalettes = [];
      fetch('/default-themes.json').then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); }).then(function (d) {
        box.removeChild(wait);
        (d && d.themes || []).forEach(function (t) {
          var p = T.fromCard(t.colors || {});
          if (!p) return;
          p.id = 't:' + String(t.id || '').slice(0, 40);
          p.name = String(t.name || 'Theme').slice(0, 40);
          morePalettes.push(p);
          box.appendChild(choice(p, 'nxs-pal', pick));
        });
        refresh();
      }).catch(function () {
        morePalettes = null;
        wait.textContent = "Couldn't load more palettes. Close this list and try again.";
      });
    });
    c.appendChild(more);
    return c;
  }
  function pick(p) {
    T.setPalette(p.id.indexOf('t:') === 0 ? { id: p.id, name: p.name, light: p.light, dark: p.dark } : p.id);
    refresh();
  }

  // ---- Custom colours: five colour inputs for the variant on show, starting from the
  // palette in use. Dragging a colour previews it; letting go keeps it.
  var FIELDS = [['primary', 'Primary'], ['accent', 'Accent'], ['background', 'Background'], ['surface', 'Cards and panels'], ['text', 'Text']];
  function customCard() {
    var c = el('section', 'nxs-card');
    var d = el('details');
    d.setAttribute('data-nxs', 'custom');
    d.appendChild(el('summary', '', 'Custom colours'));
    var note = el('p', 'nxs-note');
    note.setAttribute('data-nxs', 'which');
    d.appendChild(note);
    var cols = el('div', 'nxs-cols');
    FIELDS.forEach(function (f) {
      var l = el('label', 'nxs-col'), name = el('span', '', f[1]), code = el('code'), i = el('input');
      i.type = 'color';
      i.setAttribute('data-k', f[0]);
      i.addEventListener('input', function () { code.textContent = i.value; T.preview(edited()); warn(); });
      i.addEventListener('change', function () { code.textContent = i.value; T.setPalette(edited()); refresh(); });
      l.appendChild(name);
      l.appendChild(code);
      l.appendChild(i);
      cols.appendChild(l);
    });
    d.appendChild(cols);
    var w = el('p', 'nxs-warn');
    w.setAttribute('role', 'status');
    w.setAttribute('data-nxs', 'warn');
    d.appendChild(w);
    var row = el('div', 'nxs-row'), reset = el('button', 'nxs-btn', 'Reset these colours');
    reset.type = 'button';
    reset.setAttribute('data-nxs', 'reset');
    reset.addEventListener('click', function () {
      var cur = T.own(), base = cur && cur.from ? (T.byId(cur.from) || null) : null;
      T.setPalette(base ? base.id : null);
      refresh();
      say(base ? base.name + "'s own colours are back." : 'The colours are back to the palette in use.');
    });
    row.appendChild(reset);
    d.appendChild(row);
    c.appendChild(d);
    return c;
  }
  // the palette the inputs describe: the one in use, with this mode's colours from them
  function edited() {
    var cur = T.palette(), dark = T.isDark();
    var p = { id: 'custom', name: 'Custom', custom: true, from: cur.id === 'custom' ? cur.from : cur.id,
              light: T.complete(cur.light, false), dark: T.complete(cur.dark, true) };
    var v = dark ? p.dark : p.light;
    var ins = ui.panel.querySelectorAll('.nxs-col input');
    for (var i = 0; i < ins.length; i++) v[ins[i].getAttribute('data-k')] = ins[i].value;
    // muted text and borders follow the new text and background colours
    delete v.muted;
    delete v.border;
    return p;
  }
  // readable? text on the background, and on the cards
  function warn() {
    var v = {}, ins = ui.panel.querySelectorAll('.nxs-col input');
    for (var i = 0; i < ins.length; i++) v[ins[i].getAttribute('data-k')] = ins[i].value;
    var low = Math.min(T.contrast(v.text, v.background), T.contrast(v.text, v.surface));
    ui.panel.querySelector('[data-nxs="warn"]').textContent = low < 4.5
      ? 'The text may be hard to read on these colours (contrast ' + low.toFixed(1) + ':1; 4.5:1 reads well).' : '';
  }

  // ---- Your choice: back to the default, and for the admin, make this everyone's
  function choiceCard() {
    var c = card('Your choice');
    var note = el('p', 'nxs-note');
    note.setAttribute('data-nxs', 'whose');
    c.appendChild(note);
    var row = el('div', 'nxs-row'), b = el('button', 'nxs-btn', 'Use the default');
    b.type = 'button';
    b.setAttribute('data-nxs', 'default');
    b.addEventListener('click', function () {
      T.useDefault();
      refresh();
      say('Back to ' + NAME + "'s default look.");
      // the button is disabled now, which drops the focus: keep it in the panel
      ui.panel.querySelector('.nxs-x').focus();
    });
    row.appendChild(b);
    c.appendChild(row);
    if (adminHinted()) {
      var a = el('div', 'nxs-admin');
      a.appendChild(el('p', 'nxs-note', 'You are signed in as the admin. Make the palette and mode shown now the starting look for every device that has no choice of its own.'));
      var s = el('button', 'nxs-btn primary', "Save as everyone's default");
      s.type = 'button';
      s.setAttribute('data-nxs', 'save');
      s.addEventListener('click', saveDefault);
      a.appendChild(s);
      c.appendChild(a);
    }
    return c;
  }
  function saveDefault() {
    var b = ui.panel.querySelector('[data-nxs="save"]'), p = T.palette(), m = T.mode();
    b.disabled = true;
    say('Saving…');
    manager().then(function (TM) { return TM.saveCardDefault(p, m); }).then(function (r) {
      b.disabled = false;
      if (!r || !r.success) { say((r && r.message) || "Couldn't save it.", true); return; }
      // this browser now follows the card's theme, which is what it shows anyway
      T.useDefault();
      refresh();
      say(r.message);
    }, function () {
      b.disabled = false;
      say("Couldn't save it: the page couldn't load the code that does.", true);
    });
  }

  function adminCard() {
    var c = el('section', 'nxs-card');
    var a = el('a', 'nxs-link', 'Admin page');
    a.href = '/admin';
    c.appendChild(a);
    var n = el('p', 'nxs-note', 'Settings for the whole ' + NAME + ', for its owner. Asks for the admin password.');
    n.style.margin = '0';
    c.appendChild(n);
    return c;
  }

  function build() {
    var st = document.createElement('style');
    st.textContent = CSS;
    document.head.appendChild(st);
    var back = el('div', 'nxs-back');
    var panel = el('div', 'nxs');
    panel.setAttribute('role', 'dialog');
    panel.setAttribute('aria-modal', 'true');
    panel.setAttribute('aria-labelledby', 'nxs-title');
    var head = el('div', 'nxs-head');
    var h = el('h2', '', 'Appearance');
    h.id = 'nxs-title';
    var x = el('button', 'nxs-x', '×');
    x.type = 'button';
    x.setAttribute('aria-label', 'Close');
    x.addEventListener('click', close);
    head.appendChild(h);
    head.appendChild(x);
    var body = el('div', 'nxs-body');
    var status = el('p', 'nxs-status');
    status.setAttribute('role', 'status');
    body.appendChild(modeCard());
    body.appendChild(paletteCard());
    body.appendChild(customCard());
    body.appendChild(choiceCard());
    body.appendChild(status);
    body.appendChild(adminCard());
    panel.appendChild(head);
    panel.appendChild(body);
    back.addEventListener('click', close);
    document.body.appendChild(back);
    document.body.appendChild(panel);
    ui = { back: back, panel: panel, body: body, status: status };
  }

  function say(text, bad) {
    if (!ui) return;
    ui.status.textContent = text || '';
    ui.status.className = 'nxs-status' + (bad ? ' bad' : '');
  }

  // what the panel shows, from what NomadTheme says is in use
  function refresh() {
    if (!ui) return;
    var q = function (s) { return ui.panel.querySelector(s); };
    var m = T.mode(), p = T.palette(), dark = T.isDark(), mine = T.hasOwn();
    var radios = ui.panel.querySelectorAll('input[name="nxs-mode"]');
    for (var i = 0; i < radios.length; i++) radios[i].checked = radios[i].value === m;
    // previews follow the mode on show
    var labels = ui.panel.querySelectorAll('.nxs-pal');
    for (var j = 0; j < labels.length; j++) {
      var inp = labels[j].querySelector('input');
      var pal = T.byId(inp.value) || (morePalettes || []).filter(function (x) { return x.id === inp.value; })[0];
      if (pal) labels[j].replaceChild(swatch(pal), labels[j].querySelector('.nxs-sw'));
      inp.checked = inp.value === p.id;
    }
    // the colour inputs show the palette in use, in this mode
    var v = variantOf(p), ins = ui.panel.querySelectorAll('.nxs-col input');
    for (var k = 0; k < ins.length; k++) {
      var key = ins[k].getAttribute('data-k');
      ins[k].value = v[key];
      ins[k].previousSibling.textContent = v[key];
    }
    q('[data-nxs="which"]').textContent = (dark ? 'The dark colours' : 'The light colours') + ' of ' + p.name
      + '. Switch the mode to change the ' + (dark ? 'light' : 'dark') + ' ones. Text on buttons in the primary colour is picked to stay readable.';
    q('[data-nxs="reset"]').disabled = p.id !== 'custom';
    warn();
    q('[data-nxs="whose"]').textContent = mine
      ? 'This browser has its own look (' + p.name + '). It is kept here only; other devices are not affected.'
      : 'This browser shows ' + NAME + "'s default look (" + p.name + '), set by its owner.';
    q('[data-nxs="default"]').disabled = !mine;
  }

  function focusables() {
    return Array.prototype.filter.call(ui.panel.querySelectorAll('button,a[href],input,summary,select,textarea,[tabindex]'), function (e) {
      return !e.disabled && e.tabIndex >= 0 && (e.offsetParent !== null || e.classList.contains('nxs-hide'));
    });
  }
  // Escape closes; Tab stays inside the panel while it is open
  function onKey(e) {
    if (e.key === 'Escape') { e.preventDefault(); close(); return; }
    if (e.key !== 'Tab') return;
    var f = focusables();
    if (!f.length) return;
    var first = f[0], last = f[f.length - 1], at = document.activeElement;
    if (!ui.panel.contains(at)) { e.preventDefault(); first.focus(); }
    else if (e.shiftKey && at === first) { e.preventDefault(); last.focus(); }
    else if (!e.shiftKey && at === last) { e.preventDefault(); first.focus(); }
  }

  function open(from) {
    if (!ui) build();
    opener = from || document.activeElement;
    say('');
    refresh();
    ui.back.classList.add('open');
    ui.panel.classList.add('open');
    // on the document, not the panel: a button that turns disabled drops the focus to <body>
    document.addEventListener('keydown', onKey);
    var on = ui.panel.querySelector('input[name="nxs-mode"]:checked') || ui.panel.querySelector('.nxs-x');
    try { on.focus(); } catch (e) {}
    if (opener && opener.setAttribute) opener.setAttribute('aria-expanded', 'true');
  }

  function close() {
    if (!ui) return;
    // a colour being dragged when the panel closes: back to what is kept
    T.preview(null);
    ui.back.classList.remove('open');
    ui.panel.classList.remove('open');
    document.removeEventListener('keydown', onKey);
    if (opener && opener.setAttribute) opener.setAttribute('aria-expanded', 'false');
    if (opener && opener.focus) { try { opener.focus(); } catch (e) {} }
  }

  // another tab, or the device, changed the look while the panel is open
  // (not while a colour is being dragged here: that is this panel's own preview)
  window.addEventListener('nomad-theme', function () {
    var a = document.activeElement;
    if (a && a.type === 'color' && ui && ui.panel.contains(a)) return;
    if (ui && ui.panel.classList.contains('open')) refresh();
  });

  window.NomadSettings = { open: open, close: close };
})();
