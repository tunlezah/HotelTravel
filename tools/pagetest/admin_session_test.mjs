// admin_session_test.mjs - the admin sign-in as a cookie, and the password re-check
// (plan 6.3 §4.5, step 8), in a real browser (Chromium via Playwright) against a stand-in for
// Nomad's /auth routes that checks the challenge answers with Node's own crypto:
//   - admin.html signs in asking for a cookie, sends the phone's time, keeps no token
//   - every admin request carries X-Nomad-Admin and the cookie; no script can read the cookie
//   - NomadAdmin.fetch: a 403 {"confirm":true} brings up the prompt; the right password is
//     proved (never sent), and the request goes again; a wrong one says so; Cancel gives up
//   - a page from before this release (X-Admin-Token in localStorage) loses that copy
//
//   node tools/pagetest/admin_session_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { createHmac, pbkdf2Sync, randomBytes } from 'node:crypto';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  admin_session_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.svg': 'image/svg+xml' };

const PW = 'purple lantern river mug', SALT = randomBytes(16), ITER = 1000;
const KEY = pbkdf2Sync(PW, SALT, ITER, 32, 'sha256');
const TOKEN = 'cd'.repeat(32);
const nonces = new Set();
let loginBody = null, confirmed = false, confirmTries = 0, gatedCalls = 0;
const seen = [];                       // { url, header, cookie } of admin requests
const signedIn = (req) => req.headers['x-nomad-admin'] === '1' && (req.headers.cookie || '').includes('nomad_admin=' + TOKEN);
const proofOk = (d) => {
  if (!d || !nonces.has(d.nonce)) return false;
  nonces.delete(d.nonce);
  return createHmac('sha256', KEY).update(Buffer.from(d.nonce, 'hex')).digest('hex') === d.proof;
};

