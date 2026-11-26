// setup_flow_test.mjs - the firmware's /setup page in a real browser (Chromium via Playwright),
// against a stand-in for Nomad's three auth routes. Checks what the page sends: the code, and a
// PBKDF2 record of the password that the server can verify (never the password itself).
//
//   node tools/setuptest/setup_flow_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { pbkdf2Sync } from 'node:crypto';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) { console.log('SKIP  setup_flow_test: Playwright is not installed'); process.exit(0); }
const hdr = readFileSync(join(dirname(fileURLToPath(import.meta.url)), '../../firmware/JcorpNomadProject/NomadSetupPage.h'), 'utf8');
const html = hdr.slice(hdr.indexOf('R"NOMAD(') + 8, hdr.lastIndexOf(')NOMAD"'));

const CODE = '48291375';
let codeShown = false, setBody = null, tries = 0, settingsAsk = null;
const server = createServer((req, res) => {
  let body = '';
  req.on('data', (c) => { body += c; });
  req.on('end', () => {
    const json = (code, o) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(o)); };
    if (req.url === '/setup') { res.writeHead(200, { 'content-type': 'text/html' }); return res.end(html); }
    if (req.url === '/auth/challenge') return json(200, { mode: setBody ? 'v2' : 'setup', setup: !setBody, code: codeShown });
    if (req.url === '/auth/setup-code') { codeShown = true; return json(200, { status: 'shown', left: 600 }); }
    if (req.url === '/auth/setup') {
      const d = JSON.parse(new URLSearchParams(body).get('body'));
      if (d.code !== CODE) { tries++; return json(401, { error: 'Wrong code', left: 5 - tries }); }
      setBody = d;
      res.setHeader('Set-Cookie', 'nomad_admin=' + 'ab'.repeat(32) + '; Path=/; HttpOnly; SameSite=Strict; Max-Age=2592000');
      return json(200, { status: 'set', ok: true, kept: !!d.remember, days: 30 });
    }
    if (req.url === '/settings') {
      settingsAsk = { header: req.headers['x-nomad-admin'], cookie: req.headers.cookie || '' };
      return json(200, { wifiSSID: 'Nomad', wifiPassword: 'kmpx-rtqe-wnab' });
    }
    if (req.url === '/admin') { res.writeHead(200, { 'content-type': 'text/html' }); return res.end('<p id=adm>admin</p>'); }
    res.writeHead(404); res.end();
  });
});
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${server.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };

const browser = await chromium.launch();
const page = await browser.newPage();
await page.goto(base + '/setup');
await page.click('#ask');
await page.waitForSelector('#form:not([hidden])');
check(codeShown, 'asking for a code reaches /auth/setup-code');
await page.fill('#code', '1111 2222'); await page.fill('#pw', 'purple lantern river mug'); await page.fill('#pw2', 'purple lantern river mug');
await page.click('#set');
await page.waitForFunction(() => /Wrong code/.test(document.getElementById('msg').textContent));
check(tries === 1, 'a wrong code is sent and refused');
await page.fill('#pw', 'short'); await page.fill('#pw2', 'short'); await page.fill('#code', '4829 1375');
await page.click('#set');
await page.waitForFunction(() => /at least 10/.test(document.getElementById('msg').textContent));
check(!setBody, 'a short password is stopped in the page');
await page.fill('#pw', 'purple lantern river mug'); await page.fill('#pw2', 'purple lantern river mug');
await page.click('#set');
await page.waitForURL(base + '/admin', { timeout: 30000 });
check(!!setBody && setBody.code === '48291375', 'the code goes with spaces removed');
check(!!setBody && !JSON.stringify(setBody).includes('purple'), 'the password itself is never sent');
if (setBody) {
  const want = pbkdf2Sync('purple lantern river mug', Buffer.from(setBody.salt, 'hex'), setBody.iter, 32, 'sha256').toString('hex');
  check(setBody.key === want && setBody.iter === 10000 && setBody.salt.length === 32, 'the record is PBKDF2-SHA256 of the password, 10,000 rounds');
}
check(!!setBody && setBody.cookie === true, 'the page asks for the session as a cookie');
check(!!settingsAsk && settingsAsk.header === '1' && settingsAsk.cookie.includes('nomad_admin=' + 'ab'.repeat(32)),
      'the settings check carries the cookie and X-Nomad-Admin');
const kept = await page.evaluate(() => [localStorage.getItem('nomad_admin_token'), sessionStorage.getItem('nomad_admin_token'),
                                         localStorage.getItem('nomad_admin_hint')]);
check(kept[0] === null && kept[1] === null, 'no token is kept in the browser');
check(kept[2] === '1', 'a kept sign-in leaves the hint NomadAdmin reads');
check(await page.evaluate(() => document.cookie.indexOf('nomad_admin') < 0), 'the cookie is HttpOnly: no script reads it');
await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
