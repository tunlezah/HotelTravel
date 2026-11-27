// <!-- Version 6 -->

// trust badge next to the SD usage %. statTrusted is only true once a real scan
// has confirmed the fast stat figure (see the firmware's reconcileStatTrust)
function renderSdTrustBadge(statTrusted) {
  const badge = document.getElementById('sd-trust-badge');
  if (!badge) return;
  badge.style.display = 'inline-block';
  if (statTrusted) {
    badge.textContent = 'Verified';
    badge.style.background = 'var(--success)';
    badge.style.color = '#fff';
  } else {
    badge.textContent = 'Estimate';
    badge.style.background = 'var(--warning)';
    badge.style.color = '#212529';
  }
}

function renderSdUsage(total, used, statTrusted) {
  document.getElementById('sd-total').textContent = `of ${(total/1e9).toFixed(2)} GB`;
  document.getElementById('sd-used').textContent = `${(used/1e9).toFixed(2)} GB used`;
  const percent = total > 0 ? Math.round((used / total) * 100) : 0;
  document.getElementById('sd-bar').style.width = `${percent}%`;
  document.getElementById('sd-percent').textContent = `${percent}%`;
  const stripCard = document.getElementById('strip-card');
  if (stripCard) stripCard.textContent = `${percent}% full`;
  renderSdTrustBadge(statTrusted);
}

// Fetch SD card information (cached values - near-instant, safe to call often)
async function fetchSD() {
  try {
    const res = await fetch('/sdinfo');
    const { total, used, statTrusted } = await res.json();
    renderSdUsage(total, used, statTrusted);
  } catch (e) {
    console.error('Failed to fetch SD info:', e);
  }
}

function renderSdBreakdown(entries) {
  const table = document.getElementById('sd-breakdown-table');
  const body = document.getElementById('sd-breakdown-body');
  if (!table || !body) return;
  if (!entries || entries.length === 0) {
    table.style.display = 'none';
    return;
  }
  body.innerHTML = '';
  entries.forEach(e => {
    const tr = document.createElement('tr');
    for (const v of [e.dir, `${(e.bytes / 1e9).toFixed(2)} GB`, e.files]) {
      const td = document.createElement('td');
      td.textContent = v;
      tr.appendChild(td);
    }
    body.appendChild(tr);
  });
  table.style.display = '';
}

async function fetchSdBreakdown() {
  try {
    const res = await fetch('/api/sd-breakdown');
    const data = await res.json();
    renderSdBreakdown(data.breakdown);
    return data.scanning;
  } catch (e) {
    console.error('Failed to fetch SD breakdown:', e);
    return false;
  }
}

// full-card walk. the exact "how full is my card" answer - slow (10-20 min), also
// builds the folder-by-folder breakdown
async function triggerSDScan() {
  const msg = document.getElementById('sd-scan-msg');

  try {
    const res = await adminFetch('/api/sd-scan', { method: 'POST' });
    const data = await res.json().catch(() => ({}));

    if (res.status === 429) {
      if (msg) msg.textContent = data.message || 'A full scan ran recently. Try again later.';
      return;
    }
    if (res.status === 409) {
      // blocked because indexing or another scan is running, not an error
      if (msg) msg.textContent = data.error || 'Busy. Try again when the current scan finishes.';
      return;
    }
    if (!res.ok) {
      alert(data.error || "Couldn't start the scan.");
      return;
    }

    if (msg) msg.textContent = 'Card scan started.';

    // Poll until the scan finishes, then show results.
    const poll = async () => {
      const stillScanning = await fetchSdBreakdown();
      await fetchSD();
      if (stillScanning) {
        setTimeout(poll, 3000);
      } else if (msg) {
        msg.textContent = 'Scan complete.';
      }
    };
    setTimeout(poll, 2000);
  } catch (e) {
    console.error('SD scan error:', e);
    alert("Couldn't start the card scan.");
  }
}

// Check videos: reads every video's headers (never the video) and counts what will play
// badly. The file browser marks the same files with the same dot colours.

// [key, label, level]; level is the file browser's dot: bad won't play, warn some devices, slow
const VIDEO_CHECK_ROWS = [
  ['unreadable', "Can't read", 'bad'],
  ['oldVideo', "Won't play (old format)", 'bad'],
  ['highProfile', "Won't play (10-bit)", 'bad'],
  ['avi', "Won't play (AVI)", 'bad'],
  ['mkv', 'No iPhone (MKV)', 'warn'],
  ['dolby', 'No sound in Chrome', 'warn'],
  ['hevc', 'Not every browser (HEVC)', 'warn'],
  ['av1', 'Not older iPhones (AV1)', 'warn'],
  ['fragmented', "Won't seek in Firefox", 'warn'],
  ['indexEnd', 'Slow to start (index at end)', 'slow'],
  ['bigIndex', 'Slow to start (large index)', 'slow'],
  ['heavy', 'Heavy to stream', 'slow'],
  ['uhd', '4K', 'slow'],
];

function renderVideoCheck(d) {
  const msg = document.getElementById('video-check-msg');
  if (!msg) return;
  if (d.state === 'running') {
    msg.textContent = d.total ? `Scanning ${d.done.toLocaleString()} of ${d.total.toLocaleString()}` : 'Scanning';
    return;
  }
  if (d.state !== 'done' || !d.videos) { msg.textContent = ''; return; }
  const rows = VIDEO_CHECK_ROWS.filter(([k]) => d.counts && d.counts[k]);
  const issues = rows.reduce((n, [k]) => n + d.counts[k], 0);
  msg.innerHTML = '';
  const head = document.createElement('div');
  head.className = 'video-check-head';
  head.textContent = `${d.videos.toLocaleString()} videos, ` +
    (issues ? `${issues.toLocaleString()} ${issues === 1 ? 'issue' : 'issues'}.` : 'no issues.');
  msg.appendChild(head);
  if (!rows.length) return;
  const list = document.createElement('ul');
  list.className = 'video-check-list';
  for (const [k, label, level] of rows) {
    const li = document.createElement('li');
    const dot = document.createElement('span');
    dot.className = 'video-check-dot ' + level;
    const name = document.createElement('span');
    name.textContent = label;
    const n = document.createElement('span');
    n.className = 'video-check-n';
    n.textContent = d.counts[k].toLocaleString();
    li.append(dot, name, n);
    list.appendChild(li);
  }
  msg.appendChild(list);
}

// follow a running scan, then show what it found
async function followVideoCheck() {
  const btn = document.getElementById('video-check-btn');
  let d = {};
  try { d = await (await fetch('/api/video-check', { cache: 'no-store' })).json(); } catch (e) {}
  renderVideoCheck(d);
  if (btn) btn.disabled = d.state === 'running';
  if (d.state === 'running') setTimeout(followVideoCheck, 2000);
}

async function triggerVideoCheck() {
  const ok = confirm(
    'Check every video for playback problems?\n\n' +
    'Takes about a minute on a big card. Nothing gets changed.'
  );
  if (!ok) return;
  const msg = document.getElementById('video-check-msg');
  const res = await adminFetch('/api/video-check', { method: 'POST' });
  const data = await res.json().catch(() => ({}));
  if (!res.ok) { if (msg) msg.textContent = data.error || "Couldn't start the check."; return; }
  followVideoCheck();
}

followVideoCheck();

// Library index scan scope (indexing, not disk usage)

function onIndexScanScopeChange() {
  const scope = document.getElementById('index-scan-scope').value;
  const dirWrap = document.getElementById('index-scan-dir-wrap');
  if (!dirWrap) return;
  dirWrap.style.display = (scope === 'folder') ? '' : 'none';
  if (scope === 'folder') {
    populateIndexScanDirDropdown();
  }
}

// fills the "specific folder" dropdown from the real top-level listing, so "scan just
// Movies" works for any folder, not just the 6 known buckets
let indexScanDirDropdownLoaded = false;
async function populateIndexScanDirDropdown() {
  if (indexScanDirDropdownLoaded) return;
  const select = document.getElementById('index-scan-dir');
  if (!select) return;
  try {
    const res = await fetch('/listfiles?dir=/');
    const entries = await res.json();
    select.innerHTML = '';
    entries
      .filter(e => e.isDir)
      .map(e => e.name.replace(/\/$/, ''))
      .filter(name => !name.startsWith('.'))
      .sort((a, b) => a.localeCompare(b))
      .forEach(name => {
        const opt = document.createElement('option');
        opt.value = '/' + name;
        opt.textContent = name;
        select.appendChild(opt);
      });
    indexScanDirDropdownLoaded = true;
  } catch (e) {
    console.error('Failed to load folder list:', e);
  }
}

// polls /scan-status. /generate-media returns as soon as the index is queued and the
// worker only sets indexingInProgress a moment later, so wait for it to start, then finish
function fetchScanStatus() {
  return fetch('/scan-status').then(r => r.ok ? r.json() : null).catch(() => null);
}

async function waitForIndexingToFinish() {
  // phase 1: wait for the queued index to actually start
  const startDeadline = Date.now() + 30000;
  for (;;) {
    await new Promise(r => setTimeout(r, 1000));
    const data = await fetchScanStatus();
    if (!data) { if (Date.now() > startDeadline) return; continue; }
    if (data.indexingInProgress || data.indexingTasksActive) break; // running
    // not running and not queued: done or never started. wait out the deadline in case the worker is slow
    if (!data.requestIndexing && Date.now() > startDeadline) return;
  }
  // phase 2: wait for the run (and any queued follow-up) to drain

  for (;;) {
    await new Promise(r => setTimeout(r, 2000));
    const data = await fetchScanStatus();
    if (!data) return;
    if (!(data.indexingInProgress || data.indexingTasksActive || data.requestIndexing)) return;
  }
}

async function triggerIndexScan() {
  const scope = document.getElementById('index-scan-scope').value;
  const withSd = document.getElementById('index-scan-with-sd').checked;
  const msg = document.getElementById('generate-msg');

  try {
    if (scope === 'folder') {
      const dir = document.getElementById('index-scan-dir').value;
      if (!dir) {
        alert('Choose a folder first');
        return;
      }
      if (msg) msg.textContent = `Starting scan of ${dir}…`;
      const res = await adminFetch(`/api/reindex?path=${encodeURIComponent(dir)}`, { method: 'POST' });
      const data = await res.json().catch(() => ({}));
      if (!res.ok) {
        alert(data.error || "Couldn't start the scan.");
        return;
      }
      if (msg) msg.textContent = `Scan of ${dir} started.`;
    } else {
      await generateMediaJson();
    }

    if (withSd) {
      // full SD scan, only AFTER indexing finishes. never run both at once, they fight
      // over the SD and the heap
      await waitForIndexingToFinish();
      if (msg) msg.textContent = 'Index done. Starting the card scan…';
      await triggerSDScan();
    } else {
      setTimeout(() => { if (msg) msg.textContent = ''; }, 5000);
    }
  } catch (e) {
    console.error('Failed to start index scan:', e);
    if (msg) msg.textContent = "Couldn't start the scan.";
  }
}
// Theme management
const THEME_KEY = 'nomad_dark_mode';

// the colours themselves come from the theme (theme-boot.js sets them on <html>)
function applyThemeFlag(dark) {
  try {
    dark = !!dark;
    document.body.classList.toggle('dark', dark);
  } catch (e) {
    console.warn('applyThemeFlag failed', e);
  }
}

function initTheme() {
  applyThemeFlag(window.nomadIsDark ? nomadIsDark() : false);
}

// Initialize theme
if (document.readyState === 'loading') {
  window.addEventListener('DOMContentLoaded', initTheme);
} else {
  initTheme();
}

// another tab changing the theme reaches this page as nomad-dark too (theme-boot.js)
window.addEventListener('nomad-dark', (ev) => applyThemeFlag(ev.detail));

/* NomadCrypto (SHA-256, HMAC, PBKDF2) is in /assets/nomad-crypto.js, loaded before this file. */

/*RULES-BEGIN*/
// The admin password rules (plan 6.1 §4.2): long rather than complicated, NIST SP 800-63B
// style. Null when the password is fine, else what to change. The same text is in admin.js
// and in Nomad's own /setup page; tools/setuptest checks they stay the same.
const NOMAD_COMMON_PW = ['1234567890', '0123456789', '0987654321', '9876543210', '1234554321',
  'qwertyuiop', 'asdfghjkl;', '1q2w3e4r5t', '1qaz2wsx3edc', 'qwerty1234', 'qwerty12345',
  'password12', 'password123', 'password1234', 'passw0rd123', 'iloveyou12', 'abcdefghij',
  'letmein123', 'welcome123', 'changeme123', 'administrator', 'adminadmin', 'admin12345',
  'nomadnomad', 'jcorpnomad', 'nomadadmin', 'nomad12345', 'jcorp_nomad', 'changebeforecompile',
  'superman123', 'football123', 'baseball123', 'princess123', 'sunshine123', 'trustno1234'];
function nomadPwProblem(pw, ssid, wifiPw) {
  if (pw.length < 10) return 'Use at least 10 characters. Four or more words in a row is easy to remember and hard to guess.';
  if (pw.length > 64) return 'Use at most 64 characters.';
  const low = pw.toLowerCase();
  if (NOMAD_COMMON_PW.indexOf(low) >= 0) return 'That password is one of the most common. Choose another.';
  if (/^(.)\1*$/.test(pw)) return 'One character over and over is easy to guess.';
  if (ssid && low === String(ssid).toLowerCase()) return "Don't use the WiFi name.";
  if (wifiPw && pw === wifiPw) return 'Guests know the WiFi password: choose a different admin password.';
  return null;
}
/*RULES-END*/
// the hotspot passwords Nomad refuses (NomadSetup.h's list): published, or guessed first
const NOMAD_PUBLISHED_WIFI_PW = ['password', 'password1', '12345678', '123456789', '1234567890', '00000000',
  '11111111', '88888888', '87654321', 'qwertyui', 'qwerty123', 'iloveyou', 'jcorp_nomad', 'jcorpnomad',
  'nomad123', 'nomadnomad', 'changebeforecompile'];
const wifiPwPublished = (pw, ssid) => NOMAD_PUBLISHED_WIFI_PW.indexOf(String(pw).toLowerCase()) >= 0 ||
  (!!ssid && String(pw).toLowerCase() === String(ssid).toLowerCase());
// a hotspot password like the one Nomad makes itself: 12 letters, xxxx-xxxx-xxxx, no i, l or o
function makeWifiPassword() {
  const letters = 'abcdefghjkmnpqrstuvwxyz', out = [];
  const buf = new Uint8Array(64);
  crypto.getRandomValues(buf);
  for (let i = 0; i < buf.length && out.length < 12; i++) {
    if (buf[i] >= 253) continue;          // 253 = 11 * 23: no letter likelier than another
    out.push(letters[buf[i] % 23]);
  }
  return out.slice(0, 4).join('') + '-' + out.slice(4, 8).join('') + '-' + out.slice(8, 12).join('');
}

// The sign-in is an HttpOnly cookie Nomad sets, sent with X-Nomad-Admin on every admin
// request (NomadAdmin in nomad-utils.js), so the device enforces the password, not just this
// page, and no script here can read the token. Firmware from before cookies hands the token
// over instead, kept for this tab only.

// Sign in without sending the password: Nomad hands out a one-time challenge and gets back
// HMAC(key, challenge), key = PBKDF2 of the password with the card's salt. A card still on
// the old scheme takes the password once as typed and upgrades it.
async function signIn(password, remember) {
  const ch = await (await fetch('/auth/challenge', { cache: 'no-store' })).json();
  let body;
  if (ch.mode === 'v2') {
    const key = NomadCrypto.pbkdf2(NomadCrypto.utf8(password), NomadCrypto.unhex(ch.salt), ch.iter);
    body = { nonce: ch.nonce, proof: NomadCrypto.hex(NomadCrypto.hmac(key, NomadCrypto.unhex(ch.nonce))), remember };
  } else {
    body = { password, remember };
  }
  // the token as an HttpOnly cookie, and this phone's time (it keeps the 30 days close to real days)
  body.cookie = true;
  body.t = Date.now();
  const res = await fetch('/auth/login', { method: 'POST', cache: 'no-store',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: new URLSearchParams({ body: JSON.stringify(body) }) });
  let j = {};
  try { j = await res.json(); } catch (e) {}
  return { status: res.status, token: j.token, ok: !!j.ok, kept: !!j.kept, wait: j.wait || +(res.headers.get('Retry-After') || 0) };
}

