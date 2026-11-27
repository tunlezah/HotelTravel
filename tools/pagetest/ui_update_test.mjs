// ui_update_test.mjs - the admin page's interface update (plan 6.6 §4.7), in Chromium, against a
// stand-in Nomad and a stand-in update site on another origin:
//   - nothing is fetched from the site until Check for updates
//   - the list's exact bytes reach Nomad (POST /api/update/manifest)
//   - files are staged by their index in the list with the list's own spelling; empty files are
//     left to Nomad; commit, then the page reloads
//   - every request to the site carries no cookie and no Referer
//   - a refusal shows Nomad's words; old firmware gets the "update firmware first" text
//
//   node tools/pagetest/ui_update_test.mjs        (prints SKIP without Playwright)
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { createHash } from 'node:crypto';
import { createRequire } from 'node:module';
import { dirname, extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';

const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright')); } catch (e) {
  console.log('SKIP  ui_update_test: Playwright is not installed'); process.exit(0);
}
const tpl = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', '..', 'SD_Card_Template'));
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.svg': 'image/svg+xml' };
const sha = (b) => createHash('sha256').update(b).digest('hex');

// the update site's files
const FILES = { '/admin.js': Buffer.from('// new admin\n'), '/assets/maps/fonts/Noto Sans Medium/0-255.pbf': Buffer.alloc(0),
                '/assets/new thing.js': Buffer.from('// new\n') };
const paths = Object.keys(FILES).sort((a, b) => (a.toLowerCase() < b.toLowerCase() ? -1 : 1));
const LIST = Buffer.from(['NOMADUI 2', 'channels experimental stable', 'build 2026112602', 'version 5.1', 'date 2026-11-26',
  'minfw 5.0.1', 'boards *', 'base ../ui/5.1/', `files ${paths.length}`, 'removes 1',
  ...paths.map((p) => `f ${FILES[p].length} ${sha(FILES[p])} ${p}`), 'd /old.js', 'end', 'sig 3045022100aa', ''].join('\n'));

let siteHits = [];
const site = createServer((req, res) => {
  siteHits.push({ url: req.url, cookie: req.headers.cookie || '', referer: req.headers.referer || '' });
  const h = { 'access-control-allow-origin': '*' };      // as GitHub Pages sends
  if (req.url.split('?')[0] === '/update/v1/stable/ui-manifest.txt') { res.writeHead(200, Object.assign(h, { 'content-type': 'text/plain' })); return res.end(LIST); }
  const m = /^\/update\/v1\/ui\/5\.1\/(.*)$/.exec(req.url);
  const p = m && '/' + decodeURIComponent(m[1]);
  if (p && FILES[p]) { res.writeHead(200, h); return res.end(FILES[p]); }
  res.writeHead(404, h); res.end();
});
await new Promise((r) => site.listen(0, '127.0.0.1', r));
const siteBase = `http://127.0.0.1:${site.address().port}`;

