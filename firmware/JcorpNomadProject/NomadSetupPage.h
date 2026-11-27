// NomadSetupPage.h - the page that sets the first admin password, or resets a forgotten one,
// with a code from Nomad's screen (plan 6.1 §4.4). Served by the firmware at /setup.
//
// The product's name (NOMAD_APP_NAME, NomadBrand.h) can't be written into a page served
// straight from flash, so the page asks: /auth/challenge, which it fetches first anyway,
// carries it, and the page puts it into every [data-brand] and its messages.
//
// It lives in the firmware, not on the card, so a unit that was never claimed (under the old
// firmware everyone was admin) can be claimed whatever interface is on its card: updating the
// interface needs an admin, which would otherwise be a deadlock. Self-contained (no card
// assets), served straight from flash with no RAM copy.
//
// The crypto between CRYPTO-BEGIN/END is assets/nomad-crypto.js's NomadCrypto, copied verbatim; the rules
// between RULES-BEGIN/END are the same text as admin.js's. tools/setuptest checks both.
#pragma once
static const char kNomadSetupPage[] = R"NOMAD(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Set up</title>
<style>
:root{color-scheme:dark}
body{margin:0;font:16px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:#071226;color:#eaf6ff}
main{max-width:26rem;margin:0 auto;padding:1.5rem 1.1rem 3rem}
h1{font-size:1.5rem;margin:.2rem 0 .6rem;color:#4aa3ff}
p{margin:.5rem 0;color:#c7d6ea}
label{display:block;margin:.9rem 0 .25rem;color:#93a9c6;font-size:.9rem}
input[type=text],input[type=password]{box-sizing:border-box;width:100%;padding:.7rem .8rem;border-radius:.6rem;border:1px solid #284468;background:#0d1d38;color:#eaf6ff;font-size:1.05rem}
input#code{letter-spacing:.2em;font-size:1.4rem;text-align:center}
.row{display:flex;gap:.5rem;align-items:center;margin-top:.8rem;color:#c7d6ea}
button{margin-top:1.1rem;width:100%;padding:.85rem;border:0;border-radius:.6rem;background:#4aa3ff;color:#071226;font-weight:700;font-size:1.05rem}
button[disabled]{opacity:.5}
.msg{min-height:1.4em;margin-top:.9rem;color:#ffc107}
.ok{color:#28a745}
a{color:#4aa3ff}
[hidden]{display:none}
</style></head>
<body><main>
<h1 id="title">Set up <span data-brand>Travel</span></h1>
<div id="intro"><p>Nobody can change <span data-brand>Travel</span>'s settings until an admin password is set. To set it you need a code from <span data-brand>Travel</span>'s screen, so only someone holding <span data-brand>Travel</span> can do this.</p>
<button id="ask">Show the code on <span data-brand>Travel</span>'s screen</button></div>
<form id="form" hidden autocomplete="off">
<label for="code">Code on <span data-brand>Travel</span>'s screen</label>
<input id="code" type="text" inputmode="numeric" maxlength="11" placeholder="0000 0000" autocomplete="one-time-code">
<label for="pw">New admin password</label>
<input id="pw" type="password" autocomplete="new-password">
<label for="pw2">The same again</label>
<input id="pw2" type="password" autocomplete="new-password">
<p style="font-size:.85rem;color:#93a9c6">At least 10 characters. Four or more words in a row is easy to remember and hard to guess.</p>
<div class="row"><input id="keep" type="checkbox" checked><label for="keep" style="margin:0">Keep me signed in on this device</label></div>
<button id="set" type="submit">Set the password</button>
</form>
<div id="done" hidden><p><span data-brand>Travel</span> is already set up. <a href="/admin">Open the admin page</a>.</p></div>
<div id="msg" class="msg" role="status"></div>
</main>
<script>
/*CRYPTO-BEGIN*/
const NomadCrypto = (() => {
  const K = new Int32Array([
    0x428a2f98, 0x71374491, -0x4a3f0431, -0x164a245b, 0x3956c25b, 0x59f111f1, -0x6dc07d5c, -0x54e3a12b,
    -0x27f85568, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, -0x7f214e02, -0x6423f959, -0x3e640e8c,
    -0x1b64963f, -0x1041b87a, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    -0x67c1aeae, -0x57ce3993, -0x4ffcd838, -0x40a68039, -0x391ff40d, -0x2a586eb9, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, -0x7e3d36d2, -0x6d8dd37b,
    -0x5d40175f, -0x57e599b5, -0x3db47490, -0x3893ae5d, -0x2e6d17e7, -0x2966f9dc, -0xbf1ca7b, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, -0x7b3787ec, -0x7338fdf8, -0x6f410006, -0x5baf9315, -0x41065c09, -0x398e870e]);
  const W = new Int32Array(64);
  function block(H, b, o) {
    for (let i = 0; i < 16; i++) W[i] = (b[o + 4 * i] << 24) | (b[o + 4 * i + 1] << 16) | (b[o + 4 * i + 2] << 8) | b[o + 4 * i + 3];
    for (let i = 16; i < 64; i++) {
      const x = W[i - 15], y = W[i - 2];
      W[i] = (((x >>> 7) | (x << 25)) ^ ((x >>> 18) | (x << 14)) ^ (x >>> 3)) + W[i - 16] +
             (((y >>> 17) | (y << 15)) ^ ((y >>> 19) | (y << 13)) ^ (y >>> 10)) + W[i - 7] | 0;
    }
    let a = H[0], b1 = H[1], c = H[2], d = H[3], e = H[4], f = H[5], g = H[6], h = H[7];
    for (let i = 0; i < 64; i++) {
      const t1 = h + (((e >>> 6) | (e << 26)) ^ ((e >>> 11) | (e << 21)) ^ ((e >>> 25) | (e << 7))) + ((e & f) ^ (~e & g)) + K[i] + W[i] | 0;
      const t2 = (((a >>> 2) | (a << 30)) ^ ((a >>> 13) | (a << 19)) ^ ((a >>> 22) | (a << 10))) + ((a & b1) ^ (a & c) ^ (b1 & c)) | 0;
      h = g; g = f; f = e; e = d + t1 | 0; d = c; c = b1; b1 = a; a = t1 + t2 | 0;
    }
    H[0] = H[0] + a | 0; H[1] = H[1] + b1 | 0; H[2] = H[2] + c | 0; H[3] = H[3] + d | 0;
    H[4] = H[4] + e | 0; H[5] = H[5] + f | 0; H[6] = H[6] + g | 0; H[7] = H[7] + h | 0;
  }
  const IV = [0x6a09e667, -0x4498517b, 0x3c6ef372, -0x5ab00ac6, 0x510e527f, -0x64fa9774, 0x1f83d9ab, 0x5be0cd19];
  function sha256(msg) {
    const len = msg.length, total = ((len + 9 + 63) >> 6) << 6, b = new Uint8Array(total);
    b.set(msg); b[len] = 0x80;
    const bits = len * 8;
    b[total - 4] = bits >>> 24; b[total - 3] = bits >>> 16; b[total - 2] = bits >>> 8; b[total - 1] = bits;
    b[total - 5] = Math.floor(bits / 0x100000000);
    const H = new Int32Array(IV);
    for (let o = 0; o < total; o += 64) block(H, b, o);
    const out = new Uint8Array(32);
    for (let i = 0; i < 8; i++) { out[4 * i] = H[i] >>> 24; out[4 * i + 1] = H[i] >>> 16; out[4 * i + 2] = H[i] >>> 8; out[4 * i + 3] = H[i]; }
    return out;
  }
  function hmac(key, msg) {
    if (key.length > 64) key = sha256(key);
    const ip = new Uint8Array(64 + msg.length), op = new Uint8Array(96);
    for (let i = 0; i < 64; i++) { const k = key[i] || 0; ip[i] = k ^ 0x36; op[i] = k ^ 0x5c; }
    ip.set(msg, 64);
    op.set(sha256(ip), 64);
    return sha256(op);
  }
  // one 32-byte block (all the key needs); the HMAC's padded-key states are worked out once
  function pbkdf2(password, salt, iter) {
    let key = password;
    if (key.length > 64) key = sha256(key);
    const ipad = new Uint8Array(64), opad = new Uint8Array(64);
    for (let i = 0; i < 64; i++) { const k = key[i] || 0; ipad[i] = k ^ 0x36; opad[i] = k ^ 0x5c; }
    const Hi = new Int32Array(IV), Ho = new Int32Array(IV);
    block(Hi, ipad, 0); block(Ho, opad, 0);
    // a 32-byte message after the 64-byte pad: one more block, padded for 96 bytes
    const tail = new Uint8Array(64);
    tail[32] = 0x80; tail[62] = 0x03; tail[63] = 0x00;   // 96 * 8 = 768 bits = 0x300
    const H = new Int32Array(8), word = (h) => { const o = new Uint8Array(32); for (let i = 0; i < 8; i++) { o[4 * i] = h[i] >>> 24; o[4 * i + 1] = h[i] >>> 16; o[4 * i + 2] = h[i] >>> 8; o[4 * i + 3] = h[i]; } return o; };
    const step = (msg32) => {
      tail.set(msg32, 0);
      H.set(Hi); block(H, tail, 0); const inner = word(H);
      tail.set(inner, 0);
      H.set(Ho); block(H, tail, 0); return word(H);
    };
    // U1 = HMAC(P, salt || 00000001): the salt is not 32 bytes, so the general HMAC
    const s = new Uint8Array(salt.length + 4); s.set(salt); s[salt.length + 3] = 1;
    let u = hmac(password, s);
    const out = u.slice();
    for (let n = 1; n < iter; n++) { u = step(u); for (let i = 0; i < 32; i++) out[i] ^= u[i]; }
    return out;
  }
  const hex = (b) => Array.from(b, (x) => x.toString(16).padStart(2, '0')).join('');
  const unhex = (s) => new Uint8Array((s.match(/../g) || []).map((x) => parseInt(x, 16)));
  const utf8 = (s) => new TextEncoder().encode(s);
  return { sha256, hmac, pbkdf2, hex, unhex, utf8 };
})();
/*CRYPTO-END*/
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
(function () {
  var $ = function (id) { return document.getElementById(id); };
  var say = function (t, good) { $('msg').textContent = t || ''; $('msg').className = good ? 'msg ok' : 'msg'; };
  var post = function (url, body) {
    var opt = { method: 'POST', cache: 'no-store', headers: { 'Content-Type': 'application/x-www-form-urlencoded' } };
    if (body) opt.body = new URLSearchParams({ body: JSON.stringify(body) });
    return fetch(url, opt);
  };
  var reset = false;
  // the product's name, from the challenge; until then the one written in the page
  var NAME = 'Travel';
  function brand(n) {
    if (typeof n !== 'string' || !n || n.length > 40) return;
    NAME = n;
    document.querySelectorAll('[data-brand]').forEach(function (e) { e.textContent = n; });
    document.title = $('title').textContent;
  }
  function showForm() { $('intro').hidden = true; $('form').hidden = false; $('code').focus(); }
  async function start() {
    var ch = {};
    try { ch = await (await fetch('/auth/challenge', { cache: 'no-store' })).json(); } catch (e) { say("Couldn't reach " + NAME + "."); return; }
    brand(ch.name);
    reset = !!ch.reset;
    if (reset) { $('title').textContent = document.title = 'Reset the admin password'; say('Other devices will be signed out.'); }
    var claimed = ch.mode === 'v2' || ch.mode === 'legacy';
    if (claimed && !reset) { $('intro').hidden = true; $('done').hidden = false; return; }
    if (ch.code || reset) showForm();
  }
  $('ask').addEventListener('click', async function () {
    $('ask').disabled = true;
    try {
      var r = await post('/auth/setup-code');
      var j = await r.json().catch(function () { return {}; });
      if (r.ok) { showForm(); say('Look at ' + NAME + '’s screen: type the code shown there. It works for 10 minutes.'); }
      else if (r.status === 429) say('Wait ' + (j.wait || 60) + ' seconds, then ask again.');
      else if (r.status === 409) { $('intro').hidden = true; $('done').hidden = false; }
      else say(NAME + ' said no (' + r.status + ').');
    } catch (e) { say("Couldn't reach " + NAME + "."); }
    $('ask').disabled = false;
  });
  $('form').addEventListener('submit', async function (ev) {
    ev.preventDefault();
    var code = $('code').value.replace(/[\s-]/g, ''), pw = $('pw').value;
    if (!/^\d{8}$/.test(code)) { say('The code is 8 digits.'); return; }
    if (pw !== $('pw2').value) { say("The two passwords don't match."); return; }
    var problem = nomadPwProblem(pw, '', '');
    if (problem) { say(problem); return; }
    $('set').disabled = true;
    say('Working…');
    try {
      var salt = crypto.getRandomValues(new Uint8Array(16)), iter = 10000, keep = $('keep').checked;
      var key = NomadCrypto.pbkdf2(NomadCrypto.utf8(pw), salt, iter);
      // the session comes back as an HttpOnly cookie no page can read (plan 6.3, D7)
      var r = await post('/auth/setup', { code: code, salt: NomadCrypto.hex(salt), iter: iter, key: NomadCrypto.hex(key), remember: keep, cookie: true });
      var j = await r.json().catch(function () { return {}; });
      if (!r.ok) {
        $('set').disabled = false;
        if (r.status === 401) say('Wrong code' + (j.left ? ' (' + j.left + (j.left === 1 ? ' try' : ' tries') + ' left).' : '. That code is used up: ask for a new one.'));
        else if (r.status === 410) { say("That code has gone. Ask for a new one."); $('intro').hidden = false; $('form').hidden = true; }
        else if (r.status === 429) say('Wait ' + (j.wait || 60) + ' seconds.');
        else if (r.status === 409) { $('form').hidden = true; $('done').hidden = false; }
        else say(NAME + ' said no (' + r.status + ').');
        return;
      }
      // what NomadAdmin (nomad-utils.js) keeps: a hint that this phone signed in, never the token
      try {
        ['nomad_admin_token', 'nomad_admin_hint'].forEach(function (k) { sessionStorage.removeItem(k); localStorage.removeItem(k); });
        (keep ? localStorage : sessionStorage).setItem('nomad_admin_hint', '1');
      } catch (e) {}
      // guests know the WiFi password: it must not be the admin password too
      try {
        var s = await (await fetch('/settings', { cache: 'no-store', headers: { 'X-Nomad-Admin': '1' } })).json();
        var again = nomadPwProblem(pw, s.wifiSSID, s.wifiPassword);
        if (again) { say(again + ' Set another on the admin page under Admin password.'); $('set').disabled = false; return; }
      } catch (e) {}
      say('Admin password set.', true);
      location.replace('/admin');
    } catch (e) { $('set').disabled = false; say("Couldn't reach " + NAME + "."); }
  });
  document.title = $('title').textContent;
  start();
})();
</script>
</body></html>
)NOMAD";