// use for any request that changes device state (restart, settings, LEDs). Carries the
// sign-in, asks for the password again where Nomad wants it (NomadAdmin.fetch), and re-shows
// the sign-in box if the server rejects the session
async function adminFetch(url, opts = {}) {
  const res = await NomadAdmin.fetch(url, opts);
  if (res.status === 401) {
    NomadAdmin.signedOut();
    const overlay = document.getElementById('auth-overlay');
    if (overlay) overlay.classList.remove('hidden');
  }
  return res;
}

// Settings management
// until the real settings arrive, a save would write the markup defaults over them
let settingsLoaded = false;
async function loadSettings(attempt = 0) {
  try {
    // authed: the firmware only reveals the wifi password to the admin
    const res = await adminFetch('/settings', { cache: 'no-store' });
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const s = await res.json();

    // RGB settings
    if (s.rgbMode !== undefined) {
      ledMode = s.rgbMode;
      updateModeUI(ledMode);
    }
    if (s.rgbColor !== undefined) {
      document.getElementById('led-color').value = s.rgbColor;
    }

    // WiFi settings
    if (s.wifiSSID !== undefined) {
      document.getElementById('ssid').value = s.wifiSSID;
    }
    if (s.wifiPassword !== undefined && s.wifiPassword !== '__set__') {
      document.getElementById('wifi-password').value = s.wifiPassword;
    }

    // brightness 0-100, clamp it (old settings files can still hold 230)
    if (s.brightness !== undefined) {
      const b = Math.max(1, Math.min(100, parseInt(s.brightness, 10) || 100));
      document.getElementById('brightness').value = b;
      updateBrightnessLabel(b);
    }

    // Auto-generate
    if (s.autoGenerateMedia !== undefined) {
      isAutoGenerate = s.autoGenerateMedia;
      document.getElementById('auto-generate').checked = isAutoGenerate;
    }

    // Screen flip (180° rotation)
    if (s.flipScreen !== undefined) {
      document.getElementById('flip-screen').checked = !!s.flipScreen;
    }
    // QR code on the main screen, on unless the firmware says otherwise
    const qrEl = document.getElementById('screen-qr');
    if (qrEl) qrEl.checked = (s.screenQr !== undefined) ? !!s.screenQr : true;

    // TV support (DLNA), default on when the firmware doesn't report it
    const dlnaEl = document.getElementById('dlna-enabled');
    if (dlnaEl) dlnaEl.checked = (s.dlnaEnabled !== undefined) ? !!s.dlnaEnabled : true;
    // ...and on the home network in WiFi Mode: off unless asked for (older firmware: no row)
    const dlnaStaEl = document.getElementById('dlna-sta');
    if (dlnaStaEl) { dlnaStaEl.checked = !!s.dlnaSta; dlnaStaEl.closest('.adm-row').hidden = s.dlnaSta === undefined; }
    // Play on TV (docs/play-on-tv.md): rows only on firmware that has it
    const castEl = document.getElementById('cast-enabled'), castHostEl = document.getElementById('cast-host');
    if (castEl) {
      const has = s.castEnabled !== undefined;
      document.getElementById('cast-row').hidden = !has;
      document.getElementById('cast-host-row').hidden = !has || !s.castEnabled;
      castEl.checked = !!s.castEnabled;
      if (castHostEl && document.activeElement !== castHostEl) castHostEl.value = s.castHost || '';
    }

    // captive DNS mode (WiFi Mode popup checkbox), default targeted
    const dnsEl = document.getElementById('wifi-dns-catchall');
    if (dnsEl) dnsEl.checked = !!s.dnsCatchAll;

    settingsLoaded = true;

    // Check authentication
    if (typeof requireAdminAuth === 'function') {
      await requireAdminAuth(s);
    }

  } catch (e) {
    console.error('Failed to load settings:', e);
    // a busy Nomad answers 503 now and then: ask again, a little later each time
    if (!settingsLoaded && attempt < 6) setTimeout(() => loadSettings(attempt + 1), 1500 * (attempt + 1));
  }
}

async function saveSettings() {
  if (!settingsLoaded) {
    alert("Settings haven't loaded. Try again.");
    loadSettings();
    return;
  }
  try {
    // hotspot name and password are only sent from updateWiFiSettings. sending them here
    // blanks the password if the page loaded before signing in
    const settings = {
      rgbMode: ledMode,
      rgbColor: document.getElementById('led-color').value,
      brightness: parseInt(document.getElementById('brightness').value),
      autoGenerateMedia: document.getElementById('auto-generate').checked,
      flipScreen: document.getElementById('flip-screen').checked,
      screenQr: document.getElementById('screen-qr') ? document.getElementById('screen-qr').checked : true,
      dlnaEnabled: document.getElementById('dlna-enabled') ? document.getElementById('dlna-enabled').checked : true
    };
    const dlnaStaEl = document.getElementById('dlna-sta');
    if (dlnaStaEl && !dlnaStaEl.closest('.adm-row').hidden) settings.dlnaSta = dlnaStaEl.checked;

    const res = await adminFetch('/settings', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({
        'body': JSON.stringify(settings)
      })
    });

    if (!res.ok) {
      console.error('Failed to save settings');
      alert("Couldn't save. Try again.");
    }
  } catch (e) {
    console.error('Error saving settings:', e);
    alert("Couldn't save. Try again.");
  }
}

// RGB LED controls
let ledMode = 'off';

function updateModeUI(mode) {
  const buttons = {
    off: document.getElementById('mode-off'),
    solid: document.getElementById('mode-solid'),
    rainbow: document.getElementById('mode-rainbow')
  };

  // Reset all buttons
  Object.values(buttons).forEach(btn => {
    if (btn) {
      btn.classList.remove('btn-primary', 'btn-success', 'btn-secondary');
      btn.classList.add('btn-secondary');
    }
  });

  // the chosen one lit
  if (buttons[mode]) {
    buttons[mode].classList.remove('btn-secondary');
    buttons[mode].classList.add('btn-primary');
  }

  ledMode = mode;
}

async function sendModeToServer(mode) {
  try {
    if (mode === 'off') {
      await adminFetch('/led/onoff', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ enabled: false })
      });
    } else if (mode === 'solid') {
      await adminFetch('/led/onoff', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ enabled: true })
      });
    } else if (mode === 'rainbow') {
      await adminFetch('/led/rainbow', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' }
      });
    }
  } catch (e) {
    console.error('Failed to send mode to server:', e);
  }
}

async function sendColorToServer(color) {
  try {
    await adminFetch('/led/color', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ color: color })
    });
  } catch (e) {
    console.error('Failed to send color to server:', e);
  }
}

// Admin password functions
// The key is derived here from the password and a fresh salt; only the key goes to Nomad
// (POST /auth/password). This device stays signed in, every other one signs in again.
async function postPassword(body) {
  return adminFetch('/auth/password', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: new URLSearchParams({ body: JSON.stringify(body) }) });
}
async function updateAdminPassword() {
  const newPw = document.getElementById('new-password').value;
  const confirmPw = document.getElementById('confirm-password').value;
  const msg = document.getElementById('password-msg');
  const say = (t) => { if (msg) msg.textContent = t; else alert(t); };
  if (newPw !== confirmPw) { say("The two passwords don't match."); return; }
  const ssidEl = document.getElementById('ssid'), wifiEl = document.getElementById('wifi-password');
  const problem = nomadPwProblem(newPw, ssidEl ? ssidEl.value : '', wifiEl ? wifiEl.value : '');
  if (problem) { say(problem); return; }
  try {
    const salt = crypto.getRandomValues(new Uint8Array(16)), iter = 10000;
    const key = NomadCrypto.pbkdf2(NomadCrypto.utf8(newPw), salt, iter);
    const keep = NomadAdmin.kept();
    let res = await postPassword({ salt: NomadCrypto.hex(salt), iter, key: NomadCrypto.hex(key), remember: keep, cookie: true });
    if (res.status === 404) {
      // older firmware without /auth/password: send it to /settings, it hashes it there
      res = await adminFetch('/settings', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams({ body: JSON.stringify({ adminPassword: newPw }) }) });
      if (res.ok) { NomadAdmin.signedOut(); say('Password set. Sign in with it.'); location.reload(); return; }
    }
    if (!res.ok) { say(`${NOMAD_NAME} refused (HTTP ${res.status}).`); return; }
    const j = await res.json().catch(() => ({}));
    if (j.token || j.ok) NomadAdmin.signedIn(j.token, j.token ? false : j.kept);   // a token: firmware before cookies
    document.getElementById('new-password').value = '';
    document.getElementById('confirm-password').value = '';
    say('Password set. Other devices need to sign in again.');
    loadSettings();
    refreshSessionInfo();
  } catch (e) {
    console.error('Error updating admin password:', e);
    say("Couldn't reach " + NOMAD_NAME + ".");
  }
}

// who is signed in, for the password card
async function refreshSessionInfo() {
  const el = document.getElementById('session-info');
  const outBtns = document.getElementById('signout-buttons');
  if (!el) return;
  try {
    const r = await fetch('/auth/sessions', { cache: 'no-store', headers: NomadAdmin.headers() });
    if (!r.ok) { el.textContent = ''; if (outBtns) outBtns.hidden = true; return; }
    const j = await r.json();
    const chip = document.getElementById('account-btn');
    if (j.mode === 'none') {
      el.textContent = 'No password set (older firmware): anyone on the WiFi can change these settings. Update the firmware.';
      if (outBtns) outBtns.hidden = true;
      if (chip) chip.hidden = true;
      return;
    }
    const kept = j.me ? !!j.me.kept : NomadAdmin.kept();
    if (chip) { chip.hidden = false; chip.textContent = kept ? 'Signed in (kept)' : 'Signed in'; }
    el.textContent = `Signed in on ${j.signedIn} device${j.signedIn === 1 ? '' : 's'}. ` +
      (kept ? `This one stays signed in for up to ${j.cookie ? '30 days' : 'a while'}.` : 'This one until you close the tab, or an hour unused.');
    if (outBtns) outBtns.hidden = false;
  } catch (e) { el.textContent = ''; }
}
async function signOut(all) {
  if (all && !confirm('Sign out every device, this one included?')) return;
  try {
    await fetch('/auth/logout', { method: 'POST', headers: NomadAdmin.headers({ 'Content-Type': 'application/x-www-form-urlencoded' }),
      body: new URLSearchParams({ body: JSON.stringify({ all: !!all }) }) });
  } catch (e) {}
  NomadAdmin.signedOut();
  location.reload();
}

// WiFi settings
// Hotspot name and password, saved on their own. WPA2 needs 8-63 characters; empty means
// an open hotspot, which needs a confirm.
async function updateWiFiSettings() {
  const ssid = document.getElementById('ssid').value.trim();
  const wifiPassword = document.getElementById('wifi-password').value;
  const msg = document.getElementById('wifi-msg');
  const say = (t) => { if (msg) msg.textContent = t; else alert(t); };
  if (!ssid || ssid.length > 32) { say('The network name needs 1 to 32 characters.'); return; }
  if (wifiPassword && (wifiPassword.length < 8 || wifiPassword.length > 63)) { say('A WiFi password needs 8 to 63 characters.'); return; }
  if (wifiPassword && wifiPwPublished(wifiPassword, ssid)) { say('That WiFi password is published or easy to guess. Choose another.'); return; }
  const open = !wifiPassword;
  if (open && !confirm('Leave the password empty? Anyone nearby can join ' + NOMAD_NAME + '\'s WiFi.')) return;
  const body = { wifiSSID: ssid };
  if (open) { body.wifiPassword = ''; body.wifiOpen = true; } else body.wifiPassword = wifiPassword;
  try {
    const res = await adminFetch('/settings', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({ body: JSON.stringify(body) }) });
    say(res.ok ? 'Saved. Takes effect after a restart.' : `${NOMAD_NAME} refused (HTTP ${res.status}).`);
  } catch (e) { say("Couldn't reach " + NOMAD_NAME + "."); }
}

// Brightness control
function setBrightness(val) {
  const brightnessValue = parseInt(val);
  return adminFetch('/brightness', {
    method: 'POST',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: new URLSearchParams({
      'body': JSON.stringify({ value: brightnessValue })
    })
  }).catch(e => console.error('Failed to set brightness:', e));
}

function updateBrightnessLabel(val) {
  const pct = Math.max(0, Math.min(100, parseInt(val, 10) || 0));
  document.getElementById('brightness-percent').textContent = `${pct}%`;
  // paint the used part blue via the element's own background so it repaints while dragging
  const slider = document.getElementById('brightness');
  if (slider) {
    slider.style.background =
      `linear-gradient(to right, var(--primary) 0 ${pct}%, var(--card-border) ${pct}% 100%)`;
  }
}

// Media generation
async function generateMediaJson() {
  try {
    const msg = document.getElementById('generate-msg');
    msg.textContent = 'Starting…';
    const res = await adminFetch('/generate-media', { method: 'POST' });
    // show what Nomad actually answered, busy and refused aren't "started"
    msg.textContent = res.ok ? 'Indexing started.'
      : res.status === 409 ? 'An index or card scan is already running.'
      : res.status === 401 ? 'Sign in first.'
      : `${NOMAD_NAME} didn't start it (HTTP ${res.status}).`;
    if (res.ok) setTimeout(() => { msg.textContent = ''; }, 8000);
  } catch (e) {
    console.error('Failed to generate media:', e);
    document.getElementById('generate-msg').textContent = "Couldn't start the scan.";
  }
}

// Auto-generate toggle
let isAutoGenerate = false;

// Console functionality
/* The log: Nomad's entries (/console-logs, the last 50) merged with this page's notes.
   Lines are set as text, never HTML: messages carry guest-chosen file names. Nomad stamps
   entries with its uptime, so they show as "5 min ago". */
let serverLog = [], serverNow = 0, serverAt = 0;   // entries, Nomad's uptime when fetched, and our clock then
let consoleLines = [];                              // this page's notes: { msg, type, at }
const maxConsoleLines = 30;

function addConsoleLog(message, type = 'info') {
  consoleLines.push({ msg: String(message), type, at: Date.now() });
  if (consoleLines.length > maxConsoleLines) consoleLines = consoleLines.slice(-maxConsoleLines);
  renderLog();
}
function updateConsoleDisplay() { renderLog(); }   // kept: older code calls it