let env = {}, posted = null, staged = [], committed = false, phase = 'idle', checkReply = null;
const nomad = createServer((req, res) => {
  const chunks = [];
  req.on('data', (c) => chunks.push(c));
  req.on('end', async () => {
    const body = Buffer.concat(chunks);
    const url = new URL(req.url, 'http://x');
    const json = (code, o) => { res.writeHead(code, { 'content-type': 'application/json' }); res.end(JSON.stringify(o)); };
    if (url.pathname === '/auth/challenge') return json(200, { mode: 'v2' });
    if (url.pathname === '/auth/sessions') return json(200, { mode: 'v2', signedIn: 1, kept: 0, cookie: true, me: { kept: false, confirmed: 300 } });
    if (url.pathname === '/api/update/env') return json(200, env);
    if (url.pathname === '/api/update/manifest') { posted = body; phase = 'ready'; return json(202, { state: 'verifying' }); }
    if (url.pathname === '/api/update/check') {
      if (checkReply) return json(200, checkReply);
      if (phase === 'ready') return json(200, { state: 'ready', build: 2026112602, version: '5.1', date: '2026-11-26', channel: 'stable',
        files: 3, signer: 'tunlezah-2026', changed: [0], added: [1, 2], remove: [0], bytes: 20, installed: 2026112601 });
      if (phase === 'done') return json(200, { state: 'done', replaced: 3, removed: 1, failed: [] });
      return json(200, { state: phase });
    }
    if (url.pathname === '/api/update/stage') {
      staged.push({ i: +url.searchParams.get('i'), path: url.searchParams.get('path'), len: body.length, admin: req.headers['x-nomad-admin'] });
      return json(200, { staged: staged.length, need: 3 });
    }
    if (url.pathname === '/api/update/commit') { committed = true; phase = 'done'; return json(202, { state: 'committing' }); }
    if (url.pathname === '/api/update/abort') { phase = 'idle'; return json(200, { state: 'idle' }); }
    if (url.pathname.startsWith('/api/') || url.pathname.startsWith('/auth/') || url.pathname === '/settings') return json(404, {});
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
await new Promise((r) => nomad.listen(0, '127.0.0.1', r));
const base = `http://127.0.0.1:${nomad.address().port}`;
let pass = 0, fail = 0;
const check = (ok, what) => { if (ok) pass++; else { fail++; console.log('FAIL  ' + what); } };
const browser = await chromium.launch();
const ENV = { mode: 'station', firmware: '5.1', channel: 'stable', manifest: siteBase + '/update/v1/stable/ui-manifest.txt',
              source: 'tunlezah/travel on GitHub', flash: 'https://tunlezah.github.io/travel/flash/', uiFormat: 2, keys: 1,
              installed: { build: 2026112601, version: '5.0.1' }, phase: 'idle' };

async function open() {
  const ctx = await browser.newContext();
  await ctx.addInitScript(() => sessionStorage.setItem('nomad_admin_hint', '1'));
  const page = await ctx.newPage();
  await page.goto(base + '/admin.html');
  await page.waitForFunction(() => !document.getElementById('update-card').hidden, null, { timeout: 8000 }).catch(() => {});
  return { ctx, page };
}

{
  env = ENV;
  siteHits = [];
  const { ctx, page } = await open();
  await page.waitForTimeout(500);
  check(siteHits.length === 0, 'nothing is fetched from the update site on load');
  check(await page.evaluate(() => /2026112601/.test(document.getElementById('update-installed').textContent)), 'the installed build shows');
  check(await page.evaluate(() => !document.getElementById('update-check').disabled), 'Check is offered in WiFi Mode');
  await page.evaluate(() => document.getElementById('update-check').click());
  await page.waitForFunction(() => !document.getElementById('update-btn').hidden, null, { timeout: 8000 }).catch(() => {});
  check(!!posted && Buffer.compare(posted, LIST) === 0, "the list's exact bytes reach Nomad");
  const summary = await page.evaluate(() => document.getElementById('update-summary').textContent);
  check(/1 changed/.test(summary) && /2 new/.test(summary) && /1 file will be removed/.test(summary) && /tunlezah-2026/.test(summary),
        'the summary: changed, new, removed, signer: ' + summary);
  check(await page.evaluate(() => /2026-11-26/.test(document.getElementById('update-date').textContent)), 'the release date shows');
  await page.evaluate(() => document.getElementById('update-btn').click());
  await page.waitForFunction(() => /reloading/.test(document.getElementById('update-summary').textContent), null, { timeout: 10000 }).catch(() => {});
  const want = paths.map((p, i) => ({ p, i })).filter(({ p }) => FILES[p].length > 0);
  check(staged.length === want.length && want.every(({ p, i }) => staged.some((s) => s.i === i && s.path === p && s.len === FILES[p].length)),
        'staged by index with the list\'s spelling, empty files left to Nomad: ' + JSON.stringify(staged));
  check(staged.every((s) => s.admin === '1'), 'stage requests carry the sign-in header');
  check(committed, 'committed');
  check(siteHits.length > 0 && siteHits.every((h) => !h.cookie && !h.referer), 'no cookie and no Referer to the update site');
  check(siteHits.some((h) => /ui-manifest\.txt\?t=\d+/.test(h.url)), 'the list is fetched past the site cache (?t=)');
  await ctx.close();
}
{
  env = Object.assign({}, ENV, { mode: 'hotspot' });
  const { ctx, page } = await open();
  check(await page.evaluate(() => document.getElementById('update-check').disabled), 'hotspot mode: Check is disabled');
  await ctx.close();
}
{
  env = { mode: 'station', firmware: '5.0', channel: 'experimental', manifest: siteBase + '/x' };   // firmware before 6.6
  const { ctx, page } = await open();
  check(await page.evaluate(() => /Update the firmware first/.test(document.getElementById('update-summary').textContent) &&
                                   document.getElementById('update-check').hidden), 'old firmware: "update the firmware first", no check');
  await ctx.close();
}
{
  env = ENV;
  phase = 'idle';
  checkReply = { state: 'failed', code: 'sig', error: "The update list's signature doesn't check out." };
  const { ctx, page } = await open();
  await page.evaluate(() => document.getElementById('update-check').click());
  await page.waitForFunction(() => /signature/.test(document.getElementById('update-summary').textContent), null, { timeout: 8000 }).catch(() => {});
  check(await page.evaluate(() => /signature doesn't check out/.test(document.getElementById('update-summary').textContent) &&
                                   document.getElementById('update-btn').hidden), "a refusal shows Nomad's words and offers no update");
  await ctx.close();
}
await browser.close();
site.close();
nomad.close();
console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