const server = createServer((req, res) => {
  let body = '';
  req.on('data', (c) => { body += c; });
  req.on('end', async () => {
    const url = new URL(req.url, 'http://x');
    const json = (code, o, extra) => { res.writeHead(code, Object.assign({ 'content-type': 'application/json' }, extra || {})); res.end(JSON.stringify(o)); };
    const form = () => { try { return JSON.parse(new URLSearchParams(body).get('body')); } catch (e) { return null; } };
    if (url.pathname.startsWith('/auth/') || url.pathname.startsWith('/api/firmware') || url.pathname === '/settings')
      seen.push({ url: url.pathname, header: req.headers['x-nomad-admin'], cookie: req.headers.cookie || '' });
    if (url.pathname === '/auth/challenge') {
      const n = randomBytes(16).toString('hex');
      nonces.add(n);
      return json(200, { mode: 'v2', salt: SALT.toString('hex'), iter: ITER, nonce: n });
    }
    if (url.pathname === '/auth/login') {
      loginBody = form();
      if (!proofOk(loginBody)) return json(401, { error: 'Invalid password' });
      confirmed = true;
      return json(200, { ok: true, kept: !!loginBody.remember, days: 30 },
        { 'set-cookie': `nomad_admin=${TOKEN}; Path=/; HttpOnly; SameSite=Strict` + (loginBody.remember ? '; Max-Age=2592000' : '') });
    }
    if (url.pathname === '/auth/sessions') {
      return signedIn(req) ? json(200, { mode: 'v2', signedIn: 1, kept: 1, cookie: true, me: { kept: true, confirmed: 0 } }) : json(401, { error: 'Unauthorized' });
    }
    if (url.pathname === '/auth/confirm') {
      if (!signedIn(req)) return json(401, { error: 'Unauthorized' });
      confirmTries++;
      if (!proofOk(form())) return json(401, { error: 'Wrong password', confirm: true });
      confirmed = true;
      return json(200, { ok: true, for: 300 });
    }
    if (url.pathname === '/api/firmware/begin') {
      gatedCalls++;
      if (!signedIn(req)) return json(401, { error: 'Unauthorized' });
      if (!confirmed) return json(403, { error: 'Confirm your password', confirm: true });
      return json(200, { have: 0 });
    }
    if (url.pathname === '/settings') return signedIn(req) ? json(200, { adminPassword: '__set__', wifiSSID: 'Nomad', wifiPassword: 'kmpx-rtqe-wnab' }) : json(401, {});
    if (req.method !== 'GET') { res.writeHead(404); return res.end(); }
    const file = normalize(join(tpl, decodeURIComponent(url.pathname)));
    if (!file.startsWith(tpl)) { res.writeHead(403); return res.end(); }
    try {
      const data = await readFile(file);
      res.writeHead(200, { 'content-type': TYPES[extname(file)] || 'application/octet-stream' });
      res.end(data);
    } catch (e) { res.writeHead(404); res.end(); }
  });
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();
const ctx = await browser.newContext();
// a page from before this release left its token in localStorage
await ctx.addInitScript(() => { if (!sessionStorage.getItem('seeded')) { localStorage.setItem('nomad_admin_token', 'ef'.repeat(32)); sessionStorage.setItem('seeded', '1'); } });
const page = await ctx.newPage();
await page.goto(base + '/admin.html');

// --- signing in
await page.waitForSelector('#auth-overlay:not(.hidden)', { timeout: 10000 }).catch(() => {});
check(await page.evaluate(() => localStorage.getItem('nomad_admin_token') === null), 'the old kept token is removed on load');
await page.fill('#auth-password', PW);
await page.click('#auth-submit');
await page.waitForSelector('#auth-overlay.hidden', { state: 'attached', timeout: 15000 }).catch(() => {});
check(!!loginBody && loginBody.cookie === true, 'sign-in asks for a cookie');
check(!!loginBody && typeof loginBody.t === 'number' && Math.abs(loginBody.t - Date.now()) < 60000, "sign-in sends the phone's time");
check(!!loginBody && !JSON.stringify(loginBody).includes('purple'), 'the password itself is never sent');
check(await page.evaluate(() => document.getElementById('auth-overlay').classList.contains('hidden')), 'the sign-in box goes');
check(await page.evaluate(() => !localStorage.getItem('nomad_admin_token') && !sessionStorage.getItem('nomad_admin_token')), 'no token in either storage');
check(await page.evaluate(() => localStorage.getItem('nomad_admin_hint') === '1'), '"Keep me signed in" leaves only a hint');
check(await page.evaluate(() => document.cookie.indexOf('nomad_admin') < 0), 'no script can read the cookie');
await page.waitForTimeout(500);
const after = seen.filter((s) => s.url === '/settings' || s.url === '/auth/sessions').slice(-1)[0];
check(!!after && after.header === '1' && after.cookie.includes('nomad_admin=' + TOKEN), 'admin requests carry X-Nomad-Admin and the cookie');

// --- the password again
confirmed = false;
gatedCalls = 0;
let p = page.evaluate(() => NomadAdmin.fetch('/api/firmware/begin?size=1', { method: 'POST' }).then((r) => r.status));
await page.waitForSelector('.na-overlay.open', { timeout: 5000 }).catch(() => {});
check(await page.evaluate(() => !!document.querySelector('.na-overlay.open')), 'a 403 {"confirm":true} brings up the prompt');
await page.fill('.na-overlay input', 'wrong password here');
await page.click('.na-ok');
await page.waitForFunction(() => /Wrong password/.test(document.querySelector('.na-err').textContent), null, { timeout: 15000 }).catch(() => {});
check(await page.evaluate(() => /Wrong password/.test(document.querySelector('.na-err').textContent)), 'a wrong password says so and stays open');
await page.fill('.na-overlay input', PW);
await page.click('.na-ok');
const status = await p;
check(status === 200, `the right one, and the request goes again (got ${status})`);
check(gatedCalls === 2 && confirmTries === 2, 'one retry, after two answers');
check(await page.evaluate(() => !document.querySelector('.na-overlay.open')), 'the prompt closes');

confirmed = false;
p = page.evaluate(() => NomadAdmin.fetch('/api/firmware/begin?size=1', { method: 'POST' }).then((r) => r.status));
await page.waitForSelector('.na-overlay.open', { timeout: 5000 }).catch(() => {});
await page.click('.na-overlay button:not(.na-ok)');
check((await p) === 403, 'Cancel gives up with the 403');

await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