function agoText(ms) {
  const s = Math.max(0, Math.round(ms / 1000));
  if (s < 45) return 'just now';
  if (s < 3600) return Math.round(s / 60) + ' min ago';
  if (s < 86400) return Math.round(s / 3600) + ' h ago';
  return Math.round(s / 86400) + ' d ago';
}
function logLines() {
  const nowServer = serverNow + (Date.now() - serverAt);
  const lines = serverLog.map(l => {
    const msg = String(l.message || '');
    const media = /^\[?[\d:APM\s]*\]?\s*Playing:|\[Media\]$/.test(msg);
    return { msg, type: media ? 'media' : (l.type || 'info'), when: serverNow ? agoText(nowServer - (l.timestamp || 0)) : '' };
  });
  return lines.concat(consoleLines.map(l => ({ msg: l.msg, type: l.type, when: agoText(Date.now() - l.at) })));
}
function renderLog(force) {
  const box = document.getElementById('console-output');
  if (!box || (!force && !box.offsetParent)) return;           // not on screen: nothing to draw
  const filter = (document.getElementById('log-filter') || {}).value || 'all';
  const follow = !document.getElementById('log-follow') || document.getElementById('log-follow').checked;
  const keep = filter === 'problems' ? (l) => l.type === 'error' || l.type === 'warning'
             : filter === 'media' ? (l) => l.type === 'media' : () => true;
  const frag = document.createDocumentFragment();
  const shown = logLines().filter(keep);
  for (const l of shown) {
    const row = document.createElement('div');
    row.className = 'ln ' + l.type;
    if (l.when && !/^\[/.test(l.msg)) { const t = document.createElement('span'); t.className = 't'; t.textContent = l.when; row.appendChild(t); }
    row.appendChild(document.createTextNode(l.msg));
    frag.appendChild(row);
  }
  if (!shown.length) { const row = document.createElement('div'); row.className = 'ln'; row.textContent = 'Nothing to show'; frag.appendChild(row); }
  box.replaceChildren(frag);
  if (follow) box.scrollTop = box.scrollHeight;
}
function copyLog() {
  const text = logLines().map(l => (l.when ? l.when + '  ' : '') + l.msg).join('\n');
  // navigator.clipboard is https-only, so use a hidden textarea and execCommand('copy')
  const ta = document.createElement('textarea');
  ta.value = text; ta.style.position = 'fixed'; ta.style.opacity = '0';
  document.body.appendChild(ta); ta.select();
  let ok = false;
  try { ok = document.execCommand('copy'); } catch (e) {}
  ta.remove();
  addConsoleLog(ok ? 'Log copied.' : "Can't copy here. Long-press the log to select it.", ok ? 'success' : 'warning');
}
// the icon-only buttons (data-icon) get their icon
document.addEventListener('DOMContentLoaded', () => {
  if (window.NomadIcons) document.querySelectorAll('[data-icon]').forEach((b) => { b.innerHTML = NomadIcons.svg(b.dataset.icon, 17); });
});

document.addEventListener('DOMContentLoaded', () => {
  const f = document.getElementById('log-filter');
  if (f) f.addEventListener('change', () => renderLog(true));
});

// true while a scan/index is running - the adaptive poll below speeds up when it is
let indexingActive = false;

async function refreshConsole() {
  try {
    // Fetch scan status
    const res = await fetch('/scan-status');
    if (res.ok) {
      const data = await res.json();

      // Update status display
      document.getElementById('scan-status-text').textContent = data.status || 'Idle';
      document.getElementById('scan-mode-text').textContent = data.mode || '—';
      document.getElementById('scan-queue-depth').textContent = data.queueDepth || '0';

      // Update scanning animation
      const statusElement = document.getElementById('scan-status-text');
      if (data.status && data.status.toLowerCase().includes('scanning')) {
        statusElement.classList.add('scanning');
      } else {
        statusElement.classList.remove('scanning');
      }

      // Library Index progress bar
      indexingActive = !!(data.indexingInProgress || data.indexingTasksActive);
      const stripIndex = document.getElementById('strip-index');
      if (stripIndex) stripIndex.textContent = indexingActive
        ? (data.totalBuckets > 0 ? `${data.progressPercent}%` : 'Working…') : (data.status || 'Idle');
      const wrap = document.getElementById('index-progress-wrap');
      const text = document.getElementById('index-progress-text');
      const bar = document.getElementById('index-progress-bar');
      if (wrap && text && bar) {
        if (indexingActive) {
          wrap.style.display = '';
          const label = data.currentPath ? data.currentPath.replace(/^\//, '') || 'root' : 'library';
          if (data.totalBuckets > 0) {
            text.textContent = `Indexing: ${label} (${data.currentBucketNum}/${data.totalBuckets}) ${data.progressPercent}%`;
            bar.style.width = `${data.progressPercent}%`;
          } else {
            text.textContent = `Updating index: ${label}`;
            bar.style.width = '100%';
          }
        } else {
          wrap.style.display = 'none';
        }
      }
    }

    // Fetch console logs from backend
    await fetchConsoleLogs();

  } catch (e) {
    const timestamp = new Date().toLocaleTimeString();
    addConsoleLog(`[${timestamp}] Couldn't get the status: ${e.message}`, 'error');
  }
}

async function fetchConsoleLogs() {
  try {
    const res = await adminFetch('/console-logs');   // admin-only: it names files and networks
    if (!res.ok) return;
    const data = await res.json();
    serverLog = Array.isArray(data.logs) ? data.logs : [];
    serverNow = +data.now || 0;
    serverAt = Date.now();
    renderLog();
  } catch (e) {
    // the next poll tries again
  }
}


// Admin bar functionality
async function fetchAdminBar() {
  try {
    // authed: the firmware only reveals the wifi password to the admin
    const res = await adminFetch('/admin-status');
    const data = await res.json();

    document.getElementById('bar-ssid').textContent = data.ssid || '—';

    // in WiFi Mode (joined a home network) the hotspot password means nothing,
    // show the address the router gave it instead
    const passBadge = document.getElementById('bar-wifi-pass');
    const passLabel = passBadge ? passBadge.parentElement.querySelector('.label') : null;
    if (data.wifiMode === 'sta') {
      if (passLabel) passLabel.textContent = 'Address';
      passBadge.textContent = data.ip || '—';
      passBadge.parentElement.hidden = false;
    } else {
      // on the hotspot the password field below already shows it
      passBadge.parentElement.hidden = true;
    }

    document.getElementById('bar-users').textContent =
      typeof data.users === 'number' ? `${data.users}` : '0';

  } catch (e) {
    console.error('Could not load admin bar:', e);
  }
}

// WiFi Mode popup: joins Nomad to an existing network instead of running the hotspot.
// All state lives on the device (/api/wifi-mode); this popup is just a remote control.
let wifiScanTimer = null;
let wifiStoredPasswordSet = false;

function wifiSetStatus(text, cls) {
  const box = document.getElementById('wifi-status');
  const txt = document.getElementById('wifi-status-text');
  if (!box || !txt) return;
  box.classList.remove('online', 'warn');
  if (cls) box.classList.add(cls);
  txt.textContent = text;
}

async function openWifiModal() {
  const overlay = document.getElementById('wifi-overlay');
  overlay.classList.remove('hidden');
  wifiSetStatus('Loading…', '');
  try {
    const res = await adminFetch('/api/wifi-mode', { cache: 'no-store' });
    if (res.status === 404) {
      wifiSetStatus('This firmware has no WiFi Mode. Update it first.', 'warn');
      document.getElementById('wifi-connect-btn').disabled = true;
      document.getElementById('wifi-disable-btn').disabled = true;
      return;
    }
    if (!res.ok) throw new Error('status ' + res.status);
    const s = await res.json();

    // older firmware leaves these out: don't block on what it can't say
    const needPw = s.adminPasswordSet === false;
    document.getElementById('wifi-connect-btn').disabled = needPw;
    document.getElementById('wifi-disable-btn').disabled = false;
    const needEl = document.getElementById('wifi-need-pw');
    if (needEl) needEl.hidden = !needPw;
    const upEl = document.getElementById('wifi-uploads-open');
    if (upEl) {
      upEl.hidden = !s.uploadsOpen;
      upEl.textContent = 'Visitor uploads are on: anyone on that network can add files to the pages with uploads on (Admin, Pages).';
    }
    const goPw = document.getElementById('wifi-go-pw');
    if (goPw && !goPw._wired) {
      goPw._wired = true;
      goPw.addEventListener('click', () => { closeWifiModal(); const el = document.getElementById('new-password'); if (el) { el.scrollIntoView({ block: 'center' }); el.focus(); } });
    }
    wifiStoredPasswordSet = !!s.staPasswordSet;
    const tvEl = document.getElementById('wifi-dlna-sta');
    if (tvEl) { tvEl.checked = !!s.dlnaSta; tvEl.closest('label').hidden = s.dlnaSta === undefined; }

    const ssidEl = document.getElementById('wifi-sta-ssid');
    if (!ssidEl.value && s.staSSID) ssidEl.value = s.staSSID;
    document.getElementById('wifi-sta-persist').checked = !!s.staPersist;
    const passEl = document.getElementById('wifi-sta-pass');
    passEl.placeholder = wifiStoredPasswordSet ? 'Saved, leave empty to keep it' : 'Leave empty for open networks';

    if (s.mode === 'sta') {
      wifiSetStatus(`Connected to "${s.staSSID}", ${s.ip}/${s.cidr || '?'}${typeof s.rssi === 'number' ? ` (${s.rssi} dBm)` : ''}`, 'online');
    } else if (s.staArmed) {
      wifiSetStatus(`Hotspot mode, joins "${s.staSSID}" on the next restart`, 'warn');
    } else if (s.lastError) {
      wifiSetStatus(`Hotspot mode, last join failed: ${s.lastError}`, 'warn');
    } else {
      wifiSetStatus(`Hotspot mode ("${s.hotspotSSID}"), ${s.ip}`, '');
    }
  } catch (e) {
    console.error('WiFi mode status failed:', e);
    wifiSetStatus("Couldn't get the WiFi status.", 'warn');
  }
}

function closeWifiModal() {
  document.getElementById('wifi-overlay').classList.add('hidden');
  if (wifiScanTimer) { clearTimeout(wifiScanTimer); wifiScanTimer = null; }
}

async function wifiPollScan() {
  const listEl = document.getElementById('wifi-scan-list');
  const scanBtn = document.getElementById('wifi-scan-btn');
  try {
    const res = await adminFetch('/api/wifi-scan', { cache: 'no-store' });
    if (!res.ok) throw new Error('status ' + res.status);
    const data = await res.json();
    if (data.status === 'scanning') {
      wifiScanTimer = setTimeout(wifiPollScan, 1200);
      return;
    }
    scanBtn.disabled = false;
    scanBtn.textContent = 'Scan for networks';
    listEl.innerHTML = '';
    const nets = data.networks || [];
    if (!nets.length) {
      listEl.innerHTML = '<div class="wifi-net-row" style="cursor:default;">No networks found</div>';
    }
    nets.forEach(n => {
      const row = document.createElement('button');
      row.type = 'button';
      row.className = 'wifi-net-row';
      const name = document.createElement('span');
      name.textContent = n.ssid;
      const meta = document.createElement('span');
      meta.className = 'meta';
      meta.innerHTML = `${n.secure ? NomadIcons.svg('lock') + ' ' : ''}${Number(n.rssi)} dBm`;
      row.appendChild(name);
      row.appendChild(meta);
      row.addEventListener('click', () => {
        document.getElementById('wifi-sta-ssid').value = n.ssid;
        document.getElementById('wifi-sta-pass').focus();
      });
      listEl.appendChild(row);
    });
    listEl.classList.remove('hidden');
  } catch (e) {
    console.error('WiFi scan failed:', e);
    scanBtn.disabled = false;
    scanBtn.textContent = 'Scan for networks';
    addConsoleLog('WiFi scan failed', 'error');
  }
}

async function wifiStartScan() {
  const scanBtn = document.getElementById('wifi-scan-btn');
  scanBtn.disabled = true;
  scanBtn.textContent = 'Scanning…';
  wifiPollScan();
}

async function wifiConnect() {
  const ssid = document.getElementById('wifi-sta-ssid').value.trim();
  const pass = document.getElementById('wifi-sta-pass').value;
  const persist = document.getElementById('wifi-sta-persist').checked;

  if (!ssid) { alert('Enter or pick a network name first.'); return; }
  if (pass && (pass.length < 8 || pass.length > 63)) {
    alert('WiFi passwords are 8 to 63 characters. Leave it empty for an open network' +
          (wifiStoredPasswordSet ? ' or to keep the saved one.' : '.'));
    return;
  }

  const ok = confirm(
    `Restart ${NOMAD_NAME} and join "${ssid}"?\n\n` +
    `The hotspot turns off. If ${NOMAD_NAME} can't reach "${ssid}", it goes back to the hotspot.\n\n` +
    (persist
      ? 'To get the hotspot back, hold the side button while ' + NOMAD_NAME + ' boots.'
      : 'To get the hotspot back, unplug and replug ' + NOMAD_NAME + '.')
  );
  if (!ok) return;

  const body = { action: 'connect', ssid: ssid, persist: persist };
  const tvEl = document.getElementById('wifi-dlna-sta');
  if (tvEl && !tvEl.closest('label').hidden) body.dlnaSta = tvEl.checked;   // TVs there may find Nomad
  // empty field + a stored password = keep it (the device never echoes it back)
  if (pass || !wifiStoredPasswordSet) body.password = pass;
  // an open network: anyone nearby can read what Nomad sends, the admin sign-in included
  if (!pass && !wifiStoredPasswordSet) {
    if (!confirm(`"${ssid}" is an open network. Anyone nearby can see what ${NOMAD_NAME} sends, including your admin sign-in. Join it anyway?`)) return;
    body.open = true;
  }

  try {
    const res = await adminFetch('/api/wifi-mode', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({ body: JSON.stringify(body) })
    });
    const data = await res.json().catch(() => ({}));
    if (res.ok) {
      addConsoleLog(`WiFi Mode: restarting to join "${ssid}"`, 'info');
      alert(`${NOMAD_NAME} is restarting. Connect this device to "${ssid}", then open http://${NOMAD_HOST} or the address on ${NOMAD_NAME}'s screen.`);
      closeWifiModal();
    } else {
      alert("Couldn't switch WiFi Mode: " + (data.error || ('HTTP ' + res.status)));
    }
  } catch (e) {
    addConsoleLog('WiFi mode change failed to send', 'error');
    alert("Couldn't reach " + NOMAD_NAME + ".");
  }
}

async function wifiDisable() {
  const ok = confirm('Restart ' + NOMAD_NAME + ' in hotspot mode?');
  if (!ok) return;
  try {
    const res = await adminFetch('/api/wifi-mode', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({ body: JSON.stringify({ action: 'disable' }) })
    });
    const data = await res.json().catch(() => ({}));
    if (res.ok) {
      if (data.status === 'restarting') {
        addConsoleLog('WiFi Mode off, restarting in hotspot mode', 'info');
        alert(NOMAD_NAME + ' is restarting in hotspot mode. Reconnect to its WiFi in a moment.');
        closeWifiModal();
      } else {
        addConsoleLog('WiFi Mode disabled', 'info');
        wifiSetStatus('Hotspot mode, auto-reconnect is off', '');
      }
    } else {
      alert("Couldn't switch WiFi Mode: " + (data.error || ('HTTP ' + res.status)));
    }
  } catch (e) {
    alert("Couldn't reach " + NOMAD_NAME + ".");
  }
}

// Temperature monitoring
let showFahrenheit = false;

async function updateTemp() {
  try {
    const res = await fetch('/cpu-temp');
    const data = await res.json();
    const temp = data.temperature || 0;
    
    let displayTemp = temp;
    let unit = "°C";
    
    if (showFahrenheit) {
      displayTemp = (temp * 9/5) + 32;
      unit = "°F";
    }

    const tempBtn = document.getElementById('cpu-temp');
    tempBtn.innerHTML = `${NomadIcons.svg('thermometer')} ${displayTemp.toFixed(1)} ${unit}`;

    // Color coding based on temperature
    tempBtn.classList.remove('btn-success', 'btn-warning', 'btn-danger', 'btn-secondary');
    if (temp < 60) tempBtn.classList.add('btn-success');
    else if (temp < 70) tempBtn.classList.add('btn-warning');
    else if (temp < 75) tempBtn.classList.add('btn-warning');
    else tempBtn.classList.add('btn-danger');

  } catch (e) {
    console.warn('Failed to fetch temp:', e);
  }
}

// Authentication system
async function requireAdminAuth(passedSettings) {
  const settings = passedSettings;
  const overlay = document.getElementById('auth-overlay');
  const passwordInput = document.getElementById('auth-password');
  const submitBtn = document.getElementById('auth-submit');
  const errorDiv = document.getElementById('auth-error');

  if (!overlay || !passwordInput || !submitBtn) {
    console.warn('requireAdminAuth: overlay or controls not present in DOM. Skipping auth overlay.');
    return;
  }

  // Check if password is disabled
  if (!settings || !settings.hasOwnProperty('adminPassword') ||
      settings.adminPassword === null || settings.adminPassword === '' || settings.adminPassword === 'null') {
    overlay.classList.add('hidden');
    return;
  }

  // a sign-in from before: ask Nomad whether it still stands (the cookie can't be read here;
  // a restart ends a sign-in that wasn't kept, a password change ends them all)
  try {
    const r = await fetch('/auth/sessions', { cache: 'no-store', headers: NomadAdmin.headers() });
    if (r.ok || (r.status === 404 && NomadAdmin.hinted())) { overlay.classList.add('hidden'); return; }   // 404: firmware from before /auth/sessions
  } catch (e) { if (NomadAdmin.hinted()) { overlay.classList.add('hidden'); return; } }   // can't tell: let adminFetch find out
  NomadAdmin.signedOut();

  overlay.classList.remove('hidden');
  passwordInput.focus();
}

