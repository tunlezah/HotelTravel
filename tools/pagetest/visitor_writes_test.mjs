// visitor_writes_test.mjs - the card pages' side of the visitor write policy (plan 6.2 §4.4,
// step 5), in a real browser (Chromium via Playwright) against a stand-in for the firmware:
//   - admin: the one-time "uploads were turned off" notice, and "Keep them off" saving v2
//     without echoing ulReset back
//   - Files: the upload button hidden for a visitor with uploads off, shown for a browser
//     signed in as the admin
//   - Cookbook: a signed-in admin's /save and /delete carry the sign-in
//   - Whiteboard: 507, 413 and 403 stop the retry loop with a message
//
//   node tools/pagetest/visitor_writes_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  visitor_writes_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json',
                '.svg': 'image/svg+xml', '.png': 'image/png' };

let uiCfg = {};
const posts = [];               // every write the pages send: { url, headers, body }
let saveStatus = 200;
const server = createServer((req, res) => {
  let body = '';
  req.on('data', (c) => { body += c; });
  req.on('end', async () => {
    const url = new URL(req.url, 'http://x');
    const json = (code, o) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(o)); };
    if (req.method === 'POST') posts.push({ url: url.pathname, headers: req.headers, body });
    if (url.pathname === '/api/ui-config') return req.method === 'POST' ? json(200, { status: 'saved' }) : json(200, uiCfg);
    if (url.pathname === '/auth/challenge') return json(200, { mode: 'v2' });
    if (url.pathname === '/save') { res.writeHead(saveStatus, { 'content-type': 'text/plain' }); return res.end(saveStatus === 200 ? 'OK' : 'no'); }
    if (url.pathname === '/delete' || url.pathname === '/mkdir') { res.writeHead(200); return res.end('OK'); }
    if (url.pathname === '/listfiles') return json(200, []);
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

// --- admin: the notice after an old config was read as off
{
  uiCfg = { v: 2, hiddenPages: [], uploadsDisabled: true, ulReset: true, dlOff: [], ulOff: [], motd: '' };
  const page = await browser.newPage();
  await page.goto(base + '/admin.html');
  await page.waitForFunction(() => !document.getElementById('ui-ul-reset').hidden, null, { timeout: 5000 }).catch(() => {});
  check(await page.evaluate(() => !document.getElementById('ui-ul-reset').hidden), 'admin: the notice shows with ulReset');
  check(await page.evaluate(() => !document.getElementById('ui-uploads').checked), 'admin: the uploads master shows off');
  posts.length = 0;
  await page.evaluate(() => document.getElementById('ui-ul-keep').click());
  await page.waitForFunction(() => document.getElementById('ui-ul-reset').hidden, null, { timeout: 5000 }).catch(() => {});
  const sent = posts.find((p) => p.url === '/api/ui-config');
  const cfg = sent ? JSON.parse(new URLSearchParams(sent.body).get('body')) : {};
  check(sent && cfg.v === 2 && cfg.uploadsDisabled === true, '"Keep them off" saves v2 with uploads off');
  check(sent && !('ulReset' in cfg), 'ulReset is never sent back');
  check(await page.evaluate(() => document.getElementById('ui-ul-reset').hidden), 'the notice goes once saved');
  await page.close();

  uiCfg = { v: 2, hiddenPages: [], uploadsDisabled: false, dlOff: [], ulOff: [], motd: '' };
  const p2 = await browser.newPage();
  await p2.goto(base + '/admin.html');
  await p2.waitForFunction(() => document.getElementById('ui-uploads').checked, null, { timeout: 5000 }).catch(() => {});
  check(await p2.evaluate(() => document.getElementById('ui-ul-reset').hidden), 'admin: no notice without ulReset');
  await p2.close();
}

// --- Files: who sees the upload button with visitor uploads off
{
  uiCfg = { v: 2, uploadsDisabled: true, ulOff: [] };
  const visitor = await browser.newPage();
  await visitor.goto(base + '/files.html');
  await visitor.waitForTimeout(800);
  check(await visitor.evaluate(() => getComputedStyle(document.getElementById('uploadBtn')).display === 'none'),
        'Files: no upload button for a visitor with uploads off');
  await visitor.close();
  const ctx = await browser.newContext();
  await ctx.addInitScript(() => sessionStorage.setItem('nomad_admin_token', 'ab'.repeat(32)));
  const owner = await ctx.newPage();
  await owner.goto(base + '/files.html');
  await owner.waitForFunction(() => getComputedStyle(document.getElementById('uploadBtn')).display !== 'none', null, { timeout: 5000 }).catch(() => {});
  check(await owner.evaluate(() => getComputedStyle(document.getElementById('uploadBtn')).display !== 'none'),
        'Files: a signed-in admin keeps the upload button');
  check(await owner.evaluate(() => NomadUI.authHeaders()['X-Admin-Token'] === 'ab'.repeat(32)), 'NomadUI.authHeaders() carries the sign-in');
  check(await owner.evaluate(() => NomadUpload._headers()['X-Admin-Token'] === 'ab'.repeat(32)), 'the uploader uses the same sign-in');
  await ctx.close();
  const v2 = await browser.newPage();
  await v2.goto(base + '/files.html');
  check(await v2.evaluate(() => !('X-Admin-Token' in NomadUI.authHeaders()) && !NomadUI.canUpload({ uploadsDisabled: true }, 'files')),
        'a visitor sends no sign-in and gets no upload button');
  await v2.close();
}

// --- Cookbook: the admin's edits carry the sign-in
{
  uiCfg = { v: 2, uploadsDisabled: true, ulOff: [] };
  const ctx = await browser.newContext();
  await ctx.addInitScript(() => sessionStorage.setItem('nomad_admin_token', 'cd'.repeat(32)));
  const page = await ctx.newPage();
  await page.goto(base + '/cookbook.html');
  await page.waitForTimeout(500);
  posts.length = 0;
  await page.evaluate(async () => {
    editingPath = '/Cookbook/Soup.md';
    window.confirm = () => true;
    await deleteRecipe().catch(() => {});
  });
  const del = posts.find((p) => p.url === '/delete');
  check(del && del.headers['x-admin-token'] === 'cd'.repeat(32), 'Cookbook: /delete carries the sign-in');
  await ctx.close();
}

// --- Whiteboard: answers a retry won't change stop the loop
for (const [status, text] of [[507, /board is full/], [413, /layer is full/], [403, /turned off/]]) {
  saveStatus = status;
  const page = await browser.newPage();
  await page.goto(base + '/Games/Whiteboard.html');
  posts.length = 0;
  await page.evaluate(async () => {
    mode = 'live'; mineChecked = true; savePending = true;
    await doSave();
  });
  await page.waitForTimeout(2500);
  const saves = posts.filter((p) => p.url === '/save').length;
  const info = await page.evaluate(() => document.getElementById('liveInfo').textContent);
  check(saves === 1, `Whiteboard ${status}: one /save, no retries (saw ${saves})`);
  check(text.test(info), `Whiteboard ${status}: says "${info}"`);
  check(await page.evaluate(() => layerFull), `Whiteboard ${status}: stops drawing to the board`);
  await page.close();
}
saveStatus = 503;
{
  const page = await browser.newPage();
  await page.goto(base + '/Games/Whiteboard.html');
  posts.length = 0;
  await page.evaluate(async () => { mode = 'live'; mineChecked = true; savePending = true; await doSave(); });
  await page.waitForTimeout(2500);
  check(posts.filter((p) => p.url === '/save').length >= 2, 'Whiteboard 503: still retried');
  await page.close();
}

await browser.close();
server.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
