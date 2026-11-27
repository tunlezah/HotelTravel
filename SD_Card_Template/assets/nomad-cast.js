/* nomad-cast.js - Play on TV (docs/play-on-tv.md): the TV button, the list of TVs, the remote.

   Travel does the casting (NomadCast.h): this page tells Travel which film and which TV, then
   asks Travel what the TV is doing. The phone never talks to the TV, so this works in any
   browser, an iPhone's included.

   A page gives it what it knows about its films (Movies and Shows do):
     NomadCast.init({
       item(),            the film the page is on: {path, title, cover, subs: [{path, label}]}
       start(),           where the phone is in it, in seconds
       subsOn(),          the phone's captions are on
       subIndex(),        which of item().subs the phone shows (-1 none)
       pausePhone(),      stop the phone's player (it saves its place)
       record(path, pos, dur),   save the TV's place as the phone's
       next(path),        the film after this one (Shows: the next episode), or null
     })
     NomadCast.attach(plyr)        the TV button in a player's controls
     NomadCast.open(item, start, subsOn)   the TV list for a film (an options popup's button)
   Elements with data-cast are shown when Play on TV is on. */
(function () {
  'use strict';

  var hooks = {};
  var enabledP = null;        // Promise<bool>
  var st = null, stAt = 0;    // the last status, and when it came (performance.now)
  var pollT = null, tickT = null, polling = false, pollFails = 0;
  var lastRecord = 0, lastPlay = null, recordedEnd = false;
  var remote = null, mini = null, sheet = null;
  var dragging = false;

  var ACTIVE = { connecting: 1, loading: 1, playing: 1, paused: 1, buffering: 1 };
  var name = function () { return window.NOMAD_NAME || 'Travel'; };

  /* our own drawing: a screen on a stand, a play mark in it */
  var ICON = '<svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true" focusable="false"><rect x="2.5" y="4.5" width="19" height="13" rx="2" fill="none" stroke="currentColor" stroke-width="2"/>' +
             '<path d="M8 21h8M12 17.5V21" stroke="currentColor" stroke-width="2" stroke-linecap="round"/><path d="M10 8.5v5l4.3-2.5z" fill="currentColor"/></svg>';

  var CSS = '' +
    '.nc-veil{position:fixed;inset:0;z-index:9600;background:rgba(0,0,0,.5);display:flex;align-items:flex-end;justify-content:center}' +
    '@media (min-width:700px){.nc-veil{align-items:center}}' +
    '.nc-sheet{background:var(--color-surface,#fff);color:var(--color-text,#1c2738);width:100%;max-width:460px;max-height:86vh;overflow:auto;box-sizing:border-box;' +
      'border-radius:18px 18px 0 0;padding:16px 16px calc(16px + env(safe-area-inset-bottom));box-shadow:0 -10px 40px rgba(0,0,0,.3);font-family:inherit}' +
    '@media (min-width:700px){.nc-sheet{border-radius:18px}}' +
    '.nc-h{display:flex;align-items:center;gap:10px;margin:0 0 4px;font-size:1.1rem;font-weight:700}' +
    '.nc-sub{color:var(--color-text-muted,#697386);font-size:.9rem;margin:0 0 12px;overflow-wrap:anywhere}' +
    '.nc-list{display:flex;flex-direction:column;gap:8px;margin:0 0 12px}' +
    '.nc-dev{display:flex;align-items:center;gap:12px;width:100%;text-align:left;padding:12px 14px;border-radius:12px;border:1px solid var(--color-border,#e2e6ef);' +
      'background:var(--color-surface-alt,#f8f9fb);color:inherit;font:inherit;cursor:pointer}' +
    '.nc-dev:hover,.nc-dev:focus-visible{border-color:var(--color-primary,#0878f9)}' +
    '.nc-dev b{display:block}.nc-dev small{color:var(--color-text-muted,#697386)}' +
    '.nc-dev svg{flex:0 0 auto;color:var(--color-primary,#0878f9);width:26px;height:26px}' +
    '.nc-note{color:var(--color-text-muted,#697386);font-size:.92rem;margin:4px 0 12px}' +
    '.nc-row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}' +
    '.nc-btn{flex:1 1 auto;min-height:44px;padding:10px 14px;border-radius:12px;border:1px solid var(--color-border,#e2e6ef);background:var(--color-surface-alt,#f8f9fb);' +
      'color:inherit;font:inherit;font-weight:600;cursor:pointer}' +
    '.nc-btn.primary{background:var(--color-primary,#0878f9);border-color:var(--color-primary,#0878f9);color:var(--color-on-primary,#fff)}' +
    '.nc-btn.danger{color:#dc3545}' +
    '.nc-btn[disabled]{opacity:.5;cursor:default}' +
    '.nc-remote{position:fixed;left:0;right:0;bottom:0;z-index:9300;display:flex;justify-content:center;pointer-events:none}' +
    '.nc-remote .nc-sheet{pointer-events:auto;max-height:none}' +
    '@media (min-width:700px){.nc-remote{bottom:16px}}' +
    '.nc-state{font-size:.92rem;color:var(--color-text-muted,#697386);margin:0 0 6px;min-height:1.2em}' +
    '.nc-state.err{color:#dc3545}' +
    '.nc-seek{width:100%;margin:6px 0 2px;accent-color:var(--color-primary,#0878f9)}' +
    '.nc-times{display:flex;justify-content:space-between;font-size:.82rem;color:var(--color-text-muted,#697386);font-variant-numeric:tabular-nums;margin:0 0 10px}' +
    '.nc-big{flex:0 0 auto;width:56px;height:56px;border-radius:50%;padding:0;display:inline-flex;align-items:center;justify-content:center;font-size:1.3rem}' +
    '.nc-ctl{justify-content:center;gap:14px;margin:0 0 12px}' +
    '.nc-vol{display:flex;align-items:center;gap:10px;margin:0 0 12px}.nc-vol input{flex:1;accent-color:var(--color-primary,#0878f9)}' +
    '.nc-x{margin-left:auto;background:none;border:0;color:inherit;font:inherit;font-size:1.4rem;line-height:1;padding:4px 8px;cursor:pointer}' +
    '.nc-mini{position:fixed;left:50%;transform:translateX(-50%);bottom:calc(14px + env(safe-area-inset-bottom));z-index:9300;display:flex;align-items:center;gap:10px;' +
      'max-width:min(92vw,460px);padding:10px 16px;border-radius:999px;border:0;background:var(--color-primary,#0878f9);color:var(--color-on-primary,#fff);font:inherit;font-weight:600;' +
      'box-shadow:0 6px 24px rgba(0,0,0,.25);cursor:pointer}' +
    '.nc-mini span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}' +
    '.plyr .nomad-cast-btn svg{width:18px;height:18px}';

  function css() {
    if (document.getElementById('nomad-cast-css')) return;
    var s = document.createElement('style');
    s.id = 'nomad-cast-css';
    s.textContent = CSS;
    document.head.appendChild(s);
  }

  function el(tag, attrs, text) {
    var e = document.createElement(tag);
    if (attrs) for (var k in attrs) {
      if (k === 'class') e.className = attrs[k];
      else if (k.indexOf('on') === 0) e.addEventListener(k.slice(2), attrs[k]);
      else e.setAttribute(k, attrs[k]);
    }
    if (text !== undefined) e.textContent = text;
    return e;
  }

  function clock(sec) {
    sec = Math.max(0, Math.floor(+sec || 0));
    var h = Math.floor(sec / 3600), m = Math.floor(sec / 60) % 60, s = sec % 60;
    return (h ? h + ':' + String(m).padStart(2, '0') : String(m)) + ':' + String(s).padStart(2, '0');
  }

  /* Travel's /api/cast/*: GET with no body, POST with body=JSON (the firmware's form style) */
  async function api(path, body) {
    var opts = body ? { method: 'POST', cache: 'no-store', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                        body: new URLSearchParams({ body: JSON.stringify(body) }) }
                    : { cache: 'no-store' };
    var r = await fetch(path, opts);
    var j = {};
    try { j = await r.json(); } catch (e) {}
    if (!r.ok) { var err = new Error(j.error || ('HTTP ' + r.status)); err.status = r.status; throw err; }
    return j;
  }

  function enabled() {
    if (!enabledP) {
      enabledP = api('/api/cast/status').then(function (j) {
        if (j && j.enabled) { take(j); return true; }
        return false;
      }).catch(function () { return false; });
    }
    return enabledP;
  }

  /* ---------------------------------------------------------- the TV list */

  function closeSheet() {
    if (sheet) { sheet.remove(); sheet = null; document.removeEventListener('keydown', onKey); }
  }
  function onKey(e) { if (e.key === 'Escape') closeSheet(); }

  async function open(item, start, subsOn, subIndex) {
    if (!item || !item.path) return;
    css();
    closeSheet();
    var list = el('div', { class: 'nc-list', role: 'list' });
    var note = el('p', { class: 'nc-note', 'aria-live': 'polite' }, 'Looking for TVs…');
    var again = el('button', { class: 'nc-btn', type: 'button' }, 'Search again');
    var cancel = el('button', { class: 'nc-btn', type: 'button', onclick: closeSheet }, 'Cancel');
    var box = el('div', { class: 'nc-sheet', role: 'dialog', 'aria-modal': 'true', 'aria-label': 'Play on TV' });
    var h = el('div', { class: 'nc-h' });
    h.innerHTML = ICON;
    h.appendChild(document.createTextNode('Play on TV'));
    box.appendChild(h);
    box.appendChild(el('p', { class: 'nc-sub' }, item.title || ''));
    box.appendChild(list);
    box.appendChild(note);
    var row = el('div', { class: 'nc-row' });
    row.appendChild(again);
    row.appendChild(cancel);
    box.appendChild(row);
    sheet = el('div', { class: 'nc-veil', onclick: function (e) { if (e.target === sheet) closeSheet(); } });
    sheet.appendChild(box);
    document.body.appendChild(sheet);
    document.addEventListener('keydown', onKey);

    var mine = sheet;
    var show = function (devs, scanning, err) {
      if (sheet !== mine) return;
      list.textContent = '';
      (devs || []).forEach(function (d) {
        var b = el('button', { class: 'nc-dev', type: 'button', role: 'listitem', 'data-ip': d.ip });
        b.innerHTML = ICON;
        var t = el('span');
        t.appendChild(el('b', null, d.name || d.ip));
        t.appendChild(el('small', null, [d.model, d.ip].filter(Boolean).join(' · ')));
        b.appendChild(t);
        b.addEventListener('click', function () { play(d, item, start, subsOn, subIndex); });
        list.appendChild(b);
      });
      if (err) note.textContent = err;
      else if (scanning) note.textContent = devs && devs.length ? 'Still looking…' : 'Looking for TVs…';
      else note.textContent = devs && devs.length ? '' : 'No TVs found. The TV has to be on the same WiFi as ' + name() + '.';
      again.disabled = !!scanning;
    };
    var search = async function (fresh) {
      for (var i = 0; i < 12 && sheet === mine; i++) {
        var j;
        try { j = await api('/api/cast/devices' + (fresh && i === 0 ? '?fresh=1' : '')); }
        catch (e) { show([], false, e.message); return; }
        show(j.devices, j.scanning);
        if (!j.scanning) return;
        await new Promise(function (r) { setTimeout(r, 1000); });
      }
    };
    again.addEventListener('click', function () { search(true); });
    search(false);
  }

  async function play(dev, item, start, subsOn, subIndex) {
    var subs = (item.subs || []);
    var pick = (subIndex >= 0 && subIndex < subs.length) ? subs[subIndex] : subs[0];
    var body = { device: dev.ip, file: item.path, title: item.title || '', start: Math.max(0, Math.floor(start || 0)) };
    if (pick) { body.sub = pick.path; body.subName = pick.label || ''; body.subOn = !!subsOn; }
    if (item.cover) body.image = item.cover;
    lastPlay = { body: body, item: item };
    try {
      await api('/api/cast/play', body);
    } catch (e) {
      if (sheet) { var n = sheet.querySelector('.nc-note'); if (n) n.textContent = e.message; }
      else if (remote) { remote.state.textContent = e.message; remote.state.classList.add('err'); }
      return;
    }
    closeSheet();
    try { if (hooks.pausePhone) hooks.pausePhone(); } catch (e) {}
    take({ enabled: true, state: 'connecting', busy: true, device: dev, file: item.path, title: item.title || '', time: body.start, duration: 0, hasSubs: !!pick, subs: !!(pick && subsOn) });
    recordedEnd = false;
    showRemote(true);
  }

  /* ---------------------------------------------------------- the remote */

  function take(j) {
    st = j;
    stAt = performance.now();
    render();
  }
  function now() {
    if (!st) return 0;
    var t = +st.time || 0;
    if (st.state === 'playing') t += (performance.now() - stAt) / 1000;
    if (st.duration > 0) t = Math.min(t, st.duration);
    return t;
  }

  function control(cmd, extra) {
    var body = Object.assign({ cmd: cmd }, extra || {});
    return api('/api/cast/control', body).then(function () { poll(true); }).catch(function (e) {
      if (remote) { remote.state.textContent = e.message; remote.state.classList.add('err'); }
    });
  }

  function buildRemote() {
    css();
    var r = {};
    r.root = el('div', { class: 'nc-remote' });
    var box = el('div', { class: 'nc-sheet', role: 'region', 'aria-label': 'TV remote' });
    var h = el('div', { class: 'nc-h' });
    h.innerHTML = ICON;
    r.where = el('span', null, 'On the TV');
    h.appendChild(r.where);
    h.appendChild(el('button', { class: 'nc-x', type: 'button', 'aria-label': 'Hide the remote', onclick: function () { showRemote(false); } }, '⌄'));
    box.appendChild(h);
    r.title = el('p', { class: 'nc-sub' });
    box.appendChild(r.title);
    r.state = el('p', { class: 'nc-state', 'aria-live': 'polite' });
    box.appendChild(r.state);
    r.seek = el('input', { class: 'nc-seek', type: 'range', min: '0', max: '0', step: '1', value: '0', 'aria-label': 'Place in the film' });
    r.seek.addEventListener('input', function () { dragging = true; r.cur.textContent = clock(r.seek.value); });
    r.seek.addEventListener('change', function () {
      dragging = false;
      var t = +r.seek.value;
      if (st) { st.time = t; stAt = performance.now(); }
      control('seek', { t: t });
    });
    box.appendChild(r.seek);
    var times = el('div', { class: 'nc-times' });
    r.cur = el('span', null, '0:00');
    r.dur = el('span', null, '');
    times.appendChild(r.cur);
    times.appendChild(r.dur);
    box.appendChild(times);
    var ctl = el('div', { class: 'nc-row nc-ctl' });
    r.back = el('button', { class: 'nc-btn nc-big', type: 'button', 'aria-label': 'Back 10 seconds' }, '↺');
    r.back.addEventListener('click', function () { control('seek', { t: Math.max(0, now() - 10) }); });
    r.pp = el('button', { class: 'nc-btn primary nc-big', type: 'button', 'aria-label': 'Pause' }, '❚❚');
    r.pp.addEventListener('click', function () {
      var playing = st && (st.state === 'playing' || st.state === 'buffering');
      if (st) { st.time = now(); stAt = performance.now(); st.state = playing ? 'paused' : 'playing'; render(); }
      control(playing ? 'pause' : 'play');
    });
    r.fwd = el('button', { class: 'nc-btn nc-big', type: 'button', 'aria-label': 'Forward 30 seconds' }, '↻');
    r.fwd.addEventListener('click', function () { control('seek', { t: now() + 30 }); });
    ctl.appendChild(r.back);
    ctl.appendChild(r.pp);
    ctl.appendChild(r.fwd);
    box.appendChild(ctl);
    var vol = el('div', { class: 'nc-vol' });
    r.mute = el('button', { class: 'nc-btn', type: 'button', style: 'flex:0 0 auto', 'aria-label': 'Mute' }, 'Mute');
    r.mute.addEventListener('click', function () { control('mute', { on: !(st && st.muted) }); });
    r.vol = el('input', { type: 'range', min: '0', max: '1', step: '0.05', value: '1', 'aria-label': 'TV volume' });
    r.vol.addEventListener('change', function () { control('volume', { level: +r.vol.value }); });
    vol.appendChild(r.mute);
    vol.appendChild(r.vol);
    box.appendChild(vol);
    var row = el('div', { class: 'nc-row' });
    r.subs = el('button', { class: 'nc-btn', type: 'button' }, 'Subtitles on');
    r.subs.addEventListener('click', function () { control('subs', { on: !(st && st.subs) }); });
    r.next = el('button', { class: 'nc-btn primary', type: 'button' }, 'Next episode on TV');
    r.next.addEventListener('click', playNext);
    r.retry = el('button', { class: 'nc-btn primary', type: 'button' }, 'Try again');
    r.retry.addEventListener('click', function () {
      if (lastPlay && st && st.device) play(st.device, lastPlay.item, lastPlay.body.start, lastPlay.body.subOn, -1);
    });
    r.stop = el('button', { class: 'nc-btn danger', type: 'button' }, 'Stop');
    r.stop.addEventListener('click', function () {
      recordNow(true);
      control('stop').then(function () { showRemote(false, true); });
    });
    row.appendChild(r.subs);
    row.appendChild(r.next);
    row.appendChild(r.retry);
    row.appendChild(r.stop);
    box.appendChild(row);
    r.root.appendChild(box);
    document.body.appendChild(r.root);
    return r;
  }

  function buildMini() {
    css();
    var m = el('button', { class: 'nc-mini', type: 'button', 'aria-label': 'Open the TV remote' });
    m.innerHTML = ICON;
    m.appendChild(el('span'));
    m.addEventListener('click', function () { showRemote(true); });
    document.body.appendChild(m);
    return m;
  }

  /* open (true) or hide (false) the remote. Hidden while something plays, a small button
     brings it back; gone (and no polling) once the TV has nothing of ours. */
  function showRemote(on, gone) {
    if (on) {
      if (!remote) remote = buildRemote();
      remote.root.style.display = '';
      if (mini) mini.style.display = 'none';
    } else if (remote) {
      remote.root.style.display = 'none';
    }
    if (gone) { if (mini) mini.style.display = 'none'; stopPolling(); }
    render();
    if (on || (st && ACTIVE[st.state])) startPolling();
  }

  function render() {
    if (!st) return;
    var active = !!ACTIVE[st.state];
    var remoteOpen = remote && remote.root.style.display !== 'none';
    if (!remoteOpen) {
      if (active) {
        if (!mini) mini = buildMini();
        mini.style.display = '';
        mini.querySelector('span').textContent = (st.device ? 'On ' + st.device.name + ': ' : 'On the TV: ') + (st.title || '');
      } else if (mini) {
        mini.style.display = 'none';
      }
      return;
    }
    var r = remote;
    r.where.textContent = st.device ? 'On ' + st.device.name : 'On the TV';
    r.title.textContent = st.title || '';
    var words = { connecting: 'Connecting to the TV…', loading: 'Starting the film on the TV…', buffering: 'Loading…',
                  playing: 'Playing', paused: 'Paused', ended: 'Finished', idle: 'Stopped', error: st.error || 'Something went wrong' };
    r.state.textContent = (st.error && st.state !== 'error') ? st.error : (words[st.state] || st.state);
    r.state.classList.toggle('err', st.state === 'error' || !!st.error);
    var dur = +st.duration || 0, t = now();
    r.seek.max = String(Math.max(1, Math.floor(dur)));
    r.seek.disabled = !(dur > 0) || !active;
    if (!dragging) { r.seek.value = String(Math.floor(t)); r.cur.textContent = clock(t); }
    r.dur.textContent = dur > 0 ? clock(dur) : '';
    var playing = st.state === 'playing' || st.state === 'buffering';
    r.pp.textContent = playing ? '❚❚' : '▶';
    r.pp.setAttribute('aria-label', playing ? 'Pause' : 'Play');
    r.pp.disabled = r.back.disabled = r.fwd.disabled = !active || st.state === 'connecting' || st.state === 'loading';
    if (st.volKnown && document.activeElement !== r.vol) r.vol.value = String(st.volume);
    r.mute.textContent = st.muted ? 'Unmute' : 'Mute';
    r.mute.setAttribute('aria-label', st.muted ? 'Unmute' : 'Mute');
    r.subs.style.display = st.hasSubs && active ? '' : 'none';
    r.subs.textContent = st.subs ? 'Subtitles off' : 'Subtitles on';
    var nxt = st.state === 'ended' && hooks.next ? safe(function () { return hooks.next(st.file); }) : null;
    r.next.style.display = nxt ? '' : 'none';
    r.next.textContent = nxt ? 'Next on TV: ' + (nxt.title || '') : '';
    r.retry.style.display = st.state === 'error' && lastPlay && lastPlay.body.file === st.file ? '' : 'none';
    r.stop.textContent = active ? 'Stop' : 'Close';
  }

  function safe(f) { try { return f(); } catch (e) { return null; } }

  function playNext() {
    var nxt = st && hooks.next ? safe(function () { return hooks.next(st.file); }) : null;
    if (!nxt || !st.device) return;
    var subOn = !!(st.hasSubs && st.subs);
    play(st.device, nxt, 0, subOn, -1);
  }

  /* the TV's place, saved as the phone's: every 10 s, and at the end */
  function recordNow(force) {
    if (!st || !hooks.record || !st.file || !(st.duration > 0)) return;
    var t = now();
    if (!force && performance.now() - lastRecord < 10000) return;
    lastRecord = performance.now();
    safe(function () { hooks.record(st.file, t, st.duration); });
  }

  async function poll(force) {
    if (polling && !force) return;
    polling = true;
    try {
      var j = await api('/api/cast/status');
      pollFails = 0;
      if (!j.enabled) { st = null; showRemote(false, true); return; }
      var was = st ? st.state : '';
      take(j);
      if (st.state === 'playing' || st.state === 'paused') recordNow(was !== st.state);
      if (st.state === 'ended' && !recordedEnd) { recordedEnd = true; if (st.duration > 0) safe(function () { hooks.record && hooks.record(st.file, st.duration, st.duration); }); }
      if (!ACTIVE[st.state] && (!remote || remote.root.style.display === 'none')) stopPolling();
    } catch (e) {
      pollFails++;
    } finally {
      polling = false;
    }
  }

  function startPolling() {
    if (pollT) return;
    var loop = function () {
      if (document.visibilityState !== 'hidden') poll(false);
      pollT = setTimeout(loop, pollFails ? Math.min(10000, 1500 * Math.pow(2, pollFails)) : 1500);
    };
    pollT = setTimeout(loop, 600);
    if (!tickT) tickT = setInterval(function () { if (st && st.state === 'playing') render(); }, 500);
  }
  function stopPolling() {
    if (pollT) { clearTimeout(pollT); pollT = null; }
    if (tickT) { clearInterval(tickT); tickT = null; }
  }
  document.addEventListener('visibilitychange', function () { if (document.visibilityState === 'visible' && pollT) poll(true); });

  /* ---------------------------------------------------------- what pages call */

  function init(h) {
    hooks = h || {};
    enabled().then(function (on) {
      document.querySelectorAll('[data-cast]').forEach(function (b) { b.style.display = on ? '' : 'none'; });
      if (on && st && ACTIVE[st.state]) { render(); startPolling(); }   // something of ours is on the TV
    });
  }

  function attach(player) {
    if (!player || player.__nomadCast) return;
    player.__nomadCast = true;
    enabled().then(function (on) {
      if (!on) return;
      var controls = player.elements && player.elements.controls;
      if (!controls) return;
      var btn = el('button', { type: 'button', class: 'plyr__controls__item plyr__control nomad-cast-btn', 'aria-label': 'Play on TV' });
      btn.innerHTML = ICON;
      btn.addEventListener('click', function (e) {
        e.stopPropagation();
        try { if (player.fullscreen && player.fullscreen.active) player.fullscreen.exit(); } catch (x) {}
        var item = safe(function () { return hooks.item && hooks.item(); });
        if (!item) return;
        open(item, safe(function () { return hooks.start ? hooks.start() : 0; }) || 0,
             !!safe(function () { return hooks.subsOn && hooks.subsOn(); }),
             safe(function () { return hooks.subIndex ? hooks.subIndex() : -1; }));
      });
      var fs = player.elements.buttons && player.elements.buttons.fullscreen;
      controls.insertBefore(btn, (fs && fs.parentNode === controls) ? fs : null);
    });
  }

  window.NomadCast = { init: init, attach: attach, open: open, enabled: enabled };
})();