// the sign-in box's buttons, wired once at start-up, so a session that runs out later
// (adminFetch shows the box on a 401) still has a working box
function attachAuthHandlers() {
  const overlay = document.getElementById('auth-overlay');
  const passwordInput = document.getElementById('auth-password');
  const submitBtn = document.getElementById('auth-submit');
  const errorDiv = document.getElementById('auth-error');
  const keepEl = document.getElementById('auth-keep');
  if (!overlay || !submitBtn || submitBtn._authHandlerAttached) return;
  let lockTimer = null;
  const showError = (msg) => { if (errorDiv) { errorDiv.textContent = msg; errorDiv.classList.remove('hidden'); } };
  const lockFor = (secs) => {
    clearInterval(lockTimer);
    let left = Math.max(1, secs | 0);
    submitBtn.disabled = true;
    const tick = () => {
      if (left <= 0) { clearInterval(lockTimer); submitBtn.disabled = false; showError('Try again now.'); return; }
      showError(`Too many wrong passwords. Try again in ${left} s.`);
      left--;
    };
    tick();
    lockTimer = setInterval(tick, 1000);
  };
  {
    const authenticate = async () => {
      const inputPw = passwordInput.value;
      if (!inputPw || submitBtn.disabled) return;
      submitBtn.disabled = true;
      const label = submitBtn.textContent;
      submitBtn.textContent = 'Checking…';
      try {
        const keep = !keepEl || keepEl.checked;
        let r = await signIn(inputPw, keep);
        // a password pasted with a stray space at either end
        if (r.status === 401 && inputPw.trim() !== inputPw) r = await signIn(inputPw.trim(), keep);
        submitBtn.textContent = label;
        submitBtn.disabled = false;
        if (r.status === 200 && (r.token || r.ok)) {
          NomadAdmin.signedIn(r.token, r.token ? false : r.kept);   // a token: firmware before cookies, this tab only
          overlay.classList.add('hidden');
          if (errorDiv) errorDiv.classList.add('hidden');
          // an old password that wouldn't pass today's rules: say so, without blocking
          const weak = document.getElementById('weak-pw-note');
          if (weak) weak.hidden = !nomadPwProblem(inputPw.trim(), '', '');
          passwordInput.value = '';
          // signed in: what was held back before (the hotspot password, the update card) loads now
          loadSettings();
          if (typeof refreshSessionInfo === 'function') refreshSessionInfo();
          NomadUpdate.init();
        } else if (r.status === 409) {
          location.replace('/setup');       // no admin password yet: set one with the screen code
        } else if (r.status === 429) {
          passwordInput.value = '';
          lockFor(r.wait || 30);
        } else {
          showError(r.status === 401 ? 'Wrong password.' : `${NOMAD_NAME} didn't answer (HTTP ${r.status}).`);
          passwordInput.value = '';
          passwordInput.focus();
        }
      } catch (e) {
        submitBtn.textContent = label;
        submitBtn.disabled = false;
        console.error('Authentication error:', e);
        showError("Couldn't reach " + NOMAD_NAME + ". Check you're on its WiFi.");
      }
    };

    submitBtn.onclick = authenticate;
    passwordInput.onkeydown = (e) => {
      if (e.key === 'Enter') authenticate();
    };
    submitBtn._authHandlerAttached = true;
  }
}
// Initialize everything when DOM is ready
document.addEventListener('DOMContentLoaded', async () => {
  // a Nomad nobody has set up yet: its own /setup page (the firmware redirects too), and a
  // reset code on the screen: offer the way to use it
  try {
    const ch = await (await fetch('/auth/challenge', { cache: 'no-store' })).json();
    if (ch.mode === 'setup') { location.replace('/setup'); return; }
    const resetLink = document.getElementById('auth-reset-link');
    if (resetLink) resetLink.hidden = !ch.reset;
  } catch (e) {}
  const makePw = document.getElementById('wifi-make-pw');
  if (makePw) makePw.addEventListener('click', () => {
    const el = document.getElementById('wifi-password');
    if (el) { el.value = makeWifiPassword(); el.type = 'text'; }
  });
  // Initialize console
  addConsoleLog('Admin opened', 'info');
  attachAuthHandlers();
  
  // Load settings and authenticate
  await loadSettings();
  refreshSessionInfo();
  NomadUpdate.init();   // the Update card: fetches nothing outside until Check for updates
  
  // initial data (refreshConsole is kicked off by the adaptive poll loop below)
  fetchSD();
  fetchSdBreakdown(); // shows whatever was cached from the last scan, if any
  fetchAdminBar();
  updateTemp();

  // Set up RGB controls
  const colorPicker = document.getElementById('led-color');
  const modeButtons = {
    off: document.getElementById('mode-off'),
    solid: document.getElementById('mode-solid'),
    rainbow: document.getElementById('mode-rainbow')
  };

  // Color picker event
  if (colorPicker) {
    colorPicker.addEventListener('input', () => {
      if (ledMode === 'solid') {
        sendColorToServer(colorPicker.value);
      }
    });
  }

  // Mode button events
  if (modeButtons.off) {
    modeButtons.off.addEventListener('click', async () => {
      updateModeUI('off');
      await sendModeToServer('off');
      await saveSettings();
    });
  }

  if (modeButtons.solid) {
    modeButtons.solid.addEventListener('click', async () => {
      updateModeUI('solid');
      await sendModeToServer('solid');
      await sendColorToServer(colorPicker.value);
      await saveSettings();
    });
  }

  if (modeButtons.rainbow) {
    modeButtons.rainbow.addEventListener('click', async () => {
      updateModeUI('rainbow');
      await sendModeToServer('rainbow');
      await saveSettings();
    });
  }

  // Action button events
  const restartBtn = document.getElementById('btn-restart');
  if (restartBtn) {
    restartBtn.addEventListener('click', async () => {
      if (!confirm('Restart ' + NOMAD_NAME + '?')) return;
      try {
        await adminFetch('/restart', { method: 'POST' });
        addConsoleLog('Restart command sent', 'info');
        alert(NOMAD_NAME + ' is restarting. Reconnect in a moment.');
      } catch {
        addConsoleLog(NOMAD_NAME + ' disconnected, restarting', 'warning');
        alert(NOMAD_NAME + ' is restarting. Reconnect in a moment.');
      }
    });
  }

  const shutdownBtn = document.getElementById('btn-shutdown');
  if (shutdownBtn) {
    shutdownBtn.addEventListener('click', async () => {
      const ok = confirm('Shut down ' + NOMAD_NAME + '?');
      if (!ok) return;

      try {
        const res = await adminFetch('/shutdown', { method: 'POST' });
        if (res.ok) {
          addConsoleLog('Shutting down', 'info');
          alert(NOMAD_NAME + ' is shutting down.');
        } else {
          addConsoleLog('Shutdown command failed', 'error');
          alert(NOMAD_NAME + " didn't shut down. Try again.");
        }
      } catch (err) {
        addConsoleLog(NOMAD_NAME + ' disconnected, shutting down', 'warning');
        alert(NOMAD_NAME + " disconnected. It's probably shutting down.");
      }
    });
  }

  const usbBtn = document.getElementById('btn-usbmode');
  if (usbBtn) {
    usbBtn.addEventListener('click', async () => {
      const ok = confirm(
        'Restart ' + NOMAD_NAME + ' in USB mode?\n\n' +
        'The card can take over a minute to show up on the computer. ' +
        'To leave USB mode, unplug and replug ' + NOMAD_NAME + '.'
      );
      if (!ok) return;
      try {
        await adminFetch('/enterUsb', { method: 'POST' });
        addConsoleLog('USB mode command sent', 'info');
        alert(NOMAD_NAME + ' is restarting in USB mode.');
      } catch {
        addConsoleLog(NOMAD_NAME + ' disconnected, USB mode starting', 'warning');
        alert(NOMAD_NAME + ' disconnected. Check your computer in about a minute.');
      }
    });
  }

  const flashBtn = document.getElementById('btn-flashmode');
  if (flashBtn) {
    flashBtn.addEventListener('click', async () => {
      const ok = confirm('Restart ' + NOMAD_NAME + ' in flash mode?');
      if (!ok) return;
      try {
        await adminFetch('/flash-mode', { method: 'POST' });
        addConsoleLog('Flash mode command sent', 'info');
        alert(NOMAD_NAME + ' is restarting in flash mode.');
      } catch {
        addConsoleLog(NOMAD_NAME + ' disconnected, flash mode starting', 'error');
        alert(NOMAD_NAME + ' disconnected. Flash mode is probably starting.');
      }
    });
  }

  // WiFi Mode popup
  const wifiBtn = document.getElementById('btn-wifimode');
  if (wifiBtn) wifiBtn.addEventListener('click', openWifiModal);
  const wifiCloseBtn = document.getElementById('wifi-close-btn');
  if (wifiCloseBtn) wifiCloseBtn.addEventListener('click', closeWifiModal);
  const wifiScanBtn = document.getElementById('wifi-scan-btn');
  if (wifiScanBtn) wifiScanBtn.addEventListener('click', wifiStartScan);
  const wifiConnectBtn = document.getElementById('wifi-connect-btn');
  if (wifiConnectBtn) wifiConnectBtn.addEventListener('click', wifiConnect);
  const wifiDisableBtn = document.getElementById('wifi-disable-btn');
  if (wifiDisableBtn) wifiDisableBtn.addEventListener('click', wifiDisable);
  // click outside the panel closes the popup, like a modal should
  const wifiOverlay = document.getElementById('wifi-overlay');
  if (wifiOverlay) wifiOverlay.addEventListener('click', (e) => {
    if (e.target === wifiOverlay) closeWifiModal();
  });
  // Play on TV: the switch and the saved address save at once
  const castToggle = document.getElementById('cast-enabled');
  const castMsg = document.getElementById('cast-msg');
  const saveCast = async (patch, what) => {
    try {
      const r = await adminFetch('/settings', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams({ body: JSON.stringify(patch) })
      });
      const j = await r.json().catch(() => ({}));
      if (!r.ok) throw new Error(j.error || ('HTTP ' + r.status));
      if (castMsg) castMsg.textContent = '';
      addConsoleLog(what, 'info');
      return true;
    } catch (e) {
      if (castMsg) castMsg.textContent = e.message;
      addConsoleLog("Couldn't save Play on TV: " + e.message, 'error');
      return false;
    }
  };
  if (castToggle) castToggle.addEventListener('change', async () => {
    const on = castToggle.checked;
    if (await saveCast({ castEnabled: on }, `Play on TV ${on ? 'on' : 'off'}`)) {
      document.getElementById('cast-host-row').hidden = !on;
      if (on && castMsg) castMsg.textContent = `Works in WiFi Mode, with the TV on the same network. Movies and Shows get a TV button.`;
    } else {
      castToggle.checked = !on;
    }
  });
  const castHostSave = document.getElementById('cast-host-save');
  if (castHostSave) castHostSave.addEventListener('click', () => {
    const v = document.getElementById('cast-host').value.trim();
    saveCast({ castHost: v }, v ? `TV's address: ${v}` : "TV's address cleared");
  });

  // captive DNS mode saves immediately and applies live, no restart
  const dnsCatchEl = document.getElementById('wifi-dns-catchall');
  if (dnsCatchEl) dnsCatchEl.addEventListener('change', async () => {
    try {
      await adminFetch('/settings', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams({ body: JSON.stringify({ dnsCatchAll: dnsCatchEl.checked }) })
      });
      addConsoleLog('Captive DNS: ' + (dnsCatchEl.checked ? 'catch-all (legacy)' : 'targeted'), 'info');
    } catch (e) {
      addConsoleLog("Couldn't save DNS mode", 'error');
    }
  });

  // Temperature click to toggle units
  const tempBtn = document.getElementById('cpu-temp');
  if (tempBtn) {
    tempBtn.addEventListener('click', () => {
      showFahrenheit = !showFahrenheit;
      updateTemp();
    });
  }

  // Auto-generate toggle
  const autoToggle = document.getElementById('auto-generate');
  if (autoToggle) {
    autoToggle.addEventListener('change', () => {
      isAutoGenerate = autoToggle.checked;
      saveSettings();
      addConsoleLog(`Check for new files on boot ${isAutoGenerate ? 'enabled' : 'disabled'}`, 'info');
    });
  }

  // Screen flip toggle - firmware applies the rotation live on save
  const flipToggle = document.getElementById('flip-screen');
  if (flipToggle) {
    flipToggle.addEventListener('change', () => {
      saveSettings();
      addConsoleLog(`Screen flipped ${flipToggle.checked ? '180°' : 'back to normal'}`, 'info');
    });
  }

  // QR code on the main screen: firmware redraws the screen on save
  const qrToggle = document.getElementById('screen-qr');
  if (qrToggle) {
    qrToggle.addEventListener('change', () => {
      saveSettings();
      addConsoleLog(`QR code on the screen ${qrToggle.checked ? 'on' : 'off'}`, 'info');
    });
  }

  // TV support toggle - firmware starts/stops SSDP announcements on save.
  // TVs that already cached the entry can take a minute to drop it.
  const dlnaStaToggle = document.getElementById('dlna-sta');
  if (dlnaStaToggle) dlnaStaToggle.addEventListener('change', () => {
    saveSettings();
    addConsoleLog(`TV support in WiFi Mode ${dlnaStaToggle.checked ? 'on' : 'off'}`, 'info');
  });
  const dlnaToggle = document.getElementById('dlna-enabled');
  if (dlnaToggle) {
    dlnaToggle.addEventListener('change', () => {
      saveSettings();
      const msg = document.getElementById('dlna-msg');
      if (msg) msg.textContent = dlnaToggle.checked
        ? 'TVs list ' + NOMAD_NAME + ' within a minute or two.'
        : 'TVs may still list ' + NOMAD_NAME + ' until they refresh.';
      addConsoleLog(`TV support (DLNA) ${dlnaToggle.checked ? 'enabled' : 'disabled'}`, 'info');
    });
  }

  // LCD toggle button
  // Separate from the slider, the slider's minimum is 1 so it can't turn the screen off.
  const lcdToggleBtn = document.getElementById('lcd-toggle');
  if (lcdToggleBtn) {
    let lcdOff = false;
    try { lcdOff = localStorage.getItem('lcd_off') === '1'; } catch (e) {}
    const label = () => { lcdToggleBtn.textContent = lcdOff ? 'Screen on' : 'Screen off'; };
    label();
    lcdToggleBtn.addEventListener('click', async () => {
      const brightnessElement = document.getElementById('brightness');
      try {
        if (lcdOff) {
          const stored = parseInt(localStorage.getItem('lcd_brightness') || '', 10);
          const level = stored > 0 ? stored : (parseInt(brightnessElement.value, 10) || 100);
          await setBrightness(level);
          brightnessElement.value = level;
          updateBrightnessLabel(level);
          lcdOff = false;
        } else {
          localStorage.setItem('lcd_brightness', brightnessElement.value);
          await setBrightness(0);
          lcdOff = true;
        }
        localStorage.setItem('lcd_off', lcdOff ? '1' : '0');
      } catch (e) {
        console.error('Failed to toggle LCD:', e);
      }
      label();
    });
    // moving the slider turns the screen on again
    document.getElementById('brightness').addEventListener('change', () => { lcdOff = false; try { localStorage.setItem('lcd_off', '0'); } catch (e) {} label(); });
  }

  // Set up periodic updates
  // skipped while the page is hidden
  setInterval(() => { if (!document.hidden) fetchAdminBar(); }, 30000);
  setInterval(() => { if (!document.hidden) updateTemp(); }, 6000);
  setInterval(() => { if (!document.hidden) fetchSD(); }, 60000);

  // adaptive poll: every 2s while indexing so the bar looks live, 10s when idle.
  // self-reschedules instead of setInterval so it reacts to the last poll
  (async function pollConsoleLoop() {
    await refreshConsole();
    setTimeout(pollConsoleLoop, indexingActive ? 2000 : 10000);
  })();
});

