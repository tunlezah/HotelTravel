// <!-- Version 1 -->
/* The settings panel behind the gear in the header (master.css "The header component").
 * theme-boot.js fetches this file the first time someone opens the panel, so pages don't
 * carry it until then. It is open to every visitor, with no sign-in: what a visitor picks
 * here is kept in this browser only (NomadTheme, theme-boot.js). Admin settings stay on the
 * admin page, behind the sign-in; the panel only links there.
 *
 * Built with DOM calls, no inline handlers: pages keep working under a strict policy. */
(function () {
  'use strict';
  if (window.NomadSettings) return;
  var T = window.NomadTheme;
  var NAME = (window.NOMAD_BRAND && window.NOMAD_BRAND.name) || 'Nomad';

  var CSS = ''
    + '.nxs-back{position:fixed;inset:0;top:0;right:0;bottom:0;left:0;background:rgba(10,14,22,.45);z-index:7000;display:none}'
    + '.nxs-back.open{display:block}'
    + '.nxs{position:fixed;top:0;right:0;bottom:0;width:min(420px,100%);z-index:7001;display:none;flex-direction:column;'
    +   'background:var(--color-background);color:var(--color-text);box-shadow:-8px 0 32px rgba(0,0,0,.18);'
    +   'font-family:var(--font-system);font-size:15px;line-height:1.45}'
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
    + '.nxs-seg{display:flex;gap:4px;padding:4px;border-radius:var(--radius-control);background:var(--color-surface-alt);'
    +   'border:1px solid var(--color-border);margin:0;min-width:0}'
    + '.nxs-seg label{flex:1;position:relative;display:block}'
    + '.nxs-seg input{position:absolute;opacity:0;width:1px;height:1px;margin:0}'
    + '.nxs-seg span{display:flex;align-items:center;justify-content:center;min-height:40px;padding:0 8px;border-radius:9px;'
    +   'font-weight:600;font-size:.9rem;color:var(--color-text-muted);cursor:pointer;text-align:center}'
    + '.nxs-seg input:checked+span{background:var(--color-primary);color:var(--color-on-primary)}'
    + '.nxs-seg input:focus-visible+span{outline:2px solid var(--color-primary);outline-offset:2px}'
    + '.nxs-row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}'
    + '.nxs-btn{min-height:44px;padding:0 16px;border-radius:var(--radius-control);border:1px solid var(--color-border);'
    +   'background:var(--color-surface);color:var(--color-text);font:inherit;font-weight:600;font-size:.9rem;cursor:pointer}'
    + '.nxs-btn:hover:not(:disabled){border-color:var(--color-primary)}'
    + '.nxs-btn:disabled{opacity:.5;cursor:not-allowed}'
    + '.nxs-btn.primary{background:var(--color-primary);border-color:var(--color-primary);color:var(--color-on-primary)}'
    + '.nxs-btn.primary:hover:not(:disabled){background:var(--color-primary-strong)}'
    + '.nxs-status{min-height:1.2em;margin:10px 0 0;font-size:.85rem;color:var(--color-text-muted)}'
    + '.nxs-status:empty{display:none}.nxs-status.bad{color:#c0392b}'
    + '.nxs-link{display:flex;align-items:center;justify-content:space-between;gap:8px;min-height:44px;color:var(--color-primary-text);'
    +   'font-weight:600;text-decoration:none}'
    + '.nxs-link::after{content:"\\203A";font-size:1.4rem;line-height:1}'
    + '@media (max-width:600px){.nxs{top:auto;width:100%;max-height:88vh;border-radius:20px 20px 0 0;box-shadow:0 -8px 32px rgba(0,0,0,.2)}'
    +   '.nxs-head{border-radius:20px 20px 0 0}}';

  function el(tag, cls, text) {
    var e = document.createElement(tag);
    if (cls) e.className = cls;
    if (text) e.textContent = text;
    return e;
  }

  var ui = null, opener = null;

  // Light / Dark / Match device: this browser's mode
  function modeCard() {
    var card = el('section', 'nxs-card');
    card.appendChild(el('h3', '', 'Mode'));
    card.appendChild(el('p', 'nxs-note', 'Light, dark, or whatever this device is set to.'));
    var seg = el('fieldset', 'nxs-seg');
    seg.setAttribute('aria-label', 'Mode');
    [['light', 'Light'], ['dark', 'Dark'], ['auto', 'Match device']].forEach(function (m) {
      var l = el('label'), i = el('input'), s = el('span', '', m[1]);
      i.type = 'radio';
      i.name = 'nxs-mode';
      i.value = m[0];
      i.addEventListener('change', function () { if (i.checked) { T.setMode(m[0]); refresh(); } });
      l.appendChild(i);
      l.appendChild(s);
      seg.appendChild(l);
    });
    card.appendChild(seg);
    return card;
  }

  // "Use the default": forget this browser's choices, back to the card's theme
  function defaultCard() {
    var card = el('section', 'nxs-card');
    card.appendChild(el('h3', '', 'Your choice'));
    var note = el('p', 'nxs-note');
    note.setAttribute('data-nxs', 'whose');
    card.appendChild(note);
    var row = el('div', 'nxs-row');
    var b = el('button', 'nxs-btn', 'Use the default');
    b.type = 'button';
    b.setAttribute('data-nxs', 'default');
    b.addEventListener('click', function () { T.useDefault(); refresh(); say('Back to ' + NAME + "'s default look."); });
    row.appendChild(b);
    card.appendChild(row);
    return card;
  }

  function adminCard() {
    var card = el('section', 'nxs-card');
    var a = el('a', 'nxs-link', 'Admin page');
    a.href = '/admin';
    card.appendChild(a);
    card.appendChild(el('p', 'nxs-note', 'Settings for the whole ' + NAME + ', for its owner. Asks for the admin password.'));
    card.lastChild.style.margin = '0';
    return card;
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
    body.appendChild(modeCard());
    body.appendChild(defaultCard());
    var status = el('p', 'nxs-status');
    status.setAttribute('role', 'status');
    body.appendChild(status);
    body.appendChild(adminCard());
    panel.appendChild(head);
    panel.appendChild(body);
    back.addEventListener('click', close);
    panel.addEventListener('keydown', onKey);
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
    var m = T.mode();
    var radios = ui.panel.querySelectorAll('input[name="nxs-mode"]');
    for (var i = 0; i < radios.length; i++) radios[i].checked = radios[i].value === m;
    var whose = ui.panel.querySelector('[data-nxs="whose"]');
    var mine = T.hasOwn();
    whose.textContent = mine
      ? 'This browser has its own look. It is kept here only, and other devices are not affected.'
      : 'This browser shows ' + NAME + "'s default look, set by its owner.";
    ui.panel.querySelector('[data-nxs="default"]').disabled = !mine;
  }

  function focusables() {
    return Array.prototype.filter.call(ui.panel.querySelectorAll('button,a[href],input,select,textarea,[tabindex]'), function (e) {
      return !e.disabled && e.offsetParent !== null && e.tabIndex >= 0;
    });
  }
  // Escape closes; Tab stays inside the panel while it is open
  function onKey(e) {
    if (e.key === 'Escape') { e.preventDefault(); close(); return; }
    if (e.key !== 'Tab') return;
    var f = focusables();
    if (!f.length) return;
    var first = f[0], last = f[f.length - 1];
    if (e.shiftKey && document.activeElement === first) { e.preventDefault(); last.focus(); }
    else if (!e.shiftKey && document.activeElement === last) { e.preventDefault(); first.focus(); }
  }

  function open(from) {
    if (!ui) build();
    opener = from || document.activeElement;
    say('');
    refresh();
    ui.back.classList.add('open');
    ui.panel.classList.add('open');
    var on = ui.panel.querySelector('input[name="nxs-mode"]:checked') || ui.panel.querySelector('.nxs-x');
    try { on.focus(); } catch (e) {}
    if (opener && opener.setAttribute) opener.setAttribute('aria-expanded', 'true');
  }

  function close() {
    if (!ui) return;
    ui.back.classList.remove('open');
    ui.panel.classList.remove('open');
    if (opener && opener.setAttribute) opener.setAttribute('aria-expanded', 'false');
    if (opener && opener.focus) { try { opener.focus(); } catch (e) {} }
  }

  // another tab, or the device, changed the look while the panel is open
  window.addEventListener('nomad-theme', function () { if (ui && ui.panel.classList.contains('open')) refresh(); });

  window.NomadSettings = { open: open, close: close };
})();