// Global functions for HTML onclick handlers
window.updateAdminPassword = updateAdminPassword;
window.updateWiFiSettings = updateWiFiSettings;
window.setBrightness = setBrightness;
window.updateBrightnessLabel = updateBrightnessLabel;
window.generateMediaJson = generateMediaJson;
window.refreshConsole = refreshConsole;

// Also expose utility/init functions that may be called from HTML or externally
window.fetchSD = fetchSD;
window.applyThemeFlag = applyThemeFlag;
window.initTheme = initTheme;


/* Sections, one at a time. The shown one is in the address (#pages) so a reload comes
   back to it. The file browser and theme editor load the first time they open. */
function showSection(sec) {
  const tabs = [...document.querySelectorAll('#adm-tabs button')];
  if (!tabs.some(t => t.dataset.sec === sec)) sec = 'overview';
  tabs.forEach(t => t.classList.toggle('active', t.dataset.sec === sec));
  document.querySelectorAll('.adm-sections > [data-sec]').forEach(c => c.classList.toggle('shown', c.dataset.sec === sec));
  for (const f of document.querySelectorAll('.adm-sections > [data-sec="' + sec + '"] iframe[data-src]')) {
    if (!f.getAttribute('src')) f.src = f.dataset.src;
  }
  try { history.replaceState(null, '', '#' + sec); localStorage.setItem('nomad_admin_section', sec); } catch (e) {}
  const active = tabs.find(t => t.dataset.sec === sec);
  if (active && active.scrollIntoView) active.scrollIntoView({ block: 'nearest', inline: 'nearest' });
  if (sec === 'logs') renderLog(true);
  // what is playing: asked for only while it is on screen
  if (sec === 'activity') Activity.start(); else Activity.stop();
  if (sec === 'activity' && typeof Usage !== 'undefined' && Usage.data) Usage.load();   // fresh counts each look
  if (typeof Support !== 'undefined' && (sec === 'device' || !Support.loaded)) Support.load();   // after a sign-in too
  // the file browser, built into the page the first time Files opens
  if (sec === 'files' && window.NomadFiles && !showSection._files) {
    showSection._files = NomadFiles.mount(document.getElementById('nf-host'), { path: '/' });
  }
}
// the theme editor says how tall it is, and its frame takes that height: no scroll inside
window.addEventListener('message', (ev) => {
  if (ev.origin !== location.origin || !ev.data) return;
  const f = document.getElementById('theme-iframe');
  if (!f || ev.source !== f.contentWindow) return;
  if (ev.data.type === 'nomad-theme-height') f.style.height = Math.max(300, Math.ceil(+ev.data.height || 0)) + 'px';
  // saved in the editor: apply it here at once (the editor already updated the shared copy)
  if (ev.data.type === 'nomad-theme-saved' && window.ThemeManager) {
    // the frame saved the card's theme and updated this browser's copy: paint from it
    // (this browser's own choice, if it has one, still wins)
    if ('colors' in ev.data || 'mode' in ev.data) ThemeManager.paint();
  }
});
document.addEventListener('DOMContentLoaded', () => {
  document.querySelectorAll('#adm-tabs button').forEach(t => t.addEventListener('click', () => showSection(t.dataset.sec)));
  let start = location.hash.slice(1);
  if (!start) { try { start = localStorage.getItem('nomad_admin_section') || ''; } catch (e) {} }
  showSection(start || 'overview');
});
window.addEventListener('hashchange', () => showSection(location.hash.slice(1)));

/* UI configuration (/.system-ui.json), owned by the firmware via GET/POST /api/ui-config.
   The POST is admin-only and writes on a background task so saving can't stall the web server. */

const UI_CFG_FILE = '/.system-ui.json';
const UI_PAGES = [
  ['movies',  'Movies'],  ['shows',    'Shows'],    ['music', 'Music'],
  ['books',   'Books'],   ['gallery',  'Gallery'],  ['files', 'Files'],
  ['games',   'Games'],   ['maps',     'Maps'],     ['archive', 'Archive'],
  ['chat',    'Chat'],    ['translate','Translate'],
  ['cookbook','Cookbook'], ['workshop', 'Workshop'],
];
// uploads start off: what the firmware does with no config (plan 6.2 §4.4)
let uiCfg = { hiddenPages: [], downloadsDisabled: false, uploadsDisabled: true, dlOff: [], ulOff: [], motd: '', watchOff: false, marksOff: false };
// which pages have downloads and uploads to turn off
const DL_PAGES = ['movies', 'shows', 'music', 'books', 'files', 'archive', 'workshop'];
const UL_PAGES = ['gallery', 'files', 'cookbook'];

async function loadUiConfig() {
  try {
    // firmware endpoint first (RAM copy, always current), file as fallback
    // so this page still works against an older firmware
    let r = await fetch('/api/ui-config?_=' + Date.now(), { cache: 'no-store' });
    let txt = r.ok ? await r.text() : '';
    let parsed = null;
    try { parsed = JSON.parse(txt); } catch (e) { parsed = null; }
    if (!parsed) {
      r = await fetch(UI_CFG_FILE + '?_=' + Date.now(), { cache: 'no-store' });
      if (r.ok) { try { parsed = JSON.parse(await r.text()); } catch (e) {} }
    }
    if (parsed) uiCfg = Object.assign(uiCfg, parsed);
  } catch (e) {}
  ['hiddenPages', 'dlOff', 'ulOff'].forEach(k => { if (!Array.isArray(uiCfg[k])) uiCfg[k] = []; });
  renderPerms();
  // An older config on the card had visitor uploads on; the firmware read it as off and says
  // so once (ulReset, in its RAM copy only). Saving the Pages card, either way, ends it.
  const reset = document.getElementById('ui-ul-reset');
  if (reset) {
    reset.hidden = !uiCfg.ulReset;
    const keep = document.getElementById('ui-ul-keep');
    if (keep && !keep._wired) {
      keep._wired = true;
      keep.addEventListener('click', async () => { await saveUiConfig('ui-pages-msg'); reset.hidden = true; });
    }
  }
  document.getElementById('ui-motd').value = uiCfg.motd || '';
  // Watch Together and video bookmarks: the switch shows it's on
  [['ui-watch', 'watchOff'], ['ui-marks', 'marksOff']].forEach(([id, key]) => {
    const t = document.getElementById(id);
    if (!t) return;
    t.checked = !uiCfg[key];
    if (!t._wired) {
      t._wired = true;
      t.addEventListener('change', () => { uiCfg[key] = !t.checked; saveUiConfig('ui-community-msg'); });
    }
  });
}

// one row a page: show it, its downloads, its uploads (a box only where the page has them)
function renderPerms() {
  const body = document.getElementById('ui-pages');
  if (!body) return;
  const box = (kind, key, on, label) =>
    `<input type="checkbox" class="perm" data-kind="${kind}" data-page="${key}" ${on ? 'checked' : ''} aria-label="${label}">`;
  body.innerHTML = UI_PAGES.map(([key, label]) => `<tr>
      <td>${label}</td>
      <td>${box('show', key, !uiCfg.hiddenPages.includes(key), label + ': show on the menu')}</td>
      <td>${DL_PAGES.includes(key) ? box('dl', key, !uiCfg.dlOff.includes(key), label + ': downloads') : '<span class="na">&ndash;</span>'}</td>
      <td>${UL_PAGES.includes(key) ? box('ul', key, !uiCfg.ulOff.includes(key), label + ': uploads') : '<span class="na">&ndash;</span>'}</td>
    </tr>`).join('');
  const dl = document.getElementById('ui-downloads'), ul = document.getElementById('ui-uploads');
  dl.checked = !uiCfg.downloadsDisabled;
  ul.checked = !uiCfg.uploadsDisabled;
  paintPermMasters();
  if (!body._wired) {
    body._wired = true;
    body.addEventListener('change', savePerms);
    dl.addEventListener('change', savePerms);
    ul.addEventListener('change', savePerms);
  }
}
// with a column's master off, its page boxes grey out but keep their own setting
function paintPermMasters() {
  const dlOn = document.getElementById('ui-downloads').checked, ulOn = document.getElementById('ui-uploads').checked;
  document.querySelectorAll('#ui-pages input[data-kind="dl"]').forEach(i => { i.disabled = !dlOn; });
  document.querySelectorAll('#ui-pages input[data-kind="ul"]').forEach(i => { i.disabled = !ulOn; });
}
let _permTimer = null;
function savePerms() {
  const off = (kind) => [...document.querySelectorAll(`#ui-pages input[data-kind="${kind}"]`)].filter(i => !i.checked).map(i => i.dataset.page);
  uiCfg.hiddenPages = off('show');
  uiCfg.dlOff = off('dl');
  uiCfg.ulOff = off('ul');
  uiCfg.downloadsDisabled = !document.getElementById('ui-downloads').checked;
  uiCfg.uploadsDisabled = !document.getElementById('ui-uploads').checked;
  paintPermMasters();
  const reset = document.getElementById('ui-ul-reset');
  if (reset) reset.hidden = true;   // a choice has been made
  const msg = document.getElementById('ui-pages-msg');
  if (msg) msg.textContent = 'Saving…';
  clearTimeout(_permTimer);
  _permTimer = setTimeout(() => saveUiConfig('ui-pages-msg'), 500);   // several taps, one save
}
// kept: older code calls it
function savePageToggles() { savePerms(); }

function saveMotd() {
  uiCfg.motd = document.getElementById('ui-motd').value.trim().slice(0, 120);
  saveUiConfig('ui-community-msg');
}

async function saveUiConfig(msgId) {
  const msg = document.getElementById(msgId);
  // known keys only: ulReset is the firmware's notice and is never sent back
  const payload = JSON.stringify({ v: 2, hiddenPages: uiCfg.hiddenPages,
    downloadsDisabled: !!uiCfg.downloadsDisabled, uploadsDisabled: !!uiCfg.uploadsDisabled,
    dlOff: uiCfg.dlOff || [], ulOff: uiCfg.ulOff || [], motd: uiCfg.motd || '',
    watchOff: !!uiCfg.watchOff, marksOff: !!uiCfg.marksOff });
  try {
    const res = await adminFetch('/api/ui-config', { method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: new URLSearchParams({ body: payload }) });
    if (msg) msg.textContent = res.ok ? 'Saved.' : 'Not saved (HTTP ' + res.status + ').';
  } catch (e) {
    if (msg) msg.textContent = "Couldn't save: " + e.message;
  }
}

/* delete every file in a community dotfolder (chat / whiteboard state) */
async function clearCommunityDir(dir, label, confirmed = false) {
  const msg = document.getElementById('ui-community-msg');
  if (!confirmed && !confirm(`Clear the ${label} for everyone? This can't be undone.`)) return;
  let n = 0;
  try {
    const res = await fetch(`/listfiles?dir=${encodeURIComponent(dir)}&_=${Date.now()}`, { cache: 'no-store' });
    if (res.ok) {
      const arr = JSON.parse(await res.text());
      for (const f of (Array.isArray(arr) ? arr : [])) {
        if (f.isDir) continue;
        const ok = await adminFetch('/delete', { method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: new URLSearchParams({ filename: `${dir}/${f.name}` }) });
        if (ok.ok) n++;
      }
    }
  } catch (e) {}
  if (msg) msg.textContent = `Cleared the ${label} (${n} file${n === 1 ? '' : 's'}).`;
}
// Nomad keeps chat in memory too (NomadChat.h), so deleting the files alone isn't enough:
// its own clear empties both. Older firmware has only the files.
async function clearChatHistory() {
  const msg = document.getElementById('ui-community-msg');
  if (!confirm("Clear the chat history for everyone? This can't be undone.")) return;
  try {
    const r = await adminFetch('/api/chat/clear', { method: 'POST' });
    if (r.ok) { if (msg) msg.textContent = 'Chat history cleared.'; return; }
    if (r.status !== 404) { if (msg) msg.textContent = `${NOMAD_NAME} didn't clear the chat (HTTP ${r.status}).`; return; }
  } catch (e) {}
  return clearCommunityDir('/.chat', 'chat history', true);
}
const clearWhiteboard  = () => clearCommunityDir('/.whiteboard', 'whiteboard');

loadUiConfig();

/* Library statistics, counted here from the /.system-index NDJSON files: bucket indexes
   hold top-level rows, <Bucket>__<name>.nested.ndjson each series' or album's files. */
const STAT_EXTS = {
  video: ['.mp4', '.mkv', '.webm', '.avi', '.mov', '.m4v'],
  audio: ['.mp3', '.m4a', '.m4b', '.flac', '.wav', '.ogg', '.aac', '.opus'],
  book:  ['.pdf', '.epub', '.cbz', '.cbr', '.azw3', '.mobi'],
  image: ['.jpg', '.jpeg', '.png', '.webp', '.gif', '.bmp'],
};
function statExt(name) {
  const m = String(name).toLowerCase().match(/\.[a-z0-9]+$/);
  return m ? m[0] : '';
}

async function computeLibraryStats() {
  const wrap = document.getElementById('lib-stats');
  if (!wrap) return;
  try {
    const listRes = await fetch(`/listfiles?dir=${encodeURIComponent('/.system-index')}&_=${Date.now()}`, { cache: 'no-store' });
    if (!listRes.ok) throw new Error('no index dir');
    const files = (JSON.parse(await listRes.text()) || [])
      .filter(f => !f.isDir && /\.ndjson$/.test(f.name)).map(f => f.name);

    // group index files by bucket
    const byBucket = {};
    for (const n of files) {
      const bucket = n.split(/\.|__/)[0];
      (byBucket[bucket] = byBucket[bucket] || []).push(n);
    }
    const rowsOf = async (name) => {
      try {
        const r = await fetch(`/.system-index/${encodeURIComponent(name)}?_=${Date.now()}`, { cache: 'no-store' });
        if (!r.ok) return [];
        return (await r.text()).split('\n').slice(1).filter(Boolean).map(l => {
          try { return JSON.parse(l); } catch (e) { return null; }
        }).filter(Boolean);
      } catch (e) { return []; }
    };
    // one at a time with a pause: the device serves these off the SD inside its network
    // task, and parallel index fetches can starve its watchdog
    const breather = () => new Promise(r => setTimeout(r, 150));
    const bucketRows = async (bucket) => {
      const out = [];
      for (const name of (byBucket[bucket] || [])) {
        out.push(...await rowsOf(name));
        await breather();
      }
      return out;
    };
    const count = (rows, exts) => rows.filter(r => r.t === 'f' && exts.includes(statExt(r.n))).length;

    const results = [];
    for (const b of ['Movies', 'Shows', 'Music', 'Books', 'Gallery', 'Files', 'Games']) {
      results.push(await bucketRows(b));
    }
    const [movies, shows, music, books, gallery, filesRows, games] = results;
    const topDirs = (rows, bucket) => rows.filter(r =>
      r.t === 'd' && (r.p.match(/\//g) || []).length === 2).length;

    const stats = [
      ['Movies',    count(movies, STAT_EXTS.video)],
      ['Shows',     (byBucket['Shows'] || []).filter(n => n.includes('__')).length || topDirs(shows, 'Shows')],
      ['Episodes',  count(shows, STAT_EXTS.video)],
      ['Albums',    topDirs(music, 'Music')],
      ['Songs',     count(music, STAT_EXTS.audio)],
      ['Books',     count(books, STAT_EXTS.book)],
      ['Audiobooks',count(books, STAT_EXTS.audio)],
      ['Photos',    count(gallery, STAT_EXTS.image)],
      ['Files',     filesRows.filter(r => r.t === 'f').length],
      ['Games',     games.filter(r => r.t === 'f' && !STAT_EXTS.image.includes(statExt(r.n))).length],
    ].filter(([, v]) => v > 0);

    wrap.innerHTML = stats.length ? stats.map(([label, v]) => `
      <div class="adm-tile"><b>${v.toLocaleString()}</b><span>${label}</span></div>`).join('')
      : '<div class="adm-tiles-note">No index yet</div>';
  } catch (e) {
    wrap.innerHTML = '<div class="adm-tiles-note">No index yet</div>';
  }
}
// delayed start so the admin page's initial settings/status fetches finish first
setTimeout(computeLibraryStats, 2500);

// Interface updates (plan 6.6 §4.7). Nothing is fetched from outside until the admin presses
// Check for updates, and only in WiFi Mode. The phone fetches the signed list and hands Nomad
// the exact bytes; Nomad checks the signature against the keys in its firmware (a phone can't:
// crypto.subtle needs https) and says which files differ. The phone then fetches each one and
// stages it by its index in the list (/api/update/stage); Nomad keeps a file only if it hashes
// to the signed sha, and swaps them all in at commit. Device side: NomadUpdate.h; the list is
// made by tools/ui-manifest.py.
// the flash page, for firmware too old to say where it is
const NOMAD_FLASH_PAGE = 'https://tunlezah.github.io/travel/flash/';
const NomadUpdate = {
  el: {},
  env: null,
  manifestUrl: '',
  base: '',
  files: [],      // [{size, sha, path}] parsed from the list, in its order (the indexes Nomad uses)
  pending: [],    // the indexes to fetch
  removes: 0,
  ready: null,
  at: 0,          // where a stopped run carries on: the ones before it are staged

  // a 503 or a dropped request is asked again with backoff; any other answer is returned as is
  async retry(send, tries = 8) {
    let r = null;
    for (let i = 0; i < tries; i++) {
      try { r = await send(); } catch (e) { r = null; }
      if (r && r.status !== 503) return r;
      await new Promise(res => setTimeout(res, Math.min(5000, 400 * 2 ** i)));
    }
    return r || { ok: false, status: 0, json: async () => ({}) };
  },

  async init() {
    const $ = id => document.getElementById(id);
    this.el = { card: $('update-card'), summary: $('update-summary'), btn: $('update-btn'), list: $('update-list'),
                progress: $('update-progress'), bar: $('update-bar'), check: $('update-check'), older: $('update-older'),
                cancel: $('update-cancel'), installed: $('update-installed'), date: $('update-date') };
    if (!this.el.card) return;
    let r, env;
    try { r = await adminFetch('/api/update/env', { cache: 'no-store' }); } catch (e) { return; }
    if (!r || !r.ok) return;   // signed out, or firmware without the updater
    try { env = await r.json(); } catch (e) { return; }
    this.env = env;
    this.show();
    // ?update=test lets a bench build check against ?manifest= in hotspot mode
    const qs = new URLSearchParams(location.search);
    const test = env.testMode && qs.get('update') === 'test';
    this.manifestUrl = (test && qs.get('manifest')) || env.manifest;
    const { check, cancel } = this.el;
    check.onclick = () => this.check();
    cancel.onclick = () => this.cancel();
    if (env.uiFormat !== 2) {
      // old firmware takes unsigned lists: never fall back to that
      this.say("This firmware can't check interface updates safely. Update the firmware first, or copy the SD template from a release.");
      check.hidden = true;
      return;
    }
    this.el.installed.textContent = env.installed
      ? `Interface build ${env.installed.build}${env.installed.version ? ' (' + env.installed.version + ')' : ''}, installed by this ${NOMAD_NAME}.`
      : 'Interface not installed by this ' + NOMAD_NAME + ' yet.';
    if (!env.keys) {
      this.say("This firmware build has no update key, so it can't check interface updates. Update the firmware over USB: ",
               env.flash || NOMAD_FLASH_PAGE, 'the flash page');
      check.disabled = true;
      return;
    }
    const online = env.mode === 'station' || test;
    check.disabled = !online;
    check.title = online ? `Fetch the list from ${env.source || 'the update site'} and check it` : 'Needs WiFi Mode on a network with internet';
    if (['verifying', 'hashing', 'committing'].includes(env.phase)) this.poll();
  },

  show() { this.el.card.hidden = false; },

  // text only: nothing the device or the list says is ever HTML
  say(text, href, linkText) {
    const s = this.el.summary;
    s.textContent = text;
    if (href) {
      const a = document.createElement('a');
      a.href = href; a.target = '_blank'; a.rel = 'noopener noreferrer'; a.textContent = linkText;
      s.appendChild(a);
    }
  },

  size(n) {
    return n >= 1048576 ? (n / 1048576).toFixed(1) + ' MB' : Math.max(1, Math.round(n / 1024)) + ' KB';
  },

  // the list as text, for showing and for knowing which file is which index (Nomad parsed and
  // checked the same bytes; this side only reads them)
  parse(buf) {
    const text = new TextDecoder().decode(buf);
    const files = [];
    let count = -1, base = '', date = '';
    for (const line of text.split('\n')) {
      if (line.startsWith('f ')) {
        const a = line.indexOf(' ', 2), b = line.indexOf(' ', a + 1);
        files.push({ size: +line.slice(2, a), sha: line.slice(a + 1, b), path: line.slice(b + 1) });
      } else if (line.startsWith('files ')) count = +line.slice(6);
      else if (line.startsWith('base ')) base = line.slice(5);
      else if (line.startsWith('date ')) date = line.slice(5);
    }
    return { files, count, base, date };
  },

  async check() {
    const { check, btn, list, older } = this.el;
    check.disabled = true;
    btn.hidden = true;
    list.innerHTML = '';
    this.say('Fetching the list…');
    let buf;
    try {
      // no cookies and no Referer: the update site needn't learn this Nomad's address
      const ctl = new AbortController();
      const t = setTimeout(() => ctl.abort(), 10000);
      // ?t= misses the site's 10-minute cache: right after a channel moves, a stale list would
      // name files the site no longer has (file URLs resolve against the list's path, not its query)
      const listUrl = this.manifestUrl + (this.manifestUrl.includes('?') ? '&' : '?') + 't=' + Date.now();
      const r = await fetch(listUrl, { cache: 'no-store', credentials: 'omit', referrerPolicy: 'no-referrer', signal: ctl.signal });
      clearTimeout(t);
      if (!r.ok) throw new Error('HTTP ' + r.status);
      buf = await r.arrayBuffer();   // the exact bytes: text() could change them
    } catch (e) {
      this.say(`Couldn't reach ${this.env.source || 'the update site'}. Is this phone online?`);
      check.disabled = false;
      return;
    }
    const m = this.parse(buf);
    if (m.count < 1 || m.count !== m.files.length) { this.say('The list from the update site is malformed.'); check.disabled = false; return; }
    this.files = m.files;
    this.base = m.base || 'files/';
    this.el.date.hidden = !m.date;
    this.el.date.textContent = m.date ? 'Released ' + m.date : '';
    const r = await this.retry(() => adminFetch('/api/update/manifest' + (older.checked ? '?older=1' : ''), { method: 'POST',
      headers: { 'Content-Type': 'application/octet-stream' }, body: buf }));
    if (!r.ok) {
      const j = await r.json().catch(() => ({}));
      this.say(j.error || `${NOMAD_NAME} couldn't take the list (HTTP ${r.status}).`);
      check.disabled = false;
      return;
    }
    this.poll();
  },

  async poll() {
    const { check } = this.el;
    for (let i = 0; i < 2400; i++) {
      let j;
      try {   // a busy or dropped poll is just a poll missed
        const p = await adminFetch('/api/update/check', { cache: 'no-store' });
        if (p.status === 401) return;
        if (!p.ok) { await new Promise(res => setTimeout(res, 500)); continue; }
        j = await p.json();
      } catch (e) { await new Promise(res => setTimeout(res, 500)); continue; }
      if (j.state === 'verifying') this.say('Checking the signature…');
      else if (j.state === 'hashing') this.say(`Checking files… ${j.done} of ${j.total}`);
      else if (j.state === 'committing') this.say(`Putting files in place… ${j.done} of ${j.total}`);
      else if (j.state === 'ready') { this.ready = j; this.render(); check.disabled = false; return j; }
      else if (j.state === 'done') return j;
      else if (j.state === 'failed') {
        if (j.code === 'firmware') this.say(j.error + ' ', '#fw-card', 'Firmware');
        else this.say(j.error || 'The update was refused.');
        check.disabled = false;
        return j;
      } else { check.disabled = false; return j; }
      await new Promise(res => setTimeout(res, 500));
    }
    check.disabled = false;
    return null;
  },

  render() {
    const { list, btn, cancel } = this.el;
    const j = this.ready;
    list.innerHTML = '';
    if (!this.files.length) {   // the page reloaded mid-update: check again to see the files
      this.say(`Build ${j.build} is checked. Check for updates again to continue.`);
      cancel.hidden = false;
      return;
    }
    const want = (j.changed || []).concat(j.added || []).filter(i => i >= 0 && i < this.files.length).sort((a, b) => a - b);
    const added = new Set(j.added || []);
    this.pending = want;
    this.removes = (j.remove || []).length;
    const signer = j.signer ? ` · signed by ${j.signer}` : '';
    if (!want.length && !this.removes) {
      this.say(`Up to date · build ${j.build}${signer}`);
      btn.hidden = true;
      cancel.hidden = true;
      return;
    }
    const bytes = want.reduce((n, i) => n + this.files[i].size, 0);
    const changed = want.filter(i => !added.has(i)).length;
    this.say([changed && `${changed} changed`, added.size && `${added.size} new`,
              this.removes && `${this.removes} file${this.removes === 1 ? '' : 's'} will be removed`,
              bytes && this.size(bytes), `build ${j.build}${signer}`].filter(Boolean).join(' · '));
    for (const i of want) {
      const f = this.files[i];
      const li = document.createElement('li');
      if (added.has(i)) li.className = 'is-new';
      const name = document.createElement('span');
      name.textContent = f.path.replace(/^\//, '');
      const sz = document.createElement('span');
      sz.textContent = this.size(f.size);
      li.append(name, sz);
      list.appendChild(li);
    }
    btn.hidden = false;
    btn.disabled = false;
    cancel.hidden = false;
    btn.textContent = want.length ? `Update ${want.length} file${want.length === 1 ? '' : 's'}` : 'Update';
    this.at = 0;
    btn.onclick = () => this.run();
  },

  fileUrl(path) {
    // base: where the files live relative to the list ("../ui/<version>/", D3)
    const base = new URL(this.base, this.manifestUrl);
    return new URL(path.replace(/^\//, '').split('/').map(encodeURIComponent).join('/'), base).href;
  },

  async run() {
    const { btn, progress, bar, cancel, check } = this.el;
    btn.disabled = true;
    check.disabled = true;
    progress.hidden = false;
    // empty files are made by Nomad at commit
    const todo = this.pending.filter(i => this.files[i].size > 0);
    const total = todo.reduce((n, i) => n + this.files[i].size, 0) || 1;
    let done = todo.slice(0, this.at).reduce((n, i) => n + this.files[i].size, 0);
    bar.style.width = Math.round(done * 100 / total) + '%';
    for (let k = this.at; k < todo.length; k++) {
      const i = todo[k], f = this.files[i];
      this.say(`Updating ${k + 1} of ${todo.length} · ${f.path.replace(/^\//, '')}`);
      let ok = false, refused = false;
      for (let attempt = 0; attempt < 3 && !ok && !refused; attempt++) {
        if (attempt) await new Promise(res => setTimeout(res, 1500 * attempt));
        try {
          const r = await fetch(this.fileUrl(f.path), { cache: 'no-store', credentials: 'omit', referrerPolicy: 'no-referrer' });
          const blob = r.ok ? await r.blob() : null;
          if (!blob || blob.size !== f.size) continue;   // a short download: fetch it again
          const s = await this.retry(() => adminFetch(`/api/update/stage?i=${i}&path=${encodeURIComponent(f.path)}`, { method: 'POST',
            headers: { 'Content-Type': 'application/octet-stream' }, body: blob }));
          ok = s.ok;
          refused = s.status === 409;   // the list Nomad holds went away: check again
        } catch (e) { ok = false; }
      }
      if (!ok) {
        // nothing is replaced until the commit, so the staged files can wait for the retry
        this.at = k;
        progress.hidden = true;
        this.say(refused ? NOMAD_NAME + ' no longer has that list. Check for updates again.'
                         : `Update stopped at ${f.path.replace(/^\//, '')} · nothing was changed`);
        btn.disabled = refused;
        check.disabled = false;
        btn.textContent = 'Try again';
        return;
      }
      done += f.size;
      bar.style.width = Math.round(done * 100 / total) + '%';
    }
    this.say('Putting files in place…');
    const c = await this.retry(() => adminFetch('/api/update/commit', { method: 'POST' }));
    if (c.status !== 202) {
      const j = await c.json().catch(() => ({}));
      progress.hidden = true;
      this.say(j.error ? `Not updated: ${j.error}` : `Not updated (HTTP ${c.status}).`);
      btn.disabled = false;
      check.disabled = false;
      return;
    }
    const end = await this.poll();
    progress.hidden = true;
    cancel.hidden = true;
    if (!end || end.state !== 'done' || (end.failed && end.failed.length)) {
      this.say("Some files couldn't be replaced · see Logs. Check for updates again to finish.");
      check.disabled = false;
      return;
    }
    // Scripts and styles may be cached for 10 minutes and a reload does not revalidate them,
    // so refresh each replaced file in the cache first, or the page comes back half old.
    await Promise.all(todo.map(i => fetch(this.files[i].path, { cache: 'reload' }).catch(() => {})));
    this.say(`Updated to build ${this.ready.build} · reloading`);
    setTimeout(() => location.reload(), 800);
  },

  async cancel() {
    const r = await adminFetch('/api/update/abort', { method: 'POST' });
    if (r.ok) {
      this.el.btn.hidden = true;
      this.el.cancel.hidden = true;
      this.el.list.innerHTML = '';
      this.el.progress.hidden = true;
      this.say('Cancelled. Nothing was changed.');
    } else {
      const j = await r.json().catch(() => ({}));
      this.say(j.error || 'Not cancelled.');
    }
  }
};

/* Activity: what is playing (GET /api/activity), polled every 2 s only while the section
   is open. A row is one device on one file; NomadActivity.h keeps them. */
const Activity = {
  timer: 0,
  fmt(b) { return b >= 1e9 ? (b / 1e9).toFixed(2) + ' GB' : b >= 1e6 ? Math.round(b / 1e6) + ' MB' : Math.max(1, Math.round(b / 1e3)) + ' KB'; },
  dur(s) { return s < 60 ? s + ' s' : s < 3600 ? Math.round(s / 60) + ' min' : Math.floor(s / 3600) + ' h ' + Math.round((s % 3600) / 60) + ' min'; },
  esc(v) { return String(v).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])); },
  start() { if (this.timer) return; this.tick(); this.timer = setInterval(() => { if (!document.hidden) this.tick(); }, 2000); },
  stop() { clearInterval(this.timer); this.timer = 0; },
  async tick() {
    const list = document.getElementById('act-list');
    let d;
    try {
      const r = await adminFetch('/api/activity', { cache: 'no-store' });
      // older firmware answers any address it doesn't know with its start page, under a 200
      const old = r.status === 404 || !/json/.test(r.headers.get('content-type') || '');
      if (!r.ok || old) {
        list.innerHTML = `<div class="adm-tiles-note">${old ? "This firmware has no Activity. Update the firmware." : NOMAD_NAME + " didn't answer (HTTP " + r.status + ').'}</div>`;
        if (old) this.stop();
        return;
      }
      d = await r.json();
    } catch (e) { return; }   // a missed look; the next one is two seconds away
    const rows = (d.rows || []).sort((a, b) => (b.live - a.live) || (a.ago - b.ago));
    const playing = rows.filter(r => r.live).length;
    document.getElementById('act-count').textContent = playing ? `${playing} going` : '';
    if (!rows.length) { list.innerHTML = '<div class="adm-tiles-note">Nothing playing</div>'; return; }
    list.innerHTML = rows.map(r => {
      const parts = r.path.split('/').filter(Boolean);
      const title = (parts.pop() || '').replace(/\.[^.]+$/, '');
      const pct = r.size ? Math.min(100, Math.round(r.at / r.size * 100)) : 0;
      const state = r.stopped != null ? ['stopped', 'Stopped']
        : r.live ? ['on', r.dl ? 'Downloading' : 'Playing']
        : r.ago < 90 ? ['idle', 'Paused'] : ['idle', 'Idle ' + this.dur(r.ago)];
      const meta = [`${this.fmt(r.at)} of ${this.fmt(r.size)} (${pct}%)`];
      if (r.live && r.rate) meta.push((r.rate / 1e6).toFixed(1) + ' MB/s');
      meta.push('for ' + this.dur(r.since));
      if (r.stopped != null) meta.push('blocked ' + this.dur(r.stopped) + ' more');
      return `<div class="act-row" data-id="${r.id}">
        <div class="act-title" title="${this.esc(r.path)}">${this.esc(title)}</div>
        <span class="act-state ${state[0]}">${state[1]}</span>
        <div class="act-sub">${this.esc(parts.join(' / '))} · ${this.esc(r.dev)} ${this.esc(r.ip)}</div>
        <div class="act-bar"><i style="width:${pct}%"></i></div>
        <div class="act-meta">${meta.map(m => `<span>${this.esc(m)}</span>`).join('')}</div>
        <div class="act-actions">${r.stopped != null
          ? `<button class="btn btn-secondary" data-act="allow">Allow again</button>`
          : `<button class="btn btn-danger" data-act="stop">Stop</button>`}</div>
      </div>`;
    }).join('');
  },
  async act(id, what, title) {
    const msg = document.getElementById('act-msg');
    if (what === 'stop' && !confirm(`Stop ${title}? That device can't open it again for 30 minutes unless you allow it.`)) return;
    try {
      const r = await adminFetch('/api/activity/' + what, { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams({ id: String(id) }) });
      const j = await r.json().catch(() => ({}));
      msg.textContent = r.ok ? (what === 'stop' ? 'Stopped.' : 'Allowed again.') : (j.error || 'HTTP ' + r.status);
    } catch (e) { msg.textContent = "Couldn't reach " + NOMAD_NAME + "."; }
    this.tick();
  },
};
document.addEventListener('click', (ev) => {
  const b = ev.target.closest('#act-list [data-act]');
  if (!b) return;
  const row = b.closest('.act-row');
  Activity.act(row.dataset.id, b.dataset.act, row.querySelector('.act-title').textContent);
});

/* Card health (GET /api/storage-health) */
const CardHealth = {
  MAKERS: { 1: 'Panasonic', 2: 'Toshiba / Kioxia', 3: 'SanDisk', 0x1b: 'Samsung', 0x1d: 'ADATA', 0x27: 'Phison', 0x28: 'Lexar',
    0x31: 'Silicon Power', 0x41: 'Kingston', 0x74: 'Transcend', 0x76: 'Patriot', 0x82: 'Sony', 0x9c: 'Angelbird', 0xad: 'Longsys' },
  loaded: false,
  async load() {
    const sum = document.getElementById('hl-summary');
    try {
      const r = await adminFetch('/api/storage-health', { cache: 'no-store' });
      // older firmware answers any address it doesn't know with its start page, under a 200
      if (r.status === 404 || (r.ok && !/json/.test(r.headers.get('content-type') || ''))) {
        sum.textContent = "This firmware doesn't have card health yet."; document.getElementById('hl-check').hidden = true; return null;
      }
      if (!r.ok) { sum.textContent = NOMAD_NAME + " didn't answer (HTTP " + r.status + ').'; return null; }
      const d = await r.json();
      this.render(d);
      this.loaded = true;
      return d;
    } catch (e) { sum.textContent = "Couldn't reach " + NOMAD_NAME + "."; return null; }
  },
  render(d) {
    const b = d.boot || {}, c = d.check || {}, card = d.card || {};
    const failed = (b.readErrors || 0) + (b.writeErrors || 0) + (c.state === 'done' ? c.errors || 0 : 0);
    const slow = (b.slow || 0) + (c.state === 'done' ? c.slow || 0 : 0);
    const badge = document.getElementById('hl-badge');
    const [cls, word, line] = failed ? ['bad', 'Problems', `${failed} read${failed === 1 ? '' : 's'} or write${failed === 1 ? '' : 's'} failed. Copy anything you can't replace off the card, it may be wearing out.`]
      : slow > 5 ? ['warn', 'Slow', 'Some reads were slow. Fine for one film, a few at once may stutter.']
      : ['good', 'Good', c.state === 'done' ? 'Last check came back clean.' : ''];
    badge.className = 'adm-badge ' + cls; badge.textContent = word; badge.hidden = false;
    const sumEl = document.getElementById('hl-summary');
    sumEl.textContent = line; sumEl.hidden = !line;
    const gb = (n) => (n / 1e9).toFixed(n >= 1e11 ? 0 : 1) + ' GB';
    const facts = [];
    if (card.bytes) {
      const maker = this.MAKERS[card.mid] || ('maker ' + card.mid);
      facts.push(['Card', `${maker} ${String(card.name || '').trim()}, made ${card.made}`]);
      facts.push(['Size', `${gb(card.bytes)} ${card.fs || ''}`]);
      facts.push(['Link', `${card.bus}-bit at ${Math.round(card.mhz)} MHz`]);
    }
    const mb = (n) => n >= 1024 ? (n / 1024).toFixed(1) + ' GB' : (n || 0) + ' MB';
    facts.push(['Since start', `${(b.reads || 0).toLocaleString()} reads (${mb(b.mbRead)}), ${b.readErrors || 0} failed, ${b.slow || 0} slow` +
      (b.worstMs ? `, worst ${b.worstMs} ms` : '')]);
    if (b.writes) facts.push(['Writes', `${b.writes.toLocaleString()} (${mb(b.mbWritten)}), ${b.writeErrors || 0} failed`]);
    // the speed only means something with reads the size a film uses; short of memory the check reads 4 KB at a time
    if (c.state === 'done') facts.push(['Last check', `${c.done} reads, ${c.errors} failed, ${c.slow} slow` + (c.chunkKb >= 16 ? `, ${(+c.mbps).toFixed(1)} MB/s` : '') +
      (c.ago >= 0 ? `, ${Activity.dur(c.ago)} ago` : '')]);
    document.getElementById('hl-facts').innerHTML = facts.map(([k, v]) => `<dt>${Activity.esc(k)}</dt><dd>${Activity.esc(v)}</dd>`).join('');
    const btn = document.getElementById('hl-check');
    btn.disabled = c.state === 'running';
    btn.textContent = c.state === 'running' ? `Checking ${c.done} of ${c.total}` : 'Check the card';
  },
  async check() {
    const msg = document.getElementById('hl-msg');
    msg.textContent = '';
    try {
      const r = await adminFetch('/api/storage-health/check', { method: 'POST' });
      if (!r.ok && r.status !== 409) { const j = await r.json().catch(() => ({})); msg.textContent = j.error || 'HTTP ' + r.status; return; }
    } catch (e) { msg.textContent = "Couldn't reach " + NOMAD_NAME + "."; return; }
    for (let i = 0; i < 90; i++) {
      await new Promise(res => setTimeout(res, 1000));
      const d = await this.load();
      if (d && d.check && d.check.state !== 'running') break;
    }
  },
};
document.addEventListener('DOMContentLoaded', () => {
  const b = document.getElementById('hl-check');
  if (b) b.addEventListener('click', () => CardHealth.check());
  setTimeout(() => { if (!CardHealth.loaded) CardHealth.load(); }, 1500);
});

/* Backup: settings to a file and back */
// never WiFi Mode's network or the admin password: those live in Nomad itself (plan 6.5, D6)
const BACKUP_SETTINGS = ['wifiSSID', 'wifiPassword', 'rgbMode', 'rgbColor', 'brightness', 'autoGenerateMedia', 'flipScreen', 'screenQr', 'dlnaEnabled', 'dlnaSta', 'dnsCatchAll', 'castEnabled', 'castHost'];
async function backupDownload() {
  const msg = document.getElementById('bk-msg');
  try {
    const s = await (await adminFetch('/settings', { cache: 'no-store' })).json();
    if (s.wifiPassword === '__set__') { msg.textContent = 'Sign in first.'; return; }
    const ui = await (await fetch('/api/ui-config?_=' + Date.now(), { cache: 'no-store' })).json();
    const theme = await ThemeManager.fetchCard();
    const settings = {};
    for (const k of BACKUP_SETTINGS) if (k in s) settings[k] = s[k];
    const file = { nomadBackup: 1, saved: new Date().toISOString(), settings, pages: ui, theme: theme || null };
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([JSON.stringify(file, null, 2)], { type: 'application/json' }));
    a.download = 'travel-settings-' + new Date().toISOString().slice(0, 10) + '.json';
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 5000);
    msg.textContent = 'Saved. Keep it private, it has the hotspot password in it.';
  } catch (e) { msg.textContent = "Couldn't make the backup: " + e.message; }
}
async function backupRestore(f) {
  const msg = document.getElementById('bk-msg');
  let b;
  try { b = JSON.parse(await f.text()); } catch (e) { msg.textContent = "That file isn't a " + NOMAD_NAME + " backup."; return; }
  if (!b || b.nomadBackup !== 1 || typeof b.settings !== 'object') { msg.textContent = "That file isn't a " + NOMAD_NAME + " backup."; return; }
  const when = b.saved ? new Date(b.saved).toLocaleString() : 'an unknown date';
  if (!confirm(`Restore the settings from ${when}? This replaces the hotspot, pages, theme, screen and lights settings.`)) return;
  const done = [], failed = [];
  let skippedPw = false;            // a published hotspot password in the backup is left out
  const post = (url, body) => adminFetch(url, { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: new URLSearchParams({ body: JSON.stringify(body) }) });
  try {
    const s = {};
    for (const k of BACKUP_SETTINGS) if (k in b.settings) s[k] = b.settings[k];
    if (s.wifiPassword === '') s.wifiOpen = true;
    if (s.wifiPassword && wifiPwPublished(s.wifiPassword, s.wifiSSID)) { delete s.wifiPassword; skippedPw = true; }
    ((await post('/settings', s)).ok ? done : failed).push('settings');
    if (b.pages && typeof b.pages === 'object') ((await post('/api/ui-config', b.pages)).ok ? done : failed).push('pages');
    const t = await ThemeManager.writeCard(b.theme && typeof b.theme === 'object' ? b.theme : null);
    (t.ok ? done : failed).push('theme');
  } catch (e) { failed.push('the rest (' + e.message + ')'); }
  msg.textContent = (failed.length ? `Restored ${done.join(', ') || 'nothing'}. Not restored: ${failed.join(', ')}.`
    : 'Restored. Hotspot changes take effect after a restart.') +
    (skippedPw ? ' The hotspot password was not restored (it was a published one).' : '');
  try { loadSettings(); loadUiConfig(); ThemeManager.sync(); } catch (e) {}
}
document.addEventListener('DOMContentLoaded', () => {
  const save = document.getElementById('bk-save'), load = document.getElementById('bk-load'), file = document.getElementById('bk-file');
  if (!save) return;
  save.addEventListener('click', backupDownload);
  load.addEventListener('click', () => file.click());
  file.addEventListener('change', () => { const f = file.files && file.files[0]; file.value = ''; if (f) backupRestore(f); });
});

/* Support file and safe mode (NomadSupport.h). /api/support has the build, chip, memory,
   start reason and stored crash; the rest comes from routes other sections use. Passwords
   never go in it. */
const SUPPORT_SECRET = /pass|psk|secret|token|key|hash|pin/i;
const Support = {
  data: null, loaded: false,
  async load() {
    try {
      const r = await adminFetch('/api/support', { cache: 'no-store' });
      if (!r.ok) return;
      this.data = await r.json();
      this.loaded = true;
      this.render();
    } catch (e) {}
  },
  crashText(c) {
    if (!c) return 'None';
    return `In ${c.task || 'a task'}, ${c.thisStart ? 'ended the last run' : 'from an earlier run'}` + (c.sameBuild ? '' : ' (older firmware)');
  },
  render() {
    const d = this.data;
    if (!d) return;
    const crash = document.getElementById('sup-crash');
    if (crash) crash.textContent = this.crashText(d.crash);
    const forget = document.getElementById('sup-forget');
    if (forget) forget.hidden = !d.crash;
    const banner = document.getElementById('safe-banner');
    if (banner) {
      banner.hidden = !(d.start && d.start.safe);
      const why = document.getElementById('safe-why');
      if (why && d.start) why.textContent = `After ${d.start.inARow} crashes in a row` +
        (d.crash && d.crash.task ? ` (last in ${d.crash.task})` : '') + '. Indexing and TV support are off.';
    }
  },
  async get(url) {
    try {
      const r = await adminFetch(url, { cache: 'no-store' });
      return r.ok ? await r.json() : { error: 'HTTP ' + r.status };
    } catch (e) { return { error: e.message }; }
  },
  scrub(o) {
    if (Array.isArray(o)) return o.map(v => this.scrub(v));
    if (!o || typeof o !== 'object') return o;
    const out = {};
    // true/false (adminPasswordSet) says whether one is set, not what it is: kept
    for (const [k, v] of Object.entries(o)) out[k] = SUPPORT_SECRET.test(k) && typeof v !== 'boolean' ? '(removed)' : this.scrub(v);
    return out;
  },
  async save(msgId) {
    const msg = document.getElementById(msgId || 'sup-msg');
    if (msg) msg.textContent = 'Gathering…';
    // one at a time: Nomad may be busy serving films while this runs
    const support = await this.get('/api/support');
    const firmware = await this.get('/api/firmware');
    const card = await this.get('/api/storage-health');
    const log = await this.get('/console-logs');
    const settings = this.scrub(await this.get('/settings'));
    const pages = await this.get('/api/ui-config?_=' + Date.now());
    const usage = await this.get('/api/usage');
    if (usage && usage.top) delete usage.top;   // counts only, not which files people played
    // log times are uptime: say how long before the file was made, easier to read than ms
    if (log && Array.isArray(log.logs) && log.now) {
      log.logs = log.logs.map(l => ({ ago: Math.round((log.now - l.timestamp) / 1000) + 's', type: l.type, message: l.message }));
    }
    const file = { nomadSupport: 1, saved: new Date().toISOString(), browser: navigator.userAgent,
      support, firmware, card, log, settings, pages, usage };
    const a = document.createElement('a');
    a.href = URL.createObjectURL(new Blob([JSON.stringify(file, null, 2)], { type: 'application/json' }));
    a.download = `travel-support-${(support && support.version) || 'x'}-${new Date().toISOString().slice(0, 10)}.json`;
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 5000);
    if (msg) msg.textContent = 'Saved. It lists your file and network names, only send it to someone you trust.';
  },
  async forget() {
    if (!confirm('Forget the crash? Save a support file first if someone may need it.')) return;
    const r = await adminFetch('/api/support/forget-crash', { method: 'POST' });
    document.getElementById('sup-msg').textContent = r.ok ? 'Forgotten.' : "Couldn't forget it.";
    this.load();
  },
  async normal() {
    const b = document.getElementById('safe-normal');
    b.disabled = true; b.textContent = 'Restarting…';
    try { await adminFetch('/api/support/normal', { method: 'POST' }); } catch (e) {}
    // back when it answers again
    const t0 = Date.now();
    const poll = async () => {
      try { if ((await fetch('/api/firmware', { cache: 'no-store' })).status) { if (Date.now() - t0 > 8000) return location.reload(); } } catch (e) {}
      if (Date.now() - t0 < 90000) setTimeout(poll, 2000); else location.reload();
    };
    setTimeout(poll, 4000);
  },
};
document.addEventListener('DOMContentLoaded', () => {
  const on = (id, fn) => { const el = document.getElementById(id); if (el) el.addEventListener('click', fn); };
  on('sup-save', () => Support.save('sup-msg'));
  on('sup-forget', () => Support.forget());
  on('safe-save', () => Support.save('sup-msg'));
  on('safe-normal', () => Support.normal());
  setTimeout(() => { if (!Support.loaded) Support.load(); }, 1200);
});

/* Firmware over the air or from a file (NomadFirmware.h). Nomad writes the spare slot,
   checks the file (signed by this project's key, for this board, newer unless allowed) and only
   then offers the restart. */
const Firmware = {
  data: null,
  el: (id) => document.getElementById(id),
  async load() {
    try {
      const r = await adminFetch('/api/firmware', { cache: 'no-store' });
      const json = /json/.test(r.headers.get('content-type') || '');
      // only a 404 (or the portal page in its place) means no update route. A 503 or an
      // expired sign-in (401) keeps what is shown until the next poll
      if (r.status === 404 || (r.ok && !json)) {
        this.el('fw-now').textContent = "This firmware can't update itself yet. Update it once over USB.";
        this.flashLink(this.el('fw-source'), 'Flash page');
        this.el('fw-actions').hidden = true;
        return null;
      }
      if (!r.ok) return null;
      this.data = await r.json();
      this.el('fw-actions').hidden = false;
      this.render(this.data);
      return this.data;
    } catch (e) { return null; }
  },
  // a link out, made as an element (never HTML from the device), with no Referer
  flashLink(el, text, href) {
    const a = document.createElement('a');
    a.href = href || (this.data && this.data.flash) || NOMAD_FLASH_PAGE;
    a.target = '_blank'; a.rel = 'noopener noreferrer'; a.textContent = text;
    el.appendChild(document.createTextNode(' '));
    el.appendChild(a);
  },
  // whose updates this Nomad takes (plan U §4.5), and the channel it follows
  renderSource(d) {
    const src = this.el('fw-source');
    if (!src) return;
    src.textContent = '';
    if (Array.isArray(d.keys)) {
      const keys = d.keys.map(k => `${k.name} (${k.id})`).join(' or ');
      src.textContent = d.keys.length
        ? `Updates from ${d.source || 'the update site'}. Accepts firmware signed with ${keys}; compare the ids with the release page.`
        : `Updates from ${d.source || 'the update site'}, once this build has a signing key. Until then, update over USB:`;
      if (!d.keys.length) this.flashLink(src, 'Flash page', d.flash);
    } else {
      // firmware from the original project: it takes the original author's updates only
      src.textContent = "This firmware only takes updates from the original project's site. To get tunlezah/travel updates, flash it once over USB:";
      this.flashLink(src, 'Flash page', d.flash);
    }
    const wrap = this.el('fw-chan-wrap'), sel = this.el('fw-chan');
    if (wrap && sel) {
      wrap.hidden = !Array.isArray(d.channels);
      if (d.channel) sel.value = d.channel;
      if (!sel._wired) {
        sel._wired = true;
        sel.addEventListener('change', async () => {
          const r = await adminFetch('/api/update/channel?name=' + encodeURIComponent(sel.value), { method: 'POST' });
          if (!r.ok) alert("Couldn't change the update channel.");
          this.load();
        });
      }
    }
  },
  render(d) {
    this.el('fw-now').textContent = `Running ${d.version} for ${d.board}, ${d.channel} channel.`;
    this.renderSource(d);
    const last = this.el('fw-last');
    last.textContent = d.proving ? 'Checking the update works. Give it a minute.'
      : d.last && d.last.result === 'ok' ? `Updated to ${d.last.version}.`
      : d.last && d.last.result === 'back' ? `Tried ${d.last.version}, but ${d.last.why || 'it didn\'t start'}. ${NOMAD_NAME} went back to ${d.version}.`
      : '';
    const pull = this.el('fw-pull'), pick = this.el('fw-pick');
    const busy = ['receiving', 'pulling', 'checking'].includes(d.state);
    pull.disabled = pick.disabled = busy || !d.signed || !d.spare || d.proving;
    pull.disabled = pull.disabled || !d.canPull;
    pull.title = d.canPull ? '' : 'Needs WiFi Mode on a network with internet';
    const msg = this.el('fw-msg');
    if (!d.signed) msg.textContent = "This build can only be updated over USB.";
    else if (!d.spare) msg.textContent = NOMAD_NAME + " has no spare firmware slot. Update it once over USB.";
    else if (d.state === 'failed') msg.textContent = d.error || 'The update stopped.';
    else if (d.state === 'idle' && d.error) msg.textContent = d.error;
    else if (!busy && d.state !== 'ready') msg.textContent = '';
    const prog = this.el('fw-progress');
    prog.hidden = !busy;
    if (busy) {
      const pct = d.total ? Math.round(d.written / d.total * 100) : 0;
      this.el('fw-bar').style.width = pct + '%';
      this.el('fw-progress-text').textContent = d.state === 'checking' ? 'Checking the firmware…'
        : d.state === 'pulling' && !d.total ? 'Asking the update site…'
        : `${d.state === 'pulling' ? 'Downloading' : 'Writing'} ${(d.written / 1e6).toFixed(1)} of ${(d.total / 1e6).toFixed(1)} MB`;
    }
    const ready = this.el('fw-ready');
    ready.hidden = d.state !== 'ready';
    if (d.ready) this.el('fw-ready-text').textContent = `${d.ready.version} for ${d.ready.board} is checked and ready` +
      (d.ready.signer ? `, signed by ${d.ready.signer}.` : '.');
  },
  async poll() {
    for (let i = 0; i < 600; i++) {
      await new Promise((res) => setTimeout(res, 1000));
      const d = await this.load();
      if (d && !['receiving', 'pulling', 'checking'].includes(d.state)) return d;
    }
  },
  async pull() {
    if (!confirm(`Check ${(this.data && this.data.source) || 'the update site'} for new firmware? Films pause for a minute or two while it downloads. Nothing changes until you restart into it.`)) return;
    const older = this.el('fw-older').checked ? '?older=1' : '';
    const r = await adminFetch('/api/firmware/pull' + older, { method: 'POST' });
    if (!r.ok) { const j = await r.json().catch(() => ({})); this.el('fw-msg').textContent = j.error || 'HTTP ' + r.status; return; }
    this.el('fw-msg').textContent = '';
    await this.poll();
  },
  async upload(file) {
    const msg = this.el('fw-msg');
    if (!/\.nomadfw$/i.test(file.name)) { msg.textContent = 'Pick a .nomadfw file, the .bin ones are for USB.'; return; }
    const older = this.el('fw-older').checked ? '&older=1' : '';
    let r = await adminFetch(`/api/firmware/begin?size=${file.size}${older}`, { method: 'POST' });
    let j = await r.json().catch(() => ({}));
    if (!r.ok) { msg.textContent = j.error || 'HTTP ' + r.status; return; }
    msg.textContent = '';
    const SLICE = 32 * 1024;
    let at = 0, tries = 0;
    this.render(Object.assign({}, this.data, { state: 'receiving', total: file.size, written: 0 }));
    while (at < file.size) {
      try {
        r = await adminFetch(`/api/firmware/stage?offset=${at}`, { method: 'POST', headers: { 'Content-Type': 'application/octet-stream' },
          body: file.slice(at, Math.min(file.size, at + SLICE)) });
        j = await r.json().catch(() => ({}));
      } catch (e) { r = { ok: false, status: 0 }; j = {}; }
      if (r.ok) { at = j.have; tries = 0; }
      else if (r.status === 409 && j.error === 'offset') at = j.have;            // carry on where it has got to
      else if ((r.status === 503 || r.status === 0) && tries++ < 40) { await new Promise((res) => setTimeout(res, 300)); continue; }
      else break;                                                                 // failed: Nomad says why
      this.render(Object.assign({}, this.data, { state: 'receiving', total: file.size, written: at }));
    }
    await this.poll();
  },
  async apply() {
    const d = this.data || {};
    if (!d.ready) return;
    if (!confirm(`Restart into ${d.ready.version}? Everything playing stops for about a minute. If it doesn't start right, ${NOMAD_NAME} goes back to ${d.version} on its own.`)) return;
    // the version shown here: Nomad refuses if a different build was checked since
    const r = await adminFetch('/api/firmware/apply?version=' + encodeURIComponent(d.ready.version), { method: 'POST' });
    if (!r.ok) { const j = await r.json().catch(() => ({})); this.el('fw-msg').textContent = j.error || 'HTTP ' + r.status; return; }
    this.el('fw-ready').hidden = true;
    this.el('fw-msg').textContent = 'Restarting. This page reconnects when ' + NOMAD_NAME + ' is back.';
    await new Promise((res) => setTimeout(res, 8000));
    for (let i = 0; i < 60; i++) {
      const back = await this.load();
      if (back) { this.el('fw-msg').textContent = ''; return; }
      await new Promise((res) => setTimeout(res, 3000));
    }
  },
  async discard() {
    await adminFetch('/api/firmware/abort', { method: 'POST' });
    this.load();
  },
};
document.addEventListener('DOMContentLoaded', () => {
  if (!document.getElementById('fw-card')) return;
  Firmware.el('fw-pull').addEventListener('click', () => Firmware.pull());
  Firmware.el('fw-pick').addEventListener('click', () => Firmware.el('fw-file').click());
  Firmware.el('fw-file').addEventListener('change', () => { const f = Firmware.el('fw-file').files[0]; Firmware.el('fw-file').value = ''; if (f) Firmware.upload(f); });
  Firmware.el('fw-apply').addEventListener('click', () => Firmware.apply());
  Firmware.el('fw-discard').addEventListener('click', () => Firmware.discard());
  setTimeout(() => Firmware.load(), 1200);
});

/* WiFi QR code (assets/nomad-qr.js, loaded on first open). Admin only: /settings shows
   the hotspot password only to the admin. A second code opens the pages for phones
   already on the WiFi. */
const WifiQR = {
  which: 'wifi', ssid: '', pass: '',
  async load() {
    if (window.NomadQR) return;
    await new Promise((res, rej) => { const s = document.createElement('script'); s.src = '/assets/nomad-qr.js?v=1'; s.onload = res; s.onerror = rej; document.head.appendChild(s); });
  },
  draw() {
    const page = location.origin + '/';
    const text = this.which === 'wifi' ? NomadQR.wifi(this.ssid, this.pass) : page;
    NomadQR.draw(document.getElementById('qr-canvas'), text, { ecl: 'M', scale: 10, margin: 2 });
    document.getElementById('qr-title').textContent = this.which === 'wifi' ? 'Join the WiFi' : 'Open the pages';
    document.querySelector('.qr-cap').textContent = this.which === 'wifi' ? ''
      : `For phones already on the WiFi: ${page}`;
    document.getElementById('qr-show-wifi').className = 'btn ' + (this.which === 'wifi' ? 'btn-primary' : 'btn-secondary');
    document.getElementById('qr-show-page').className = 'btn ' + (this.which === 'page' ? 'btn-primary' : 'btn-secondary');
  },
  async open() {
    const msg = document.getElementById('wifi-msg');
    try {
      const s = await (await adminFetch('/settings', { cache: 'no-store' })).json();
      if (s.wifiPassword === '__set__') { msg.textContent = 'Sign in first.'; return; }
      this.ssid = s.wifiSSID || ''; this.pass = s.wifiPassword || '';
      await this.load();
    } catch (e) { msg.textContent = "Couldn't make the code: " + e.message; return; }
    document.getElementById('qr-ssid').textContent = this.ssid;
    document.getElementById('qr-pass').textContent = this.pass || 'None';
    this.which = 'wifi';
    this.draw();
    document.getElementById('qr-pop').hidden = false;
  },
  close() {
    if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
    document.getElementById('qr-pop').hidden = true;
  },
};
document.addEventListener('DOMContentLoaded', () => {
  const pop = document.getElementById('qr-pop');
  if (!pop) return;
  document.getElementById('qr-open').addEventListener('click', () => WifiQR.open());
  document.getElementById('qr-close').addEventListener('click', () => WifiQR.close());
  pop.addEventListener('click', (e) => { if (e.target === pop) WifiQR.close(); });
  document.addEventListener('keydown', (e) => { if (e.key === 'Escape' && !pop.hidden) WifiQR.close(); });
  document.getElementById('qr-show-wifi').addEventListener('click', () => { WifiQR.which = 'wifi'; WifiQR.draw(); });
  document.getElementById('qr-show-page').addEventListener('click', () => { WifiQR.which = 'page'; WifiQR.draw(); });
  document.getElementById('qr-full').addEventListener('click', () => {
    if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
    else if (pop.requestFullscreen) pop.requestFullscreen().catch(() => {});
  });
});

/* Activity (GET /api/usage, NomadUsage.h): counters since this start or all time. */
const Usage = {
  data: null, view: 'now',
  NAMES: { movies: 'Movies', shows: 'Shows', music: 'Music', books: 'Books', gallery: 'Gallery', files: 'Files', games: 'Games',
    maps: 'Maps', archive: 'Archive', translate: 'Translate', cookbook: 'Cookbook', workshop: 'Workshop', chat: 'Chat' },
  size(b) { return b >= 1e9 ? (b / 1e9).toFixed(1) + ' GB' : b >= 1e6 ? Math.round(b / 1e6) + ' MB' : Math.round(b / 1e3) + ' KB'; },
  async load() {
    try {
      const r = await adminFetch('/api/usage', { cache: 'no-store' });
      if (!r.ok || !/json/.test(r.headers.get('content-type') || '')) {
        document.getElementById('use-tiles').innerHTML = `<div class="adm-tiles-note">This firmware doesn't count use yet.</div>`;
        return;
      }
      this.data = await r.json();
      this.draw();
    } catch (e) {}
  },
  draw() {
    const d = this.data; if (!d) return;
    const v = this.view === 'all' ? d.all : d.now;
    document.querySelectorAll('.use-when .btn').forEach((b) => { b.className = 'btn ' + (b.dataset.v === this.view ? 'btn-primary' : 'btn-secondary'); });
    const tiles = [[v.peak, 'most at once'], [v.plays.toLocaleString(), v.plays === 1 ? 'play' : 'plays'], [this.size(v.bytes), 'sent']];
    if (this.view === 'now') tiles.push([d.now.phones, 'online']);
    else tiles.push([d.all.boots, d.all.boots === 1 ? 'start' : 'starts']);
    document.getElementById('use-tiles').innerHTML = tiles.map(([n, l]) => `<div class="adm-tile"><b>${Activity.esc(n)}</b><span>${Activity.esc(l)}</span></div>`).join('');
    // most played and pages opened are all-time counts
    const top = (d.top || []).slice(0, 5);
    document.getElementById('use-top').innerHTML = top.length ? '<h3>Most played</h3>' + top.map(([p, n]) =>
      `<div class="use-row"><span title="${Activity.esc(p)}">${Activity.esc(p.split('/').pop().replace(/\.[^.]+$/, ''))}</span><b>${n}</b></div>`).join('') : '';
    const pages = Object.entries(d.pages || {}).filter(([, n]) => n > 0).sort((a, b) => b[1] - a[1]).slice(0, 6);
    const most = pages.length ? pages[0][1] : 1;
    document.getElementById('use-pages').innerHTML = pages.length ? '<h3>Pages opened</h3>' + pages.map(([k, n]) =>
      `<div class="use-bar"><span>${Activity.esc(this.NAMES[k] || k)}</span><i style="width:${Math.max(2, Math.round(n / most * 100))}%"></i><b>${n}</b></div>`).join('') : '';
  },
};
document.addEventListener('DOMContentLoaded', () => {
  if (!document.getElementById('use-card')) return;
  document.querySelectorAll('.use-when .btn').forEach((b) => b.addEventListener('click', () => { Usage.view = b.dataset.v; Usage.draw(); }));
  document.getElementById('use-reset').addEventListener('click', async () => {
    if (!confirm('Reset every count and the most played list?')) return;
    await adminFetch('/api/usage/reset', { method: 'POST' });
    Usage.load();
  });
  setTimeout(() => Usage.load(), 1800);
});
